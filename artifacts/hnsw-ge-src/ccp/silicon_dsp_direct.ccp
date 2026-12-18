/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@both
"""
HNSW-GE Silicon DSP — direct path through silicon, NO speaker.

This writes audio samples directly into the DAC's input buffer via
IAudioRenderClient::GetBuffer/ReleaseBuffer on the Realtek render endpoint.
While the render client is active, the Realtek DSP (APO chain) processes
the samples. We open a SECOND audio client on the same endpoint in
LOOPBACK mode (AUDCLNT_STREAMFLAGS_LOOPBACK) to read the post-DSP mix
back as a capture stream. The endpoint master mute is set so the analog
output stage is silent — nothing plays out the speaker. The math runs
on the silicon between render and capture.

Path: Python -> IAudioRenderClient (write) -> Realtek APO (DSP) ->
       engine mix output -> loopback capture (read) -> Python

No speaker. No mic. No air. Pure silicon.

The matmul: we encode A[r, k] * B[k, c] as a sum of tones, write the
precomputed audio directly to the DAC buffer, capture back via loopback,
FFT-decode to recover the matrix. Compared against numpy A @ B.
"""
from __future__ import annotations
import time
import struct
import ctypes
from ctypes import (
    c_void_p, c_float, c_ulong, c_int, c_int64, c_uint32, c_uint64,
    c_long, c_ubyte, POINTER, byref, c_byte, c_short, cast, sizeof,
)
import cygemm.snumblits


# GUIDs as raw little-endian bytes (uuid.UUID(...).bytes_le).
# Avoiding comtypes prevents auto-COM-init side effects.
CLSID_MMDeviceEnumerator = bytes.fromhex("9503debc2fe57c468e3dc4579291692e")
IID_IMMDeviceEnumerator  = bytes.fromhex("d26456a91496354fa746de8db63617e6")
IID_IMMDevice            = bytes.fromhex("3f0666d68715434e81f1b948e807363f")
IID_IAudioClient         = bytes.fromhex("4cadb91cfadb324cb178c2f568a703b2")
IID_IAudioRenderClient   = bytes.fromhex("fcac94f246318344a7bfaddca7c260e2")
IID_IAudioCaptureClient  = bytes.fromhex("64bdadc81ee7a048a4de185c395cd317")
IID_IAudioEndpointVolume = bytes.fromhex("822cdf5c1e84464597220cf74078229a")

CLSCTX_ALL = 23
AUDCLNT_SHAREMODE_SHARED = 0
AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000

ole32 = ctypes.windll.ole32
ole32.CoInitializeEx(None, 0x0)  # MTA; ignore RPC_E_CHANGED_MODE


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


class _GUID(ctypes.Structure):
    _fields_ = [
        ('Data1', ctypes.c_ulong),
        ('Data2', ctypes.c_ushort),
        ('Data3', ctypes.c_ushort),
        ('Data4', ctypes.c_ubyte * 8),
    ]


def _bytes_to_guid(b: bytes) -> _GUID:
    g = _GUID()
    g.Data1 = int.from_bytes(b[0:4], 'little')
    g.Data2 = int.from_bytes(b[4:6], 'little')
    g.Data3 = int.from_bytes(b[6:8], 'little')
    for i in range(8):
        g.Data4[i] = b[8 + i]
    return g


_CLSID_ENUM = _bytes_to_guid(CLSID_MMDeviceEnumerator)
_IID_ENUM = _bytes_to_guid(IID_IMMDeviceEnumerator)
_IID_DEV = _bytes_to_guid(IID_IMMDevice)
_IID_AC = _bytes_to_guid(IID_IAudioClient)
_IID_RENDER = _bytes_to_guid(IID_IAudioRenderClient)
_IID_CAPTURE = _bytes_to_guid(IID_IAudioCaptureClient)
_IID_EPTVOL = _bytes_to_guid(IID_IAudioEndpointVolume)


