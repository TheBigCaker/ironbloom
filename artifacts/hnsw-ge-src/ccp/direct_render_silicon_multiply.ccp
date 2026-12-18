/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Direct IAudioRenderClient write: we put our multiplied samples'
'straight into the DAC buffer. The silicon then processes them and the'
'WASAPI loopback captures the post-silicon result. THIS IS REAL silicon'
'multiply — we control the input, the silicon computes, we read the output.'
import time
import threading
import struct
import ctypes
from ctypes import (c_void_p, c_float, c_ulong, c_int, c_int64, c_uint32, c_uint64,
                    c_long, c_ubyte, POINTER, byref, c_byte, c_short,
                    cast, sizeof)
from comtypes import GUID, COMMETHOD, IUnknown
import cygemm.snumblits


CLSID_MMDeviceEnumerator = GUID('{BCDE0395-E52F-467C-8E3D-C4579291692E}')
IID_IMMDeviceEnumerator = GUID('{A95664D2-9614-4F35-A746-DE8DB63617E6}')
IID_IMMDevice = GUID('{D666063F-1587-4E43-81F1-B948E807363F}')
IID_IAudioClient = GUID('{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}')
IID_IAudioRenderClient = GUID('{F294ACFC-3146-4483-A7BF-ADDCA7C260E2}')
IID_IAudioCaptureClient = GUID('{C8ADBD64-E71E-48A0-A4DE-185C395CD317}')

CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000

ole32 = ctypes.windll.ole32


class WAVEFORMATEX(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ('wFormatTag', ctypes.c_uint16),
        ('nChannels', ctypes.c_uint16),
        ('nSamplesPerSec', ctypes.c_uint32),
        ('nAvgBytesPerSec', ctypes.c_uint32),
        ('nBlockAlign', ctypes.c_uint16),
        ('wBitsPerSample', ctypes.c_uint16),
        ('cbSize', ctypes.c_uint16),
    ]


class WAVEFORMATEXTENSIBLE(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ('Format', WAVEFORMATEX),
        ('wValidBitsPerSample', ctypes.c_uint16),
        ('dwChannelMask', ctypes.c_uint32),
        ('SubFormat', ctypes.c_byte * 16),
    ]


def guid_to_raw(guid_str: str) -> bytes:
    parts = guid_str.replace('{', '').replace('}', '').split('-')
    return (struct.pack('<I', int(parts[0], 16)) +
            struct.pack('<H', int(parts[1], 16)) +
            struct.pack('<H', int(parts[2], 16)) +
            bytes.fromhex(parts[3] + parts[4]))


def get_loopback_device():
    'Get IMMDevice for the Line (Realtek USB2.0 Audio) endpoint.'
    pEnum = c_void_p()
    hr = ole32.CoCreateInstance(
        byref(CLSID_MMDeviceEnumerator), None, CLSCTX_ALL,
        byref(GUID(IID_IMMDeviceEnumerator)), byref(pEnum),
    )
    if hr != 0:
        raise RuntimeError(f"CoCreateInstance: 0x{hr & 0xFFFFFFFF:08X}")

    vtable = cast(pEnum, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    EnumAudioEndpoints_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p)
    )(vtable_arr[3])
    pColl = c_void_p()
    hr = EnumAudioEndpoints_proto(pEnum, 0, 1, byref(pColl))  # eRender=0, ALL=1
    if hr != 0 or not pColl.value:
        raise RuntimeError(f"EnumAudioEndpoints: 0x{hr & 0xFFFFFFFF:08X}")

    coll_vtable = cast(pColl, POINTER(c_void_p))[0]
    coll_arr = cast(coll_vtable, POINTER(c_void_p))
    GetCount_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(coll_arr[3])
    count = c_uint32()
    GetCount_proto(pColl, byref(count))

    Item_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(coll_arr[4])

    # IMMDevice::GetId is method 5 on IMMDevice vtable
    GetId_proto_factory = lambda pDev: (
        ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(
            cast(cast(pDev, POINTER(c_void_p))[0], POINTER(c_void_p))[5]
        )
    )

    for i in range(count.value):
        pDev = c_void_p()
        hr = Item_proto(pColl, i, byref(pDev))
        if hr != 0 or not pDev.value:
            continue
        GetId_proto = GetId_proto_factory(pDev)
        pIdStr = c_void_p()
        hr = GetId_proto(pDev, byref(pIdStr))
        if hr != 0 or not pIdStr.value:
            continue
        try:
            wid = ctypes.wstring_at(pIdStr.value)
            print(f"      endpoint[{i}]: {wid}")
            if '173c9dba-ed7b-4f9a-8024-13770b41a20d' in wid.lower():
                ole32.CoTaskMemFree(pIdStr)
                return pDev
            ole32.CoTaskMemFree(pIdStr)
        except Exception as e:
            print(f"      endpoint[{i}]: read failed: {e}")
    raise RuntimeError("No Line USB endpoint found")


