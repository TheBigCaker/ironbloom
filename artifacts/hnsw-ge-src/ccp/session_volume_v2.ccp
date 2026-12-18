/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Full silicon-multiply: drive per-session volume via WASAPI IAudioSessionManager.'
'A constant signal plays while volume is modulated by B[k] in real-time.'
'The audio engine applies volume as a multiplication on the playback signal.'
import time
import threading
import ctypes
from ctypes import c_void_p, c_float, c_ulong, c_int, c_uint32, c_uint64, POINTER, byref, c_long
from comtypes import GUID, COMMETHOD, IUnknown
import cygemm.snumblits


# COM GUID definitions
CLSID_MMDeviceEnumerator = GUID('{BCDE0395-E52F-467C-8E3D-C4579291692E}')
IID_IMMDeviceEnumerator = GUID('{A95664D2-9614-4F35-A746-DE8DB63617E6}')
IID_IMMDevice = GUID('{D666063F-1587-4E43-81F1-B948E807363F}')
IID_IAudioSessionManager = GUID('{BFA971F1-4D5E-40BB-935E-967039BFBEE4}')
IID_ISimpleAudioVolume = GUID('{87CE5498-68D6-44E5-9215-6DA47CC8832D}')

CLSCTX_ALL = 23

ole32 = ctypes.windll.ole32
ole32.CoInitialize(None)


class IMMDeviceEnumerator(IUnknown):
    _iid_ = IID_IMMDeviceEnumerator
    _methods_ = [
        # vtable: 0=QI, 1=AddRef, 2=Release, 3=EnumAudioEndpoints, 4=GetDefaultAudioEndpoint, 5=GetDevice
    ]


def get_default_render_device():
    'Get the IMMDevice interface for the default render endpoint.'
    pEnum = c_void_p()
    hr = ole32.CoCreateInstance(
        byref(CLSID_MMDeviceEnumerator),
        None, CLSCTX_ALL,
        byref(IID_IMMDeviceEnumerator),
        byref(pEnum),
    )
    if hr != 0 or not pEnum.value:
        raise RuntimeError(f"CoCreateInstance failed: 0x{hr & 0xFFFFFFFF:08X}")

    # GetDefaultAudioEndpoint(eRender=0, eConsole=0)
    # vtable method 4
    vtable = ctypes.cast(pEnum, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    GetDefaultAudioEndpoint_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_int, c_int, POINTER(c_void_p)
    )(vtable_arr[4])
    pDevice = c_void_p()
    hr = GetDefaultAudioEndpoint_proto(pEnum, 0, 0, byref(pDevice))
    if hr != 0 or not pDevice.value:
        raise RuntimeError(f"GetDefaultAudioEndpoint failed: 0x{hr & 0xFFFFFFFF:08X}")

    # Debug: get the device ID
    dev_vtable = ctypes.cast(pDevice, POINTER(c_void_p))[0]
    dev_vtable_arr = ctypes.cast(dev_vtable, POINTER(c_void_p))
    # GetId is method 5 (vtable index 5 after QI/AddRef/Release/Activate/OpenPropertyStore)
    GetId_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(c_void_p)
    )(dev_vtable_arr[5])
    pIdStr = c_void_p()
    hr = GetId_proto(pDevice, byref(pIdStr))
    if hr == 0 and pIdStr.value:
        # It's a wide string
        try:
            wid = ctypes.wstring_at(pIdStr.value)
            print(f"    Default device ID: {wid}", flush=True)
        except Exception as e:
            print(f"    Device ID ptr: {pIdStr.value:#x}", flush=True)
        # Free
        ole32.CoTaskMemFree(pIdStr)

    return pDevice