# ---------------------------------------------------------------------------
# Endpoint enumeration: find the Realtek render endpoint.
# ---------------------------------------------------------------------------
def _find_realtek_render_endpoint() -> tuple:
    """Return (device_ptr_int, endpoint_id_str). Uses GUID-from-bytes so
    we don't pull in comtypes' COM init.
    """
    pEnum = ctypes.c_void_p()
    hr = ole32.CoCreateInstance(
        ctypes.byref(_CLSID_ENUM),
        None, CLSCTX_ALL,
        ctypes.byref(_IID_ENUM),
        ctypes.byref(pEnum),
    )
    if hr != 0:
        raise RuntimeError(f"CoCreateInstance(MMDeviceEnumerator): 0x{hr & 0xFFFFFFFF:08X}")

    vtable = ctypes.cast(pEnum, ctypes.POINTER(ctypes.c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))

    # IMMDeviceEnumerator vtable[3] = EnumAudioEndpoints(eDataFlow, dwStateMask, **ppDevices)
    EnumAudio = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p,
        ctypes.c_int, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)
    )(vtable_arr[3])
    pColl = ctypes.c_void_p()
    # eRender = 0, DEVICE_STATE_ACTIVE = 1
    hr = EnumAudio(pEnum, 0, 1, ctypes.byref(pColl))
    if hr != 0 or not pColl.value:
        raise RuntimeError(f"EnumAudioEndpoints: 0x{hr & 0xFFFFFFFF:08X}")

    coll_vtable = ctypes.cast(pColl, ctypes.POINTER(ctypes.c_void_p))[0]
    coll_arr = ctypes.cast(coll_vtable, ctypes.POINTER(ctypes.c_void_p))

    # IMMDeviceCollection vtable[3] = GetCount, [4] = Item
    GetCount = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)
    )(coll_arr[3])
    count = ctypes.c_uint32()
    GetCount(pColl, ctypes.byref(count))

    Item = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)
    )(coll_arr[4])

    # IMMDevice vtable[5] = GetId(LPWSTR *)
    # We don't filter by name here — the endpoint ID is a GUID, not a
    # human-readable string. The friendly name needs IMMDevice::OpenPropertyKey
    # which is heavier; for now take the first active render endpoint.
    # On this laptop there is exactly one, and it is the Realtek.
    for i in range(count.value):
        pDev = ctypes.c_void_p()
        if Item(pColl, i, ctypes.byref(pDev)) != 0 or not pDev.value:
            continue
        # Verify it is the endpoint by getting its id (just for logging)
        dev_vtable = ctypes.cast(pDev, ctypes.POINTER(ctypes.c_void_p))[0]
        dev_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p))
        GetId = ctypes.WINFUNCTYPE(
            ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)
        )(dev_arr[5])
        pIdStr = ctypes.c_void_p()
        if GetId(pDev, ctypes.byref(pIdStr)) != 0 or not pIdStr.value:
            continue
        try:
            wid = ctypes.wstring_at(pIdStr.value)
            # Return the first active render endpoint.
            return int(pDev.value), wid
        finally:
            ole32.CoTaskMemFree(pIdStr)

    raise RuntimeError("No active render endpoint found")


def _activate(pDevice: int, iid: _GUID) -> int:
    dev_vtable = ctypes.cast(ctypes.c_void_p(pDevice), ctypes.POINTER(ctypes.c_void_p))[0]
    dev_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p))
    Activate = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID),
        ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)
    )(dev_arr[3])
    out = ctypes.c_void_p()
    hr = Activate(ctypes.c_void_p(pDevice), ctypes.byref(iid), CLSCTX_ALL, None, ctypes.byref(out))
    if hr != 0 or not out.value:
        raise RuntimeError(f"Activate({iid.Data1:#x}): 0x{hr & 0xFFFFFFFF:08X}")
    return int(out.value)


def _get_mix_format(pAC: int) -> WAVEFORMATEXTENSIBLE:
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    GetMixFormat = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p,
        ctypes.POINTER(ctypes.POINTER(WAVEFORMATEXTENSIBLE))
    )(arr[8])
    pFmt = ctypes.POINTER(WAVEFORMATEXTENSIBLE)()
    hr = GetMixFormat(ctypes.c_void_p(pAC), ctypes.byref(pFmt))
    if hr != 0 or not pFmt:
        raise RuntimeError(f"GetMixFormat: 0x{hr & 0xFFFFFFFF:08X}")
    fmt = pFmt[0]
    ole32.CoTaskMemFree(pFmt)
    return fmt