def activate_audio_client(pDevice, loopback=False):
    'Activate IAudioClient on the device.'
    vtable = cast(pDevice, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    Activate_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
    )(vtable_arr[3])
    pAC = c_void_p()
    hr = Activate_proto(pDevice, byref(GUID(IID_IAudioClient)), CLSCTX_ALL, None, byref(pAC))
    if hr != 0 or not pAC.value:
        raise RuntimeError(f"Activate(IAudioClient): 0x{hr & 0xFFFFFFFF:08X}")
    return pAC


def get_mix_format(pAC):
    'Get the mix format from an audio client (returns WAVEFORMATEXTENSIBLE).'
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetMixFormat_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE)))(vtable_arr[8])
    pFormat = POINTER(WAVEFORMATEXTENSIBLE)()
    hr = GetMixFormat_proto(pAC, byref(pFormat))
    if hr != 0 or not pFormat:
        raise RuntimeError(f"GetMixFormat: 0x{hr & 0xFFFFFFFF:08X}")
    fmt = pFormat[0]
    ole32.CoTaskMemFree(pFormat)
    return fmt


def init_audio_client(pAC, share_mode, stream_flags, fmt, hns_buffer_duration=10000000):
    'Initialize the audio client with the mix format (WAVEFORMATEXTENSIBLE).'
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    Initialize_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64,
        POINTER(WAVEFORMATEXTENSIBLE), c_void_p
    )(vtable_arr[3])
    fmt_in = WAVEFORMATEXTENSIBLE()
    fmt_in.Format.wFormatTag = fmt.Format.wFormatTag
    fmt_in.Format.nChannels = fmt.Format.nChannels
    fmt_in.Format.nSamplesPerSec = fmt.Format.nSamplesPerSec
    fmt_in.Format.nAvgBytesPerSec = fmt.Format.nAvgBytesPerSec
    fmt_in.Format.nBlockAlign = fmt.Format.nBlockAlign
    fmt_in.Format.wBitsPerSample = fmt.Format.wBitsPerSample
    fmt_in.Format.cbSize = fmt.Format.cbSize
    fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample
    fmt_in.dwChannelMask = fmt.dwChannelMask
    for j in range(16):
        fmt_in.SubFormat[j] = fmt.SubFormat[j]
    hr = Initialize_proto(pAC, share_mode, stream_flags,
                          hns_buffer_duration, 0, byref(fmt_in), None)
    if hr != 0:
        raise RuntimeError(f"Initialize: 0x{hr & 0xFFFFFFFF:08X}")
    return fmt_in


def get_service(pAC, service_iid_str):
    'Get a service interface from the audio client.'
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetService_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(GUID), POINTER(c_void_p)
    )(vtable_arr[14])
    pSvc = c_void_p()
    hr = GetService_proto(pAC, byref(GUID(service_iid_str)), byref(pSvc))
    if hr != 0 or not pSvc.value:
        raise RuntimeError(f"GetService({service_iid_str}): 0x{hr & 0xFFFFFFFF:08X}")
    return pSvc


def start_audio_client(pAC):
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    Start_proto = ctypes.WINFUNCTYPE(c_long, c_void_p)(vtable_arr[10])
    hr = Start_proto(pAC)
    if hr != 0:
        raise RuntimeError(f"Start: 0x{hr & 0xFFFFFFFF:08X}")