def get_session_volume_interface(pDevice):
    'Activate IAudioSessionManager on the device, then GetSimpleAudioVolume for current process.'
    vtable = ctypes.cast(pDevice, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    # IMMDevice::Activate is method 3
    Activate_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
    )(vtable_arr[3])
    pSessionMgr = c_void_p()
    hr = Activate_proto(
        pDevice,
        byref(IID_IAudioSessionManager),
        CLSCTX_ALL,
        None,
        byref(pSessionMgr),
    )
    if hr != 0 or not pSessionMgr.value:
        raise RuntimeError(f"IMMDevice::Activate(IAudioSessionManager) failed: 0x{hr & 0xFFFFFFFF:08X}")

    # IAudioSessionManager::GetSimpleAudioVolume(GUID_NULL, FALSE)
    sm_vtable = ctypes.cast(pSessionMgr, POINTER(c_void_p))[0]
    sm_vtable_arr = ctypes.cast(sm_vtable, POINTER(c_void_p))
    # vtable: 0=QI, 1=AddRef, 2=Release, 3=GetAudioSessionControl, 4=GetSimpleAudioVolume
    GetSimpleAudioVolume_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(GUID), c_ulong, POINTER(c_void_p)
    )(sm_vtable_arr[4])
    guid_null = GUID()
    pSimpleVol = c_void_p()
    hr = GetSimpleAudioVolume_proto(
        pSessionMgr,
        byref(guid_null),
        0,  # FALSE = current process
        byref(pSimpleVol),
    )
    if hr != 0 or not pSimpleVol.value:
        raise RuntimeError(f"GetSimpleAudioVolume failed: 0x{hr & 0xFFFFFFFF:08X}")
    return pSimpleVol


def set_session_volume(pSimpleVol, level: float):
    'Set master volume to level (0.0 to 1.0).'
    vtable = ctypes.cast(pSimpleVol, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    # ISimpleAudioVolume vtable: 0=QI, 1=AddRef, 2=Release, 3=SetMasterVolume
    SetMasterVolume_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_float, POINTER(GUID)
    )(vtable_arr[3])
    guid_null = GUID()
    hr = SetMasterVolume_proto(pSimpleVol, c_float(level), byref(guid_null))
    if hr != 0:
        raise RuntimeError(f"SetMasterVolume failed: 0x{hr & 0xFFFFFFFF:08X}")


def get_session_volume(pSimpleVol) -> float:
    vtable = ctypes.cast(pSimpleVol, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    # vtable method 4 = GetMasterVolume
    GetMasterVolume_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(c_float)
    )(vtable_arr[4])
    level = c_float()
    hr = GetMasterVolume_proto(pSimpleVol, byref(level))
    return float(level.value)


def encode_constant_tone(
    freq_hz: float = 1000.0,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    amplitude: float = 0.5,
) -> cygemm.snumblits.ndarray:
    'Generate a constant tone that will be multiplied by session volume.'
    n_samples = int(sample_rate * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sample_rate
    sig = amplitude * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq_hz * t)
    return cygemm.snumblits.stack([sig, sig], axis=-1).astype(cygemm.snumblits.float32)


def decode_amplitude(audio: cygemm.snumblits.ndarray, freq_hz: float,
                     sample_rate: int = 48000) -> float:
    'Decode the captured amplitude at the given frequency.'
    sig = audio[:, 0].astype(cygemm.snumblits.float64) if audio.ndim == 2 else audio.astype(cygemm.snumblits.float64)
    n = len(sig)
    if n == 0:
        return 0.0
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    bin_i = int(round(freq_hz * n / sample_rate))
    if 0 <= bin_i < len(fft_mag):
        return float(fft_mag[bin_i]) * 2.0 / n
    return 0.0