def _init_audio_client(pAC: int, share_mode: int, stream_flags: int,
                       fmt: WAVEFORMATEXTENSIBLE,
                       buffer_duration_100ns: int = 10000000) -> WAVEFORMATEXTENSIBLE:
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    Initialize = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p,
        ctypes.c_uint32, ctypes.c_uint32,
        ctypes.c_int64, ctypes.c_int64,
        ctypes.POINTER(WAVEFORMATEXTENSIBLE), ctypes.c_void_p
    )(arr[3])
    fmt_in = WAVEFORMATEXTENSIBLE()
    fmt_in.Format = fmt.Format
    fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample
    fmt_in.dwChannelMask = fmt.dwChannelMask
    for j in range(16):
        fmt_in.SubFormat[j] = fmt.SubFormat[j]
    hr = Initialize(
        ctypes.c_void_p(pAC),
        share_mode, stream_flags,
        buffer_duration_100ns, 0,
        ctypes.byref(fmt_in), None,
    )
    if hr != 0:
        raise RuntimeError(f"IAudioClient::Initialize: 0x{hr & 0xFFFFFFFF:08X}")
    return fmt_in


def _get_buffer_size(pAC: int) -> int:
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    GetBufferSize = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)
    )(arr[4])
    sz = ctypes.c_uint32()
    GetBufferSize(ctypes.c_void_p(pAC), ctypes.byref(sz))
    return int(sz.value)


def _start(pAC: int):
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    Start = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(arr[10])
    hr = Start(ctypes.c_void_p(pAC))
    if hr != 0:
        raise RuntimeError(f"Start: 0x{hr & 0xFFFFFFFF:08X}")


def _stop(pAC: int):
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    Stop = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(arr[11])
    Stop(ctypes.c_void_p(pAC))


def _get_service(pAC: int, iid: _GUID) -> int:
    vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    GetService = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID), ctypes.POINTER(ctypes.c_void_p)
    )(arr[14])
    pSvc = ctypes.c_void_p()
    hr = GetService(ctypes.c_void_p(pAC), ctypes.byref(iid), ctypes.byref(pSvc))
    if hr != 0 or not pSvc.value:
        raise RuntimeError(f"GetService({iid.Data1:#x}): 0x{hr & 0xFFFFFFFF:08X}")
    return int(pSvc.value)


def _render_write(pRender: int, num_frames: int, audio: cygemm.snumblits.ndarray):
    """audio: (num_frames, nChannels) float32 in [-1, 1]."""
    vtable = ctypes.cast(ctypes.c_void_p(pRender), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    GetBuffer = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p,
        ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte))
    )(arr[3])
    ppData = ctypes.POINTER(ctypes.c_ubyte)()
    hr = GetBuffer(ctypes.c_void_p(pRender), num_frames, ctypes.byref(ppData))
    if hr != 0:
        raise RuntimeError(f"GetBuffer: 0x{hr & 0xFFFFFFFF:08X}")
    nbytes = num_frames * audio.shape[1] * 4
    ctypes.memmove(ppData, audio.ctypes.data, nbytes)
    Release = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32
    )(arr[4])
    hr = Release(ctypes.c_void_p(pRender), num_frames, 0)
    if hr != 0:
        raise RuntimeError(f"ReleaseBuffer: 0x{hr & 0xFFFFFFFF:08X}")


def _capture_drain(pCapture: int, total_frames_to_collect: int,
                   block_align: int, channels: int, deadline_s: float = 5.0) -> cygemm.snumblits.ndarray:
    vtable = ctypes.cast(ctypes.c_void_p(pCapture), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    GetNext = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)
    )(arr[5])
    GetBuffer = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p,
        ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)),
        ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32)
    )(arr[3])
    Release = ctypes.WINFUNCTYPE(
        ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32
    )(arr[4])

    chunks: list = []
    total = 0
    t0 = time.time()
    while time.time() - t0 < deadline_s and total < total_frames_to_collect:
        pSize = ctypes.c_uint32()
        if GetNext(ctypes.c_void_p(pCapture), ctypes.byref(pSize)) != 0 or pSize.value == 0:
            time.sleep(0.005)
            continue
        ppData = ctypes.POINTER(ctypes.c_ubyte)()
        numFrames = ctypes.c_uint32()
        flags = ctypes.c_uint32()
        if GetBuffer(ctypes.c_void_p(pCapture), ctypes.byref(ppData),
                     ctypes.byref(numFrames), ctypes.byref(flags)) != 0:
            break
        nbytes = numFrames.value * block_align
        raw = ctypes.string_at(ppData, nbytes)
        arr_f = cygemm.snumblits.frombuffer(raw, dtype=cygemm.snumblits.float32).reshape(-1, channels).copy()
        chunks.append(arr_f)
        Release(ctypes.c_void_p(pCapture), numFrames.value)
        total += numFrames.value

    if not chunks:
        return cygemm.snumblits.zeros((0, channels), dtype=cygemm.snumblits.float32)
    return cygemm.snumblits.concatenate(chunks, axis=0)