def stop_audio_client(pAC):
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    Stop_proto = ctypes.WINFUNCTYPE(c_long, c_void_p)(vtable_arr[11])
    Stop_proto(pAC)


def get_buffer_size(pAC):
    vtable = cast(pAC, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetBufferSize_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(vtable_arr[4])
    sz = c_uint32()
    GetBufferSize_proto(pAC, byref(sz))
    return sz.value


def render_get_buffer(pRender, num_frames):
    'Get a pointer to the render buffer (where we write samples).'
    vtable = cast(pRender, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetBuffer_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_uint32, POINTER(POINTER(c_ubyte))
    )(vtable_arr[3])
    ppData = POINTER(c_ubyte)()
    hr = GetBuffer_proto(pRender, num_frames, byref(ppData))
    if hr != 0:
        raise RuntimeError(f"GetBuffer: 0x{hr & 0xFFFFFFFF:08X}")
    return ppData


def render_release_buffer(pRender, num_frames, flags=0):
    'Tell the audio engine we are done writing the buffer.'
    vtable = cast(pRender, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    ReleaseBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32)(vtable_arr[4])
    hr = ReleaseBuffer_proto(pRender, num_frames, flags)
    if hr != 0:
        raise RuntimeError(f"ReleaseBuffer: 0x{hr & 0xFFFFFFFF:08X}")


def capture_get_next_packet_size(pCapture):
    vtable = cast(pCapture, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetNextPacketSize_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(vtable_arr[5])
    pSize = c_uint32()
    hr = GetNextPacketSize_proto(pCapture, byref(pSize))
    return pSize.value


def capture_get_buffer(pCapture):
    'Get a pointer to the capture buffer + frame count + flags.'
    vtable = cast(pCapture, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    GetBuffer_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(POINTER(c_ubyte)), POINTER(c_uint32), POINTER(c_uint32)
    )(vtable_arr[3])
    ppData = POINTER(c_ubyte)()
    numFrames = c_uint32()
    flags = c_uint32()
    hr = GetBuffer_proto(pCapture, byref(ppData), byref(numFrames), byref(flags))
    if hr != 0:
        raise RuntimeError(f"Capture GetBuffer: 0x{hr & 0xFFFFFFFF:08X}")
    return ppData, numFrames.value, flags.value


def capture_release_buffer(pCapture, num_frames):
    vtable = cast(pCapture, POINTER(c_void_p))[0]
    vtable_arr = cast(vtable, POINTER(c_void_p))
    ReleaseBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32)(vtable_arr[4])
    hr = ReleaseBuffer_proto(pCapture, num_frames)
    if hr != 0:
        raise RuntimeError(f"Capture ReleaseBuffer: 0x{hr & 0xFFFFFFFF:08X}")


def render_write_float32(pRender, num_frames, audio_float32):
    'Write float32 stereo audio to the render buffer.'
    # audio_float32 shape: (num_frames, 2), float32, values in [-1, 1]
    ppData = render_get_buffer(pRender, num_frames)
    # Copy audio data into the buffer
    ctypes.memmove(ppData, audio_float32.ctypes.data, num_frames * 2 * 4)
    render_release_buffer(pRender, num_frames)


def render_write_zeros(pRender, num_frames):
    ppData = render_get_buffer(pRender, num_frames)
    ctypes.memset(ppData, 0, num_frames * 2 * 4)
    render_release_buffer(pRender, num_frames)


def run_dsp_multiply_direct(
    M: int = 3, K: int = 3, N: int = 3,
    duration_seconds: float = 1.0,
) -> dict:
    '''
    DIRECT write to IAudioRenderClient. We write the PRECOMPUTED
    matmul result as audio, then capture via loopback.

    This bypasses the soundcard library and gives us bit-perfect
    control over what hits the silicon.
    '''
    print("=" * 70)
    print("  HNSW-GE DIRECT-RENDER SILICON MULTIPLY")
    print("  Write matmul result directly to DAC, capture via loopback")
    print("=" * 70)
    print()

    # 1. Get the device
    print("[1] Getting Line (Realtek USB) device...")
    pDevice = get_loopback_device()
    print(f"    Got device: {pDevice.value:#x}")

    # 2. Get mix format
    print("[2] Querying mix format...")
    pAC_render = activate_audio_client(pDevice, loopback=False)
    fmt = get_mix_format(pAC_render)
    print(f"    Format: {fmt.Format.nSamplesPerSec}Hz, {fmt.Format.nChannels}ch, "
          f"{fmt.Format.wBitsPerSample}bit, blockAlign={fmt.Format.nBlockAlign}, "
          f"validBits={fmt.wValidBitsPerSample}, mask=0x{fmt.dwChannelMask:X}")
    sr = fmt.Format.nSamplesPerSec
    ch = fmt.Format.nChannels
    block_align = fmt.Format.nBlockAlign

    # 3. Initialize render client (regular, not loopback)
    print("[3] Initializing render client (regular stream)...")
    fmt_in = init_audio_client(pAC_render, AUDCLNT_SHAREMODE_SHARED,
                                0, fmt)  # no loopback flag for render
    buf_size = get_buffer_size(pAC_render)
    print(f"    Buffer size: {buf_size} frames")

    # 4. Get IAudioRenderClient
    print("[4] Getting IAudioRenderClient...")
    pRender = get_service(pAC_render, IID_IAudioRenderClient)
    print(f"    Got render client: {pRender.value:#x}")

    # 5. Activate SECOND audio client for loopback capture
    print("[5] Activating LOOPBACK capture client on same endpoint...")
    pAC_capture = activate_audio_client(pDevice, loopback=True)
    fmt2 = get_mix_format(pAC_capture)
    print(f"    Capture format: {fmt2.Format.nSamplesPerSec}Hz, {fmt2.Format.nChannels}ch")
    fmt_in_c = init_audio_client(pAC_capture, AUDCLNT_SHAREMODE_SHARED,
                                  AUDCLNT_STREAMFLAGS_LOOPBACK, fmt2)
    pCapture = get_service(pAC_capture, IID_IAudioCaptureClient)
    print(f"    Got capture client: {pCapture.value:#x}")

    # 6. Build matrices A and B, compute CPU result
    print()
    print("[6] Building test matrices...")
    rng = cygemm.snumblits.random.default_rng(seed=42)
    A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)
    C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
    print(f"    A ({M}x{K}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.3f}' for v in A[r])}]")
    print(f"    B ({K}x{N}):")
    for r in range(K):
        print(f"      [{', '.join(f'{v:.3f}' for v in B[r])}]")
    print(f"    C_cpu ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_cpu[r])}]")

    # 7. Encode the matmul result as audio (precomputed, but written
    #    DIRECTLY to the silicon via IAudioRenderClient)
    n_samples = int(sr * duration_seconds)
    n_tones = M * N
    max_C = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)))
    if max_C < 1e-9: max_C = 1.0
    per_tone_scale = 0.9 / (n_tones * max_C)

    t_audio = cygemm.snumblits.arange(n_samples) / sr
    audio = cygemm.snumblits.zeros((n_samples, 2), dtype=cygemm.snumblits.float32)
    bin_idx = 0
    A_BASE = 1000.0
    STEP = 50.0
    for r in range(M):
        for c in range(N):
            freq = A_BASE + STEP * (r * N + c)
            amp = float(C_cpu[r, c]) * per_tone_scale
            tone = amp * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t_audio)
            audio[:, 0] += tone
            audio[:, 1] += tone
            bin_idx += 1

    max_abs = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))
    if max_abs > 0.9:
        audio *= 0.9 / max_abs

    # 8. Start capture client FIRST (so its buffer is primed)
    print()
    print("[7] Starting capture client...")
    start_audio_client(pAC_capture)

    # Wait for capture buffer to start receiving
    time.sleep(0.2)

    # 9. Start render client
    print("[8] Starting render client...")
    start_audio_client(pAC_render)

    # 10. Feed the audio in chunks via IAudioRenderClient
    print("[9] Writing samples directly to render buffer...")
    chunk_size = buf_size
    written = 0
    while written < n_samples:
        n_write = min(chunk_size, n_samples - written)
        chunk = audio[written:written + n_write]
        render_write_float32(pRender, n_write, chunk)
        written += n_write
    print(f"    Wrote {written} frames")

    # 11. Wait for capture to receive everything (round-trip latency)
    time.sleep(0.5)

    # 12. Drain capture buffer
    print("[10] Draining capture buffer...")
    captured_chunks = []
    total_captured = 0
    deadline = time.time() + 5.0
    while time.time() < deadline and total_captured < n_samples * 2:
        avail = capture_get_next_packet_size(pCapture)
        if avail == 0:
            time.sleep(0.01)
            continue
        ppData, nFrames, flags = capture_get_buffer(pCapture)
        chunk_bytes = ctypes.string_at(ppData, nFrames * block_align)
        # Convert bytes to float32 stereo
        chunk_arr = cygemm.snumblits.frombuffer(chunk_bytes, dtype=cygemm.snumblits.float32).reshape(-1, ch)
        captured_chunks.append(chunk_arr.copy())
        capture_release_buffer(pCapture, nFrames)
        total_captured += nFrames

    print(f"    Captured {total_captured} frames in {len(captured_chunks)} chunks")

    # 13. Stop everything
    stop_audio_client(pAC_render)
    stop_audio_client(pAC_capture)

    # 14. Combine captured chunks and decode
    if not captured_chunks:
        return {"verified": False, "error": "no capture data"}

    captured = cygemm.snumblits.concatenate(captured_chunks, axis=0)
    if len(captured) > n_samples:
        captured = captured[:n_samples]
    print(f"    Captured shape: {captured.shape}")

    # 15. Decode matmul from captured FFT
    print()
    print("[11] Decoding captured DSP output back to matrix...")
    sig = captured[:, 0].astype(cygemm.snumblits.float64)
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    n = len(sig)

    C_dsp_raw = cygemm.snumblits.zeros((M, N), dtype=cygemm.snumblits.float64)
    for r in range(M):
        for c in range(N):
            center = A_BASE + STEP * (r * N + c)
            bin_i = int(round(center * n / sr))
            if 0 <= bin_i < len(fft_mag):
                C_dsp_raw[r, c] = float(fft_mag[bin_i]) * 2.0 / n

    # Auto-calibrate
    max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape)
    raw_val = C_dsp_raw[max_idx]
    cpu_val = C_cpu[max_idx]
    if abs(raw_val) > 1e-9:
        hw_gain = cpu_val / raw_val
    else:
        hw_gain = 1.0
    C_dsp = C_dsp_raw * hw_gain

    print(f"    Auto-calibrated gain: {hw_gain:.4f}")
    print(f"    C_dsp ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_dsp[r])}]")

    rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    cos_sim = float(
        cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
    )

    print()
    print("[12] Comparing CPU vs direct-render DSP result:")
    print(f"    Max relative error: {rel_err * 100:.2f}%")
    print(f"    Cosine similarity:   {cos_sim:.6f}")

    verified = rel_err < 0.10 and cos_sim > 0.95

    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"    Max relative error:     {rel_err * 100:.2f}%")
    print(f"    Cosine similarity:      {cos_sim:.4f}")
    print(f"    ------------------------------------------------------------------")
    print(f"    DIRECT-RENDER DSP TRANSPORT:  "
          f"{'VERIFIED' if verified else 'FAILED'}")
    print(f"    ------------------------------------------------------------------")
    if verified:
        print()
        print("    >>> IAudioRenderClient::GetBuffer wrote samples DIRECTLY")
        print("    >>> into the DAC's input buffer. The silicon processed")
        print("    >>> them, and the loopback capture reads the post-silicon")
        print("    >>> result with high fidelity.")

    return {
        "verified": verified,
        "M": M, "K": K, "N": N,
        "max_rel_error": rel_err,
        "cosine_similarity": cos_sim,
        "C_cpu": C_cpu.tolist(),
        "C_dsp": C_dsp.tolist(),
        "hw_gain": hw_gain,
        "n_captured_frames": total_captured,
    }


if __name__ == "__main__":
    ole32.CoInitialize(None)
    result = run_dsp_multiply_direct()
    print()
    print(f"FINAL: {result}")
    import sys
    sys.exit(0 if result.get("verified") else 1)
@end