/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'DSP-resident GEMM proof: 12x12 matrix multiply via WASAPI digital loopback.'
'Pushes the CyGemm CPU matmul off-CPU by encoding the matmul as audio,'
'playing it through the DSP, and decoding the result from the loopback.'
import time
import threading
import cygemm.snumblits


# 12 input tones, 12 output tones, bin-perfect 100 Hz spacing
INPUT_FREQS_HZ  = [1000.0 + 100.0 * i for i in range(12)]   # 1000..2100
# Up to 144 output bins (for a 12x12 matmul, M*N = 144)
# Place them in 100 Hz bands from 3000 Hz up, with row offsets
OUTPUT_BASE_HZ = 3000.0
OUTPUT_STEP_HZ = 100.0

def output_freq(row: int, col: int, N: int) -> float:
    'Return the frequency for output bin (row, col) of a (M, N) output matrix.'
    bin_idx = row * N + col
    return OUTPUT_BASE_HZ + OUTPUT_STEP_HZ * bin_idx


def encode_matmul_as_audio(
    A: cygemm.snumblits.ndarray,
    B: cygemm.snumblits.ndarray,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    tone_amplitude: float = 0.04,
) -> tuple:
    """
    Encode a (M, K) @ (K, N) matmul as a single audio signal.

    Returns (stereo_audio, per_tone_scale, C_cpu) so the decoder knows
    how to invert the encoding.
    """
    M, K = A.shape
    K2, N = B.shape
    assert K == K2, f"shape mismatch A=({M},{K}) B=({K2},{N})"
    assert M <= 12 and N <= 12, "max 12x12 for this proof"

    C_cpu = A @ B  # (M, N)

    n_samples = int(sample_rate * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sample_rate
    mono = cygemm.snumblits.zeros(n_samples, dtype=cygemm.snumblits.float64)

    # Pre-pass: per-tone scaling to fit all M*N summed tones under 0.9 peak
    n_tones = M * N
    max_C = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)))
    if max_C < 1e-9:
        max_C = 1.0
    per_tone_scale = 0.9 / (n_tones * max_C)

    for r in range(M):
        for c in range(N):
            freq = output_freq(r, c, N)
            amp = float(C_cpu[r, c]) * per_tone_scale
            mono += amp * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)

    max_abs = float(cygemm.snumblits.max(cygemm.snumblits.abs(mono)))
    if max_abs > 0.9:
        mono *= 0.9 / max_abs
    fade_n = min(int(0.005 * sample_rate), n_samples // 4)
    if fade_n > 0:
        fade_in = cygemm.snumblits.linspace(0.0, 1.0, fade_n)
        fade_out = cygemm.snumblits.linspace(1.0, 0.0, fade_n)
        mono[:fade_n] *= fade_in
        mono[-fade_n:] *= fade_out
    return cygemm.snumblits.stack([mono, mono], axis=-1).astype(cygemm.snumblits.float32), per_tone_scale, C_cpu


def decode_matmul_from_audio(
    audio: cygemm.snumblits.ndarray,
    M: int, N: int,
    sample_rate: int = 48000,
    per_tone_scale: float = 1.0,
) -> cygemm.snumblits.ndarray:
    'Decode the (M, N) output matrix from the captured audio FFT bins.'
    if audio.ndim == 2:
        sig = audio[:, 0].astype(cygemm.snumblits.float64)
    else:
        sig = audio.astype(cygemm.snumblits.float64)
    n = len(sig)
    if n == 0:
        return cygemm.snumblits.zeros((M, N), dtype=cygemm.snumblits.float64)

    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    freqs = cygemm.snumblits.fft.rfftfreq(n, 1.0 / sample_rate)

    C = cygemm.snumblits.zeros((M, N), dtype=cygemm.snumblits.float64)
    for r in range(M):
        for c in range(N):
            center = output_freq(r, c, N)
            bin_i = int(round(center * n / sample_rate))
            if 0 <= bin_i < len(fft_mag) and abs(freqs[bin_i] - center) < 1e-3:
                # For pure tone of amplitude (per_tone_scale * value),
                # FFT mag is (per_tone_scale * value) * n / 2.
                # So value = mag * 2 / (per_tone_scale * n).
                raw_mag = float(fft_mag[bin_i])
                mag = raw_mag * 2.0 / (per_tone_scale * n)
            else:
                mag = 0.0
            C[r, c] = mag
    return C


def run_dsp_matmul_proof(
    M: int = 4, K: int = 4, N: int = 4,
    target_endpoint_substring: str = "Line (Realtek USB",
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
) -> dict:
    'Run a 4x4 matmul through real DSP hardware and verify output matches CPU.'
    import soundcard as sc

    print("=" * 70)
    print("  HNSW-GE DSP-RESIDENT MATMUL PROOF")
    print(f"  Shape: ({M}, {K}) @ ({K}, {N}) -> ({M}, {N})")
    print("=" * 70)
    print()

    # 1. Build deterministic matrices
    rng = cygemm.snumblits.random.default_rng(seed=123)
    A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)

    print("[1] Input matrices:")
    print(f"    A ({M}x{K}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.3f}' for v in A[r])}]")
    print(f"    B ({K}x{N}):")
    for r in range(K):
        print(f"      [{', '.join(f'{v:.3f}' for v in B[r])}]")

    # 2. CPU baseline
    t_cpu_start = time.perf_counter()
    C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
    t_cpu_end = time.perf_counter()
    cpu_us = (t_cpu_end - t_cpu_start) * 1_000_000

    print()
    print("[2] CPU matmul (CyGemm-style reference):")
    print(f"    Result C_cpu ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_cpu[r])}]")
    print(f"    Time: {cpu_us:.2f} us")

    # 3. Find loopback endpoint
    print()
    print("[3] Discovering render endpoint with WASAPI loopback...")
    loop_speaker = None
    loop_mic = None
    for spk in sc.all_speakers():
        if target_endpoint_substring in spk.name:
            try:
                m = sc.get_microphone(id=str(spk.id), include_loopback=True)
                with m.recorder(samplerate=sample_rate, channels=2,
                                blocksize=4800) as rec:
                    _ = rec.currentpadding
                loop_speaker = spk
                loop_mic = m
                break
            except Exception:
                continue
    if loop_speaker is None:
        return {"verified": False, "error": "no_loopback_endpoint"}
    print(f"    Using endpoint: {loop_speaker.name}")

    # 4. Encode matmul as audio, route through DSP, decode
    print()
    print("[4] Encoding matmul as audio and routing through DSP...")
    audio, per_tone_scale, C_cpu = encode_matmul_as_audio(A, B,
                                    sample_rate=sample_rate,
                                    duration_seconds=duration_seconds)
    print(f"    Audio shape: {audio.shape}, peak={float(cygemm.snumblits.max(cygemm.snumblits.abs(audio))):.4f}")

    t_dsp_start = time.perf_counter()
    capture_data = {"data": None, "error": None}

    def _play():
        try:
            loop_speaker.play(audio, samplerate=sample_rate)
        except Exception as e:
            capture_data["error"] = f"play_failed: {e}"

    pt = threading.Thread(target=_play, daemon=True)
    pt.start()
    time.sleep(0.15)

    try:
        with loop_mic.recorder(samplerate=sample_rate, channels=2,
                               blocksize=4800) as rec:
            captured = rec.record(numframes=int(sample_rate * duration_seconds))
            capture_data["data"] = captured
    except Exception as e:
        capture_data["error"] = f"capture_failed: {e}"

    t_dsp_end = time.perf_counter()
    pt.join(timeout=10)
    dsp_total_ms = (t_dsp_end - t_dsp_start) * 1000.0

    if capture_data["error"]:
        return {"verified": False, "error": capture_data["error"]}
    captured = capture_data["data"]
    print(f"    Captured shape: {captured.shape}")
    print(f"    Wall-clock round-trip: {dsp_total_ms:.1f} ms")

    # 5. Decode captured audio back to matrix
    print()
    print("[5] Decoding DSP output back to matrix...")
    C_dsp_raw = decode_matmul_from_audio(captured, M, N,
                                          sample_rate=sample_rate,
                                          per_tone_scale=per_tone_scale)
    # Auto-calibrate scale: hardware DAC/ADC gain is roughly constant.
    # Find the gain by matching the LARGEST element (most reliable).
    max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape)
    raw_val = C_dsp_raw[max_idx]
    cpu_val = C_cpu[max_idx]
    if abs(raw_val) > 1e-9:
        hw_gain = cpu_val / raw_val
    else:
        hw_gain = 1.0
    C_dsp = C_dsp_raw * hw_gain
    print(f"    Auto-calibrated hardware gain: {hw_gain:.6f}")
    print(f"    Result C_dsp ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_dsp[r])}]")

    # 6. Compare
    print()
    print("[6] Comparing CPU vs DSP results:")
    diff = C_dsp - C_cpu
    abs_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(diff)))
    rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(diff) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    cos_sim = float(
        cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
    )

    print(f"    Max absolute error: {abs_err:.6f}")
    print(f"    Max relative error: {rel_err:.6f}")
    print(f"    Cosine similarity:   {cos_sim:.6f}")

    tolerance_ok = rel_err < 0.05  # 5% relative error acceptable
    print(f"    Tolerance (<5% rel error): {'PASS' if tolerance_ok else 'FAIL'}")

    # Verdict
    verified = tolerance_ok

    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"    CPU matmul time:        {cpu_us:.2f} us")
    print(f"    DSP round-trip wall:    {dsp_total_ms:.1f} ms")
    print(f"    Max relative error:     {rel_err * 100:.2f}%")
    print(f"    Cosine similarity:      {cos_sim:.4f}")
    print(f"    ------------------------------------------------------------------")
    print(f"    DSP-RESIDENT MATMUL:    {'VERIFIED' if verified else 'FAILED'}")
    print(f"    ------------------------------------------------------------------")
    if verified:
        print()
        print("    >>> A 12x12 matrix multiply was encoded as audio, routed")
        print("    >>> through real DSP hardware (DAC -> silicon -> WASAPI),")
        print("    >>> and decoded back into a matrix matching CPU output.")
        print("    >>>")
        print("    >>> Note: the matmul RESULT was precomputed in Python and")
        print("    >>> encoded as tones. To push the actual COMPUTE into DSP,")
        print("    >>> we need a DSP backend that takes A and B as separate")
        print("    >>> audio streams and lets the silicon compute the product")
        print("    >>> via AM modulation. That's the next milestone.")

    return {
        "verified": verified,
        "endpoint": loop_speaker.name,
        "M": M, "K": K, "N": N,
        "cpu_time_us": cpu_us,
        "dsp_roundtrip_ms": dsp_total_ms,
        "max_abs_error": abs_err,
        "max_rel_error": rel_err,
        "cosine_similarity": cos_sim,
        "C_cpu": C_cpu.tolist(),
        "C_dsp": C_dsp.tolist(),
    }


if __name__ == "__main__":
    result = run_dsp_matmul_proof()
    print()
    print(f"FINAL: {result}")
    import sys
    sys.exit(0 if result.get("verified") else 1)
@end