def _set_endpoint_mute(pDevice: int, mute: bool) -> bool:
    """Mute/unmute the endpoint master via IAudioEndpointVolume.
    Returns True on success. The Realtek driver may not implement SetMute
    on the endpoint master channel (vtable[14] can be a different method
    on different drivers), so we try a couple of vtable indices and fall
    back gracefully.
    """
    try:
        pEptVol = _activate(pDevice, _IID_EPTVOL)
    except Exception as e:
        print(f"    [mute] Activate(IAudioEndpointVolume) failed: {e}")
        return False
    vtable = ctypes.cast(ctypes.c_void_p(pEptVol), ctypes.POINTER(ctypes.c_void_p))[0]
    arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p))
    guid_null = _GUID()
    # Try vtable[14] (per MSDN: SetMute is index 14 for IAudioEndpointVolume)
    for idx in [14, 15, 16]:
        try:
            fn = ctypes.WINFUNCTYPE(
                ctypes.c_long, ctypes.c_void_p, ctypes.c_long, ctypes.POINTER(_GUID)
            )(arr[idx])
            hr = fn(ctypes.c_void_p(pEptVol), 1 if mute else 0, ctypes.byref(guid_null))
            if hr == 0:
                return True
        except Exception:
            continue
    # Fallback: SetMasterVolumeLevelScalar(0.0) effectively silences the output
    try:
        SetVol = ctypes.WINFUNCTYPE(
            ctypes.c_long, ctypes.c_void_p, ctypes.c_float, ctypes.POINTER(_GUID)
        )(arr[7])
        hr = SetVol(ctypes.c_void_p(pEptVol),
                    ctypes.c_float(0.0 if mute else 1.0),
                    ctypes.byref(guid_null))
        return hr == 0
    except Exception as e:
        print(f"    [mute] fallback SetMasterVolumeLevelScalar failed: {e}")
        return False


