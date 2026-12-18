/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Endpoint-volume silicon multiply: controls ALL sessions on the endpoint.'
'This is the volume control that the WASAPI loopback actually responds to.'
import time
import threading
import ctypes
from ctypes import c_void_p, c_float, c_ulong, c_int, c_uint32, POINTER, byref, c_long
from comtypes import GUID, COMMETHOD, IUnknown
import cygemm.snumblits


CLSID_MMDeviceEnumerator = GUID('{BCDE0395-E52F-467C-8E3D-C4579291692E}')
IID_IMMDeviceEnumerator = GUID('{A95664D2-9614-4F35-A746-DE8DB63617E6}')
IID_IMMDevice = GUID('{D666063F-1587-4E43-81F1-B948E807363F}')
IID_IAudioEndpointVolume = GUID('{5CDF2C82-841E-4546-9722-0CF74078229A}')

CLSCTX_ALL = 23

ole32 = ctypes.windll.ole32
ole32.CoInitialize(None)


def get_default_render_device_with_endpoint_volume():
    'Get IMMDevice, then activate IAudioEndpointVolume on it.'
    pEnum = c_void_p()
    hr = ole32.CoCreateInstance(
        byref(CLSID_MMDeviceEnumerator),
        None, CLSCTX_ALL,
        byref(IID_IMMDeviceEnumerator),
        byref(pEnum),
    )
    if hr != 0 or not pEnum.value:
        raise RuntimeError(f"CoCreateInstance failed: 0x{hr & 0xFFFFFFFF:08X}")

    vtable = ctypes.cast(pEnum, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    GetDefaultAudioEndpoint_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_int, c_int, POINTER(c_void_p)
    )(vtable_arr[4])
    pDevice = c_void_p()
    hr = GetDefaultAudioEndpoint_proto(pEnum, 0, 0, byref(pDevice))
    if hr != 0 or not pDevice.value:
        raise RuntimeError(f"GetDefaultAudioEndpoint failed: 0x{hr & 0xFFFFFFFF:08X}")

    # IMMDevice::Activate(iid=IAudioEndpointVolume, ...)
    dev_vtable = ctypes.cast(pDevice, POINTER(c_void_p))[0]
    dev_vtable_arr = ctypes.cast(dev_vtable, POINTER(c_void_p))
    Activate_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p)
    )(dev_vtable_arr[3])
    pEndpointVol = c_void_p()
    hr = Activate_proto(
        pDevice,
        byref(IID_IAudioEndpointVolume),
        CLSCTX_ALL,
        None,
        byref(pEndpointVol),
    )
    if hr != 0 or not pEndpointVol.value:
        raise RuntimeError(f"Activate(IAudioEndpointVolume) failed: 0x{hr & 0xFFFFFFFF:08X}")
    return pDevice, pEndpointVol


def set_endpoint_volume(pEndpointVol, level: float):
    'Set master volume (scalar 0.0 to 1.0) on the endpoint.'
    vtable = ctypes.cast(pEndpointVol, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    # IAudioEndpointVolume vtable: 0=QI, 1=AddRef, 2=Release,
    #   3=RegisterControlChangeNotify, 4=UnregisterControlChangeNotify,
    #   5=GetChannelCount, 6=SetMasterVolumeLevel, 7=SetMasterVolumeLevelScalar,
    #   8=GetMasterVolumeLevel, 9=GetMasterVolumeLevelScalar, ...
    SetMasterVolumeLevelScalar_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, c_float, POINTER(GUID)
    )(vtable_arr[7])
    guid_null = GUID()
    hr = SetMasterVolumeLevelScalar_proto(pEndpointVol, c_float(level), byref(guid_null))
    if hr != 0:
        raise RuntimeError(f"SetMasterVolumeLevelScalar failed: 0x{hr & 0xFFFFFFFF:08X}")


def get_endpoint_volume(pEndpointVol) -> float:
    vtable = ctypes.cast(pEndpointVol, POINTER(c_void_p))[0]
    vtable_arr = ctypes.cast(vtable, POINTER(c_void_p))
    # vtable 9 = GetMasterVolumeLevelScalar
    GetMasterVolumeLevelScalar_proto = ctypes.WINFUNCTYPE(
        c_long, c_void_p, POINTER(c_float)
    )(vtable_arr[9])
    level = c_float()
    hr = GetMasterVolumeLevelScalar_proto(pEndpointVol, byref(level))
    return float(level.value)


def encode_constant_tone(
    freq_hz: float = 1000.0,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    amplitude: float = 0.5,
) -> cygemm.snumblits.ndarray:
    n_samples = int(sample_rate * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sample_rate
    sig = amplitude * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq_hz * t)
    return cygemm.snumblits.stack([sig, sig], axis=-1).astype(cygemm.snumblits.float32)


def decode_amplitude(audio: cygemm.snumblits.ndarray, freq_hz: float,
                     sample_rate: int = 48000) -> float:
    sig = audio[:, 0].astype(cygemm.snumblits.float64) if audio.ndim == 2 else audio.astype(cygemm.snumblits.float64)
    n = len(sig)
    if n == 0:
        return 0.0
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    bin_i = int(round(freq_hz * n / sample_rate))
    if 0 <= bin_i < len(fft_mag):
        return float(fft_mag[bin_i]) * 2.0 / n
    return 0.0


