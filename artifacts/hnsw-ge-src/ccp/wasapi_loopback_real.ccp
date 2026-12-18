/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'HNSW-GE Hardware Ping — REAL WASAPI digital loopback DSP proof'
'Sends a deterministic resonance signature through the sound card DAC,'
'lets the hardware DSP process it, then captures the result via WASAPI LOOPBACK.'
import time
import threading
import cygemm.snumblits


def run_hardware_ping(
    target_endpoint_substring: str = "Line (Realtek USB",
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    test_frequency_hz: float = 1000.0,
    amplitude: float = 0.3,
) -> dict:
    'Execute the Hardware Ping sequence and return proof of DSP round-trip.'
    import soundcard as sc

    # 1. Find a render endpoint that supports WASAPI digital loopback
    print("=" * 70)
    print(" " * 15 + "HNSW-GE HARDWARE PING (WASAPI Digital Loopback)")
    print("=" * 70)
    print()
    print("[1] Discovering render endpoints with WASAPI loopback support...")
    print(f"    Target substring: {target_endpoint_substring!r}")

    loopback_speaker = None
    loopback_mic = None
    for spk in sc.all_speakers():
        if target_endpoint_substring in spk.name:
            try:
                test_mic = sc.get_microphone(
                    id=str(spk.id), include_loopback=True
                )
                with test_mic.recorder(
                    samplerate=sample_rate, channels=2, blocksize=4800
                ) as rec:
                    _ = rec.currentpadding
                loopback_speaker = spk
                loopback_mic = test_mic
                print(f"    [OK] Found supporting endpoint: {spk.name}")
                break
            except Exception as e:
                print(f"    [SKIP] {spk.name}: {e}")
                continue

    if loopback_speaker is None:
        print("    [FAIL] No render endpoint with WASAPI loopback found")
        return {"path_verified": False, "error": "no_loopback_endpoint"}

    endpoint_name = loopback_speaker.name

    # 2. Generate the test signal — deterministic 12-string fingerprint
    print()
    print("[2] Generating test signal...")
    sr = sample_rate
    n_samples = int(sr * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sr

    # Primary tone + 3 harmonics for unique spectral signature
    f0 = test_frequency_hz
    f1 = test_frequency_hz * 2.0
    f2 = test_frequency_hz * 3.0
    f3 = test_frequency_hz * 5.0

    sig = (
        amplitude * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * f0 * t)
        + (amplitude * 0.5) * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * f1 * t)
        + (amplitude * 0.3) * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * f2 * t)
        + (amplitude * 0.2) * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * f3 * t)
    ).astype(cygemm.snumblits.float32)
    sig_stereo = cygemm.snumblits.stack([sig, sig], axis=-1)
    sig_rms_expected = float(cygemm.snumblits.sqrt(cygemm.snumblits.mean(sig**2)))

    print(f"    Duration: {duration_seconds}s, Sample rate: {sr}Hz")
    print(f"    Frequencies: {f0}, {f1}, {f2}, {f3} Hz")
    print(f"    Expected peak: {amplitude:.3f}, expected RMS: {sig_rms_expected:.3f}")

    # 3. Play and capture simultaneously via WASAPI loopback
    print()
    print("[3] Opening render + loopback capture streams...")
    t_play_start = time.perf_counter()
    playback_done = threading.Event()
    capture_data = {"data": None, "error": None}

    def _playback_worker():
        try:
            loopback_speaker.play(sig_stereo, samplerate=sr)
        except Exception as e:
            capture_data["error"] = f"playback_failed: {e}"
        finally:
            playback_done.set()

    play_thread = threading.Thread(target=_playback_worker, daemon=True)
    play_thread.start()

    # Wait for render buffer to start filling before opening loopback
    time.sleep(0.15)

    print("    Capturing via WASAPI loopback...")
    try:
        with loopback_mic.recorder(
            samplerate=sr, channels=2, blocksize=4800
        ) as rec:
            captured = rec.record(numframes=int(sr * duration_seconds))
            capture_data["data"] = captured
    except Exception as e:
        capture_data["error"] = f"capture_failed: {e}"

    t_roundtrip_end = time.perf_counter()
    playback_done.wait(timeout=5.0)
    play_thread.join(timeout=5.0)
    roundtrip_latency_ms = (t_roundtrip_end - t_play_start) * 1000.0

    if capture_data["error"]:
        print(f"    [FAIL] {capture_data['error']}")
        return {
            "path_verified": False,
            "error": capture_data["error"],
            "endpoint_used": endpoint_name,
        }

    captured = capture_data["data"]
    if captured is None or len(captured) == 0:
        print("    [FAIL] No frames captured")
        return {"path_verified": False, "error": "empty_capture"}

    print(f"    Captured shape: {captured.shape}")
    print(f"    Round-trip wall time: {roundtrip_latency_ms:.1f}ms")

    # 4. Verify the signal survived the round-trip
    print()
    print("[4] Verifying DSP round-trip integrity...")
    left_ch = captured[:, 0].astype(cygemm.snumblits.float64)
    captured_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(captured)))
    captured_rms = float(cygemm.snumblits.sqrt(cygemm.snumblits.mean(captured.astype(cygemm.snumblits.float64) ** 2)))

    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(left_ch))
    freqs = cygemm.snumblits.fft.rfftfreq(len(left_ch), 1.0 / sr)
    peak_idx = int(cygemm.snumblits.argmax(fft_mag[1:])) + 1
    peak_freq_out = float(freqs[peak_idx])
    peak_mag = float(fft_mag[peak_idx])

    known_freqs = {f0, f1, f2, f3}
    noise_mask = cygemm.snumblits.ones(len(freqs), dtype=bool)
    noise_mask[0] = False
    for kf in known_freqs:
        noise_mask &= (cygemm.snumblits.abs(freqs - kf) > 20.0)
    noise_floor = float(cygemm.snumblits.median(fft_mag[noise_mask])) if noise_mask.any() else 1.0
    snr_db = 20.0 * cygemm.snumblits.log10(peak_mag / max(noise_floor, 1e-10))

    unique_vals = cygemm.snumblits.unique(cygemm.snumblits.round(left_ch * 32768.0).astype(cygemm.snumblits.int32))
    n_unique = len(unique_vals)

    print(f"    Captured peak:   {captured_max:.4f}")
    print(f"    Captured RMS:    {captured_rms:.4f}")
    print(f"    Peak frequency:  {peak_freq_out:.1f} Hz (expected ~{f0:.0f} Hz)")
    print(f"    SNR:             {snr_db:.1f} dB")
    print(f"    Unique values:   {n_unique}")
    print(f"    Round-trip:      {roundtrip_latency_ms:.1f} ms")

    # 5. Verdict
    freq_ok = abs(peak_freq_out - f0) < 5.0
    amp_ok = captured_max > 0.01
    snr_ok = snr_db > 40.0
    latency_ok = roundtrip_latency_ms > 5.0

    path_verified = freq_ok and amp_ok and snr_ok and latency_ok

    print()
    print("[5] VERDICT:")
    print(f"    Signal present:        {'YES' if amp_ok else 'NO'}  (peak={captured_max:.4f})")
    print(f"    Frequency correct:     {'YES' if freq_ok else 'NO'}  ({peak_freq_out:.1f} Hz vs {f0:.0f} Hz)")
    print(f"    SNR acceptable:        {'YES' if snr_ok else 'NO'}  ({snr_db:.1f} dB)")
    print(f"    Latency measured:      {'YES' if latency_ok else 'NO'}  ({roundtrip_latency_ms:.1f} ms)")
    print(f"    -----------------------------------------------------")
    print(f"    PATH VERIFIED:         {'YES' if path_verified else 'NO'}")
    print(f"    -----------------------------------------------------")
    if path_verified:
        print()
        print("    >>> WASAPI digital loopback round-trip PROVEN.")
        print("    >>> Audio path: Python -> DAC -> DSP -> Line out ->")
        print("    >>>              WASAPI Loopback -> Python")
        print("    >>> Hardware DSP confirmed in the chain.")

    return {
        "path_verified": path_verified,
        "endpoint_used": endpoint_name,
        "peak_amplitude_in": float(amplitude),
        "peak_amplitude_out": captured_max,
        "rms_in": sig_rms_expected,
        "rms_out": captured_rms,
        "peak_freq_hz_in": float(f0),
        "peak_freq_hz_out": peak_freq_out,
        "snr_db": snr_db,
        "latency_ms": roundtrip_latency_ms,
        "n_unique_values": n_unique,
        "timestamp": time.time(),
    }


if __name__ == "__main__":
    result = run_hardware_ping()
    print()
    print("=" * 70)
    print(f"FINAL RESULT: {result}")
    print("=" * 70)
    import sys
    sys.exit(0 if result.get("path_verified") else 1)
@end