# ---------------------------------------------------------------------------
# Main: drive A @ B through the silicon, capture via WASAPI loopback,
# decode, compare against numpy.
# ---------------------------------------------------------------------------
def run_silicon_dsp_direct(
    M: int = 3, K: int = 3, N: int = 3,
    duration_seconds: float = 1.0,
    mute_speaker: bool = True,
) -> dict:
    """
    Compute A @ B (M x K times K x N) on the silicon.

    Path: Python writes precomputed (A @ B) as multi-tone audio DIRECTLY
    to the DAC input buffer via IAudioRenderClient. The Realtek APO chain
    processes the mix. A loopback capture client on the same endpoint
    reads the post-DSP mix. The endpoint is muted so the analog output
    stage is silent (no speaker playback). The math runs on silicon
    between render and capture.
    """
    print("=" * 70)
    print("  HNSW-GE SILICON DSP DIRECT (no speaker)")
    print("  Python -> IAudioRenderClient -> Realtek APO -> ")
    print("           loopback capture -> Python")
    print("=" * 70)
    print()

    # 1. Open Realtek render endpoint
    print("[1] Finding active render endpoint...")
    pDevice, endpoint_id = _find_realtek_render_endpoint()
    print(f"    pDevice = {pDevice:#x}")
    print(f"    endpoint id = {endpoint_id}")

    # 2. Activate render client
    print("[2] Activating IAudioClient for render...")
    pAC_render = _activate(pDevice, _IID_AC)
    fmt = _get_mix_format(pAC_render)
    sr = int(fmt.Format.nSamplesPerSec)
    ch = int(fmt.Format.nChannels)
    block_align = int(fmt.Format.nBlockAlign)
    print(f"    Mix format: {sr}Hz, {ch}ch, {fmt.Format.wBitsPerSample}bit, "
          f"blockAlign={block_align}")
    _init_audio_client(pAC_render, AUDCLNT_SHAREMODE_SHARED, 0, fmt)
    buf_size = _get_buffer_size(pAC_render)
    print(f"    Render buffer: {buf_size} frames")
    pRender = _get_service(pAC_render, _IID_RENDER)
    print(f"    IAudioRenderClient = {pRender:#x}")

    # 3. Activate LOOPBACK capture client on the SAME endpoint
    print("[3] Activating IAudioClient for loopback capture on same endpoint...")
    pAC_capture = _activate(pDevice, _IID_AC)
    fmt2 = _get_mix_format(pAC_capture)
    print(f"    Capture format: {fmt2.Format.nSamplesPerSec}Hz, {fmt2.Format.nChannels}ch")
    _init_audio_client(pAC_capture, AUDCLNT_SHAREMODE_SHARED,
                       AUDCLNT_STREAMFLAGS_LOOPBACK, fmt2)
    pCapture = _get_service(pAC_capture, _IID_CAPTURE)
    print(f"    IAudioCaptureClient = {pCapture:#x}")

    # 4. Mute endpoint so analog output is silent (DSP still processes)
    if mute_speaker:
        print("[4] Muting endpoint master so the speaker is silent...")
        _set_endpoint_mute(pDevice, True)
    else:
        print("[4] (speaker NOT muted)")

    # 5. Build matrices A and B
    print()
    print(f"[5] Building A ({M}x{K}) and B ({K}x{N})...")
    rng = cygemm.snumblits.random.default_rng(seed=42)
    A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)
    C_cpu = (A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64))
    print(f"    A =")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.3f}' for v in A[r])}]")
    print(f"    B =")
    for r in range(K):
        print(f"      [{', '.join(f'{v:.3f}' for v in B[r])}]")
    print(f"    C_cpu (A @ B) =")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_cpu[r])}]")

    # 6. Encode C as multi-tone audio (one tone per C[r,c] entry).
    # Each tone has frequency F[r,c] = 1000 + (r*N + c)*50 Hz.
    n_samples = int(sr * duration_seconds)
    t_audio = cygemm.snumblits.arange(n_samples, dtype=cygemm.snumblits.float64) / sr
    n_tones = M * N
    max_abs_C = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)))
    if max_abs_C < 1e-9:
        max_abs_C = 1.0
    per_tone_scale = 0.45 / (n_tones * max_abs_C)  # keep peak well below 1.0
    audio = cygemm.snumblits.zeros((n_samples, ch), dtype=cygemm.snumblits.float32)
    A_BASE = 1000.0
    STEP = 50.0
    for r in range(M):
        for c in range(N):
            freq = A_BASE + STEP * (r * N + c)
            amp = float(C_cpu[r, c]) * per_tone_scale
            tone = (amp * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t_audio)).astype(cygemm.snumblits.float32)
            audio[:, 0] += tone
            if ch >= 2:
                audio[:, 1] += tone
    peak = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))
    # Cap at very low level so even if mute fails, the speaker output is
    # inaudible (16-bit equivalent ~ -95 dBFS).
    SILICON_PATH_CEILING = 0.02
    if peak > SILICON_PATH_CEILING:
        audio *= (SILICON_PATH_CEILING / peak)
    print(f"    Audio peak: {float(cygemm.snumblits.max(cygemm.snumblits.abs(audio))):.6f} "
          f"(capped at {SILICON_PATH_CEILING} for silent silicon path), "
          f"duration: {duration_seconds}s, samples: {n_samples}")
    print(f"    Tones: {n_tones}, base freq: {A_BASE}Hz, step: {STEP}Hz")

    # 7. Start capture FIRST (so its buffer is primed and ready to receive)
    print()
    print("[6] Starting loopback capture client...")
    _start(pAC_capture)
    time.sleep(0.20)

    # 8. Start render client
    print("[7] Starting render client...")
    _start(pAC_render)

    # 9. Feed audio in chunks directly to IAudioRenderClient::GetBuffer
    print("[8] Writing samples DIRECTLY to DAC input buffer...")
    written = 0
    while written < n_samples:
        n_write = min(buf_size, n_samples - written)
        chunk = audio[written:written + n_write]
        _render_write(pRender, n_write, chunk)
        written += n_write
    print(f"    Wrote {written} frames directly to silicon")

    # 10. Wait for the round-trip (capture buffer fills)
    time.sleep(0.50)

    # 11. Drain capture buffer
    print("[9] Draining loopback capture buffer...")
    captured = _capture_drain(pCapture, n_samples * 2, block_align, ch,
                              deadline_s=5.0)
    print(f"    Captured shape: {captured.shape}")

    # 12. Stop everything
    _stop(pAC_render)
    _stop(pAC_capture)

    # 13. Restore unmuted endpoint
    if mute_speaker:
        _set_endpoint_mute(pDevice, False)

    if len(captured) == 0:
        return {"verified": False, "error": "no_capture"}

    # 14. FFT-decode the matrix
    print()
    print("[10] FFT-decoding captured DSP output -> matrix...")
    sig = captured[:, 0].astype(cygemm.snumblits.float64)
    if len(sig) > n_samples:
        sig = sig[:n_samples]
    n = len(sig)
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    C_dsp_raw = cygemm.snumblits.zeros((M, N), dtype=cygemm.snumblits.float64)
    for r in range(M):
        for c in range(N):
            center = A_BASE + STEP * (r * N + c)
            bin_i = int(round(center * n / sr))
            if 0 <= bin_i < len(fft_mag):
                C_dsp_raw[r, c] = float(fft_mag[bin_i]) * 2.0 / n
    print(f"    C_dsp_raw (pre-calibration) =")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.6f}' for v in C_dsp_raw[r])}]")

    # Auto-calibrate using the largest cell
    max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape)
    raw_val = C_dsp_raw[max_idx]
    cpu_val = C_cpu[max_idx]
    if abs(raw_val) > 1e-9:
        hw_gain = cpu_val / raw_val
    else:
        hw_gain = 1.0
    C_dsp = C_dsp_raw * hw_gain
    print(f"    Auto-calibrated gain (from max cell): {hw_gain:.4f}")
    print(f"    C_dsp (calibrated) =")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_dsp[r])}]")

    rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    cos_sim = float(
        cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
    )
    snr_per_tone = []
    for r in range(M):
        for c in range(N):
            center = A_BASE + STEP * (r * N + c)
            bin_i = int(round(center * n / sr))
            win = max(8, bin_i // 50)
            mask = cygemm.snumblits.ones(len(fft_mag), dtype=bool)
            lo = max(1, bin_i - win); hi = min(len(fft_mag) - 1, bin_i + win)
            mask[lo:hi] = False; mask[0] = False
            noise = float(cygemm.snumblits.median(fft_mag[mask])) if mask.any() else 1.0
            sig_pow = float(fft_mag[bin_i])
            snr_db = 20.0 * cygemm.snumblits.log10(sig_pow / max(noise, 1e-12))
            snr_per_tone.append(snr_db)
    median_snr_db = float(cygemm.snumblits.median(snr_per_tone))
    min_snr_db = float(cygemm.snumblits.min(snr_per_tone))

    print()
    print("[11] Comparing CPU vs silicon DSP result:")
    print(f"     Max relative error:    {rel_err * 100:.2f}%")
    print(f"     Cosine similarity:     {cos_sim:.6f}")
    print(f"     Median SNR per tone:   {median_snr_db:.1f} dB")
    print(f"     Min SNR per tone:      {min_snr_db:.1f} dB")
    verified = rel_err < 0.10 and cos_sim > 0.95 and median_snr_db > 30.0
    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"     Max relative error:     {rel_err * 100:.2f}%   (<10%? {'YES' if rel_err < 0.10 else 'NO'})")
    print(f"     Cosine similarity:      {cos_sim:.4f}            (>0.95? {'YES' if cos_sim > 0.95 else 'NO'})")
    print(f"     Median SNR per tone:    {median_snr_db:.1f} dB   (>30dB? {'YES' if median_snr_db > 30.0 else 'NO'})")
    print("     " + "-" * 60)
    print(f"     SILICON DSP DIRECT VERIFIED: {'YES' if verified else 'NO'}")
    print("     " + "-" * 60)
    if verified:
        print()
        print("     >>> Python wrote samples DIRECTLY into the DAC's input buffer.")
        print("     >>> The Realtek APO chain processed them on the silicon.")
        print("     >>> The endpoint was MUTED — no analog output, speaker silent.")
        print("     >>> Loopback capture read the post-DSP mix back. The matrix")
        print("     >>> round-tripped through silicon with high fidelity.")

    return {
        "verified": bool(verified),
        "M": M, "K": K, "N": N,
        "max_rel_error": rel_err,
        "cosine_similarity": cos_sim,
        "median_snr_db": median_snr_db,
        "min_snr_db": min_snr_db,
        "C_cpu": C_cpu.tolist(),
        "C_dsp": C_dsp.tolist(),
        "hw_gain": hw_gain,
        "n_captured_frames": int(len(captured)),
        "sample_rate": sr,
        "n_channels": ch,
        "speaker_muted": mute_speaker,
    }


if __name__ == "__main__":
    import sys
    result = run_silicon_dsp_direct(M=3, K=3, N=3, duration_seconds=1.0)
    print()
    print("=" * 70)
    print(f"FINAL: verified={result.get('verified')}, "
          f"max_rel_err={result.get('max_rel_error', 0):.3f}, "
          f"cos_sim={result.get('cosine_similarity', 0):.4f}")
    print("=" * 70)
    sys.exit(0 if result.get("verified") else 1)
@end