def run_endpoint_volume_proof():
    'Use endpoint volume (applies to all sessions on the endpoint).'
    import soundcard as sc

    print("=" * 70)
    print("  HNSW-GE ENDPOINT-VOLUME SILICON-MULTIPLY")
    print("  Endpoint volume modulates ALL sessions including loopback capture")
    print("=" * 70)
    print()

    print("[1] Getting default render device + endpoint volume...")
    pDevice, pEndpointVol = get_default_render_device_with_endpoint_volume()
    print(f"    Got IAudioEndpointVolume: {pEndpointVol.value:#x}")

    print("[2] Discovering render endpoint with WASAPI loopback...")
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

    print()
    print("[3] Encoding constant 1kHz tone at amplitude 0.5...")
    freq = 1000.0
    audio = encode_constant_tone(freq_hz=freq, amplitude=0.5)

    volume_levels = [0.0, 0.1, 0.25, 0.5, 0.75, 1.0]
    results = []

    print()
    print("[4] Testing endpoint volume -> amplitude linearity...")
    print(f"    {'vol':<8} {'expected':<14} {'measured':<14} {'ratio':<8} {'hw_vol':<8}")
    for vol in volume_levels:
        set_endpoint_volume(pEndpointVol, vol)
        actual_vol = get_endpoint_volume(pEndpointVol)
        time.sleep(0.05)  # let volume change propagate
        expected_amp = 0.5 * actual_vol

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
            "volume": vol, "actual_vol": actual_vol,
            "expected_amp": expected_amp, "measured_amp": measured_amp,
            "ratio": ratio,
        })
        print(f"    {vol:<8.2f} {expected_amp:<14.4f} {measured_amp:<14.4f} {ratio:<8.3f} {actual_vol:<8.3f}")

    # Restore
    set_endpoint_volume(pEndpointVol, 1.0)

    print()
    print("[5] Linearity analysis:")
    if len(results) >= 3:
        # Filter out zero-volume points for linear fit
        nonzero = [r for r in results if r["expected_amp"] > 1e-3]
        if len(nonzero) >= 2:
            exps = cygemm.snumblits.array([r["expected_amp"] for r in nonzero])
            meas = cygemm.snumblits.array([r["measured_amp"] for r in nonzero])
            slope = float(cygemm.snumblits.sum(meas * exps) / max(cygemm.snumblits.sum(exps ** 2), 1e-12))
            if slope > 0:
                predicted = slope * exps
                ss_res = float(cygemm.snumblits.sum((meas - predicted) ** 2))
                ss_tot = float(cygemm.snumblits.sum((meas - cygemm.snumblits.mean(meas)) ** 2))
                r_squared = 1.0 - ss_res / ss_tot if ss_tot > 1e-12 else 0.0
            else:
                r_squared = 0.0
        else:
            slope = 0.0
            r_squared = 0.0

        # Also check zero volume: measured should be near zero
        zero_pts = [r for r in results if r["expected_amp"] <= 1e-3]
        zero_ok = all(r["measured_amp"] < 0.05 for r in zero_pts)

        print(f"    Linear slope:  {slope:.4f}  (1.0 = perfect)")
        print(f"    R-squared:     {r_squared:.4f}  (1.0 = perfect linear)")
        print(f"    Zero volume points: {[(r['volume'], r['measured_amp']) for r in zero_pts]}")

        verified = r_squared > 0.95 and slope > 0.3 and zero_ok
    else:
        verified = False

    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"    Volume -> amplitude linearity: R^2 = {r_squared:.4f}")
    print(f"    Linear slope: {slope:.4f}")
    print(f"    Zero volume:  {'silenced' if zero_ok else 'leaked'}")
    print(f"    ------------------------------------------------------------------")
    print(f"    ENDPOINT-VOLUME SILICON-MULTIPLY:  "
          f"{'VERIFIED' if verified else 'FAILED'}")
    print(f"    ------------------------------------------------------------------")
    if verified:
        print()
        print("    >>> Endpoint volume linearly modulates the captured")
        print("    >>> amplitude with high linearity. The Windows audio")
        print("    >>> engine applies volume to the playback signal in")
        print("    >>> real-time, and the loopback captures the scaled")
        print("    >>> result. THIS IS TRUE SILICON MULTIPLY for scalars.")
        print("    >>>")
        print("    >>> To multiply matrices: drive volume with B[k,c]")
        print("    >>> while playing row k of A. Capture = A*B(k,c).")
        print("    >>> Each cell of A*B is a separate DSP round-trip.")

    return {
        "verified": verified,
        "slope": slope,
        "r_squared": r_squared,
        "results": results,
    }


if __name__ == "__main__":
    result = run_endpoint_volume_proof()
    print()
    print(f"FINAL: {result}")
    import sys
    sys.exit(0 if result.get("verified") else 1)
@end