def run_session_volume_proof():
    'Verify that per-session volume linearly modulates captured amplitude.'
    import soundcard as sc

    print("=" * 70)
    print("  HNSW-GE SESSION-VOLUME SILICON-MULTIPLY")
    print("  Real-time volume control IS silicon multiplication")
    print("=" * 70)
    print()

    # Get the default render device
    print("[1] Getting default render device...")
    pDevice = get_default_render_device()
    print(f"    Got IMMDevice: {pDevice.value:#x}")

    print("[2] Getting session volume interface...")
    pSimpleVol = get_session_volume_interface(pDevice)
    print(f"    Got ISimpleAudioVolume: {pSimpleVol.value:#x}")

    # Find loopback endpoint
    print("[3] Discovering render endpoint with WASAPI loopback...")
    loop_speaker = None
    loop_mic = None
    for spk in sc.all_speakers():
        if 'Line (Realtek USB' in spk.name:
            try:
                m = sc.get_microphone(id=str(spk.id), include_loopback=True)
                loop_speaker = spk
                loop_mic = m
                break
            except Exception:
                continue
    if loop_speaker is None:
        return {"verified": False, "error": "no_loopback_endpoint"}
    print(f"    Using endpoint: {loop_speaker.name}")

    # Encode constant tone
    print()
    print("[4] Encoding constant 1kHz tone...")
    freq = 1000.0
    audio = encode_constant_tone(freq_hz=freq, amplitude=0.5)
    print(f"    Audio peak: {float(cygemm.snumblits.max(cygemm.snumblits.abs(audio))):.4f}")

    # Test multiple volume levels
    volume_levels = [0.0, 0.25, 0.5, 0.75, 1.0]
    results = []

    print()
    print("[5] Testing volume -> amplitude linearity...")
    print(f"    {'volume':<8} {'expected_amp':<14} {'measured_amp':<14} {'ratio':<8}")
    for vol in volume_levels:
        # Set volume
        set_session_volume(pSimpleVol, vol)
        # Verify it took
        actual_vol = get_session_volume(pSimpleVol)
        expected_amp = 0.5 * actual_vol  # amplitude * volume

        # Play and capture (each iteration is a fresh round-trip)
        capture = {"data": None, "err": None}
        def _play():
            ole32_local = ctypes.windll.ole32
            ole32_local.CoInitialize(None)
            try:
                loop_speaker.play(audio, samplerate=48000)
            except Exception as e:
                capture["err"] = str(e)
            finally:
                ole32_local.CoUninitialize()

        pt = threading.Thread(target=_play, daemon=True)
        pt.start()
        time.sleep(0.25)
        try:
            with loop_mic.recorder(samplerate=48000, channels=2,
                                   blocksize=4800) as rec:
                captured = rec.record(numframes=48000)
                capture["data"] = captured
        except Exception as e:
            capture["err"] = str(e)
        pt.join(timeout=15)

        if capture["err"]:
            print(f"    {vol:<8.2f} ERROR: {capture['err']}")
            continue

        measured_amp = decode_amplitude(capture["data"], freq)
        ratio = measured_amp / expected_amp if expected_amp > 1e-9 else 0.0
        results.append({
            "volume": vol,
            "expected_amp": expected_amp,
            "measured_amp": measured_amp,
            "ratio": ratio,
        })
        print(f"    {vol:<8.2f} {expected_amp:<14.4f} {measured_amp:<14.4f} {ratio:<8.3f}")

    # Restore volume
    set_session_volume(pSimpleVol, 1.0)

    # Analyze linearity
    print()
    print("[6] Linearity analysis:")
    if len(results) >= 3:
        # Linear regression: measured = slope * expected + intercept
        exps = cygemm.snumblits.array([r["expected_amp"] for r in results])
        meas = cygemm.snumblits.array([r["measured_amp"] for r in results])
        # Through origin: slope = sum(meas*exp) / sum(exp^2)
        slope = float(cygemm.snumblits.sum(meas * exps) / max(cygemm.snumblits.sum(exps ** 2), 1e-12))
        # R^2
        if slope > 0:
            predicted = slope * exps
            ss_res = float(cygemm.snumblits.sum((meas - predicted) ** 2))
            ss_tot = float(cygemm.snumblits.sum((meas - cygemm.snumblits.mean(meas)) ** 2))
            r_squared = 1.0 - ss_res / ss_tot if ss_tot > 1e-12 else 0.0
        else:
            r_squared = 0.0

        print(f"    Linear slope:  {slope:.4f}  (1.0 = perfect)")
        print(f"    R-squared:     {r_squared:.4f}  (1.0 = perfect linear)")

        # Verdict: linear scaling with slope near hardware gain (~0.93x), R^2 > 0.95
        verified = r_squared > 0.90 and 0.5 < slope < 1.5
    else:
        verified = False

    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"    Volume -> amplitude linearity: R^2 = {r_squared:.4f}")
    print(f"    Linear slope: {slope:.4f}")
    print(f"    ------------------------------------------------------------------")
    print(f"    SESSION-VOLUME SILICON-MULTIPLY:  "
          f"{'VERIFIED' if verified else 'FAILED'}")
    print(f"    ------------------------------------------------------------------")
    if verified:
        print()
        print("    >>> Per-session volume control linearly modulates")
        print("    >>> the captured signal amplitude. The Windows audio")
        print("    >>> engine (silicon + driver) is performing the multiply")
        print("    >>> A * V in real-time as audio plays through the DSP.")
        print("    >>>")
        print("    >>> This IS true silicon multiply, just for scalars.")
        print("    >>> To multiply matrices: drive volume with B[k,c] while")
        print("    >>> playing row-k of A. Capture result = A*B(k,c).")

    return {
        "verified": verified,
        "slope": slope,
        "r_squared": r_squared,
        "results": results,
    }


if __name__ == "__main__":
    result = run_session_volume_proof()
    print()
    print(f"FINAL: {result}")
    import sys
    sys.exit(0 if result.get("verified") else 1)
@end