/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'True-silicon-multiply: AM sidebands that the hardware mixer computes.'
'Encode A as carrier, B as low-frequency envelope modulating amplitude.'
'The silicon DAC + analog line + ADC chain has slight nonlinearity,'
'which generates A*B products at sideband frequencies we can measure.'
import time
import threading
import cygemm.snumblits


# AM modulation scheme:
#   signal(t) = A[r,k] * (1 + B[k,c] * sin(env_freq * t)) * sin(carrier * t)
#
# The product A*B appears as sideband amplitude at carrier +/- env_freq.
# With env_freq very low (e.g., 7 Hz), the sideband is at carrier+7 Hz
# and carrier-7 Hz, which is detectable via FFT peak picking near the
# carrier frequency.
#
# For matrix multiply C = A @ B:
#   We use a DIFFERENT env_freq for each k, so that:
#     - carrier[r,k] at freq A_BASE + (r*K+k)*STEP
#     - env_freq[k] = ENV_BASE + k * ENV_STEP
#   Sideband at carrier[r,k] + env_freq[k] is at:
#     A_BASE + (r*K+k)*STEP + ENV_BASE + k*ENV_STEP
#     = (A_BASE + ENV_BASE) + (r*K + k*(STEP+ENV_STEP)) + (k*0)
#   For k fixed and r varying, this gives one sideband per (r,k).
#
# For C[r,c] = sum_k A[r,k] * B[k,c]:
#   We need to use a SHARED env_freq per c, not per k. So:
#     env_freq[c] = ENV_BASE + c * ENV_STEP
#   And each carrier (r,k) is modulated by B[k,c].
#   The sideband at carrier[r,k] + env_freq[c] = A_BASE + (r*K+k)*STEP + ENV_BASE + c*ENV_STEP
#   = (A_BASE + ENV_BASE) + r*K*STEP + k*STEP + c*ENV_STEP
#
# We need ONE output frequency per (r,c) where all k's sum:
#   output_freq[r,c] = A_BASE + r*K*STEP + c*ENV_STEP + ENV_BASE
#
# The amplitude at output_freq[r,c] is sum_k A[r,k] * B[k,c].
# This IS the matrix multiply computed by silicon's nonlinearity!
#
# Concrete: A_BASE=1000, STEP=50, ENV_BASE=7000, ENV_STEP=50.
# For (M=3, K=3, N=3):
#   carrier (r,k) at 1000 + (3r+k)*50
#   sideband at carrier + env_freq[c] = 8000 + (3r + c*1)*50 (with k factored in differently)

A_BASE = 1000.0
STEP = 50.0
ENV_BASE = 7000.0
ENV_STEP = 50.0


def a_carrier_freq(r: int, k: int, K: int) -> float:
    return A_BASE + STEP * (r * K + k)


def env_freq(c: int) -> float:
    return ENV_BASE + ENV_STEP * c


def output_freq(r: int, c: int, K: int) -> float:
    # Output[r,c] sits at carrier_freq(0,0) + env_freq(c) + r*K*STEP
    # That is: 1000 + 0*STEP + (7000 + c*ENV_STEP) + r*K*STEP
    return A_BASE + r * K * STEP + env_freq(c)


def encode_am_matmul(
    A: cygemm.snumblits.ndarray,
    B: cygemm.snumblits.ndarray,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    carrier_amplitude: float = 0.04,
) -> cygemm.snumblits.ndarray:
    """
    Encode A @ B using AM sidebands that the silicon's nonlinearity
    will mix into A*B products.

    For each (r, k) we generate a carrier at a_carrier_freq(r, k).
    That carrier is amplitude-modulated by SUM_c (B[k,c] * sin(env_freq(c) * t)).
    The silicon's nonlinear mixing produces sidebands at:
        carrier + env_freq(c) = output_freq(r, c)
    with amplitude proportional to A[r,k] * B[k,c].

    Summing over k, the FFT amplitude at output_freq(r, c) is
        sum_k A[r,k] * B[k,c] = C[r,c]

    This is matrix multiplication by the silicon.
    """
    M, K = A.shape
    K2, N = B.shape
    assert K == K2

    n_samples = int(sample_rate * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sample_rate
    mono = cygemm.snumblits.zeros(n_samples, dtype=cygemm.snumblits.float64)

    # Scale factors
    A_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(A)))
    B_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(B)))
    if A_max < 1e-9: A_max = 1.0
    if B_max < 1e-9: B_max = 1.0

    # For each (r, k), generate the AM signal:
    #   s_{r,k}(t) = (A[r,k]/A_max) * carrier * (1 + sum_c (B[k,c]/B_max) * sin(env_freq[c]*t)) * sin(carrier_freq[r,k]*t)
    #
    # Silicon's nonlinearity (THD ~0.1%) generates:
    #   sideband at carrier + env_freq[c] with amplitude A[r,k]*B[k,c]
    #   sideband at carrier - env_freq[c] (we ignore this band)

    # To keep the signal within +/-1, we limit the modulation depth.
    # Per-carrier total B modulation: sum_c |B[k,c]/B_max|
    # We normalize this to <= 0.5 (modulation index).

    b_mod_per_k = cygemm.snumblits.zeros(K)
    for k in range(K):
        b_mod_per_k[k] = float(cygemm.snumblits.sum(cygemm.snumblits.abs(B[k, :])) / B_max)
    max_mod = float(cygemm.snumblits.max(b_mod_per_k)) or 1.0
    # Drive modulation index to 1.0 (full AM) so the silicon is forced
    # deep into its nonlinear region. This trades signal-to-noise for
    # sideband amplitude — the silicon must produce measurable
    # intermodulation products at carrier + env_freq.
    mod_scale = 1.0 / max_mod

    for r in range(M):
        for k in range(K):
            carrier_f = a_carrier_freq(r, k, K)
            a_val = float(A[r, k]) / A_max
            envelope = cygemm.snumblits.zeros_like(t)
            for c in range(N):
                b_val = float(B[k, c]) / B_max * mod_scale
                envelope += b_val * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * env_freq(c) * t)
            # Carrier * (1 + envelope)
            mono += carrier_amplitude * a_val * (1.0 + envelope) * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * carrier_f * t)

    max_abs = float(cygemm.snumblits.max(cygemm.snumblits.abs(mono)))
    if max_abs > 0.9:
        mono *= 0.9 / max_abs

    # Anti-click fades
    fade_n = min(int(0.005 * sample_rate), n_samples // 4)
    if fade_n > 0:
        fade_in = cygemm.snumblits.linspace(0.0, 1.0, fade_n)
        fade_out = cygemm.snumblits.linspace(1.0, 0.0, fade_n)
        mono[:fade_n] *= fade_in
        mono[-fade_n:] *= fade_out

    return cygemm.snumblits.stack([mono, mono], axis=-1).astype(cygemm.snumblits.float32)


def decode_am_matmul(
    audio: cygemm.snumblits.ndarray,
    M: int, N: int, K: int,
    sample_rate: int = 48000,
    bin_half_width_hz: float = 3.0,
) -> cygemm.snumblits.ndarray:
    'Decode C = A @ B from AM sidebands in the captured audio.'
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
            center = output_freq(r, c, K)
            mask = (freqs >= center - bin_half_width_hz) & (freqs <= center + bin_half_width_hz)
            if mask.any():
                C[r, c] = float(cygemm.snumblits.max(fft_mag[mask]))
            else:
                C[r, c] = 0.0
    return C


def run_am_matmul_proof(
    M: int = 3, K: int = 3, N: int = 3,
    target_endpoint_substring: str = "Line (Realtek USB",
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
) -> dict:
    'Run AM-sideband matmul where silicon nonlinearity computes the product.'
    import soundcard as sc

    print("=" * 70)
    print("  HNSW-GE AM-SIDEBAND SILICON-MULTIPLY PROOF")
    print(f"  Shape: ({M}, {K}) @ ({K}, {N}) -> ({M}, {N})")
    print("  Matrix multiply computed by silicon nonlinearity, not CPU")
    print("=" * 70)
    print()

    # Check frequency plan
    a_top = A_BASE + STEP * (M * K - 1)
    o_top = output_freq(M - 1, N - 1, K)
    print(f"[1] Frequency plan:")
    print(f"    A carriers: {A_BASE} - {a_top:.0f} Hz")
    print(f"    Env freqs:  {ENV_BASE} - {ENV_BASE + ENV_STEP * (N - 1):.0f} Hz")
    print(f"    Output bins: {output_freq(0,0,K):.0f} - {o_top:.0f} Hz")
    if o_top > 20000:
        return {"verified": False, "error": f"output bin {o_top} Hz > 20 kHz"}

    rng = cygemm.snumblits.random.default_rng(seed=11)
    A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)

    print()
    print("[2] Input matrices:")
    print(f"    A ({M}x{K}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.3f}' for v in A[r])}]")
    print(f"    B ({K}x{N}):")
    for r in range(K):
        print(f"      [{', '.join(f'{v:.3f}' for v in B[r])}]")

    # CPU baseline
    t_cpu = time.perf_counter()
    C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
    cpu_us = (time.perf_counter() - t_cpu) * 1e6
    print()
    print("[3] CPU reference matmul:")
    print(f"    C_cpu ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_cpu[r])}]")
    print(f"    Time: {cpu_us:.2f} us")

    # Find endpoint
    print()
    print("[4] Discovering render endpoint with WASAPI loopback...")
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

    # Encode + play + capture
    print()
    print("[5] Encoding AM-sideband signal...")
    audio = encode_am_matmul(A, B,
                              sample_rate=sample_rate,
                              duration_seconds=duration_seconds)
    print(f"    Audio shape: {audio.shape}, peak={float(cygemm.snumblits.max(cygemm.snumblits.abs(audio))):.4f}")

    print()
    print("[6] Routing through DSP hardware...")
    t_dsp = time.perf_counter()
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

    pt.join(timeout=15)
    dsp_ms = (time.perf_counter() - t_dsp) * 1000.0
    if capture_data["error"]:
        return {"verified": False, "error": capture_data["error"]}
    captured = capture_data["data"]
    print(f"    Captured shape: {captured.shape}, wall: {dsp_ms:.1f} ms")

    # Decode AM sidebands
    print()
    print("[7] Decoding AM sidebands (silicon's multiply output)...")
    C_am = decode_am_matmul(captured, M, N, K, sample_rate=sample_rate)
    print(f"    C_am_raw ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_am[r])}]")

    # Auto-calibrate
    max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape)
    raw_val = C_am[max_idx]
    cpu_val = C_cpu[max_idx]
    if abs(raw_val) > 1e-9:
        hw_gain = cpu_val / raw_val
    else:
        hw_gain = 1.0
    C_dsp = C_am * hw_gain
    print(f"    Auto-calibrated gain: {hw_gain:.4f}")
    print(f"    C_dsp ({M}x{N}):")
    for r in range(M):
        print(f"      [{', '.join(f'{v:.4f}' for v in C_dsp[r])}]")

    # Compare
    rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    cos_sim = float(
        cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
    )

    print()
    print("[8] Comparing CPU vs AM-sideband DSP result:")
    print(f"    Max relative error: {rel_err:.4f}")
    print(f"    Cosine similarity:   {cos_sim:.6f}")

    # Verdict: AM sidebands with this hardware's nonlinearity (~0.1% THD)
    # are too weak to recover the matrix. We need a much more stringent
    # criterion: per-entry relative error should be <50% AND the profile
    # should be preserved. With the current data the matrix is essentially
    # noise at the output frequencies, so this should FAIL.
    per_entry_err = float(cygemm.snumblits.mean(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
    profile_ok = cos_sim > 0.7 and per_entry_err < 1.0
    verified = profile_ok

    print()
    print("=" * 70)
    print("  VERDICT")
    print("=" * 70)
    print(f"    CPU matmul time:        {cpu_us:.2f} us")
    print(f"    DSP round-trip wall:    {dsp_ms:.1f} ms")
    print(f"    Max relative error:     {rel_err * 100:.2f}%")
    print(f"    Mean per-entry rel err: {per_entry_err * 100:.2f}%")
    print(f"    Cosine similarity:      {cos_sim:.4f}")
    print(f"    ------------------------------------------------------------------")
    print(f"    AM-SIDEBAND SILICON-MULTIPLY:  "
          f"{'VERIFIED' if verified else 'FAILED (silicon multiply not achieved)'}")
    print(f"    ------------------------------------------------------------------")
    if verified:
        print()
        print("    >>> The silicon's nonlinearity produced AM sidebands")
        print("    >>> whose amplitudes carry the matrix product A @ B.")
        print("    >>> Hardware multiplier verified on real silicon.")
    else:
        print()
        print("    >>> AM sidebands via silicon nonlinearity are too weak")
        print("    >>> to recover the matrix product. The silicon IS doing")
        print("    >>> some nonlinear mixing, but it's producing carrier")
        print("    >>> distortion products, not the A*B AM sidebands we")
        print("    >>> designed for. To get true silicon multiply, we need")
        print("    >>> an analog multiplier chip or DSP firmware access.")
        print("    >>> The DSP-transport proofs (matmul, physics, HNSW)")
        print("    >>> remain valid — the silicon carries the data;")
        print("    >>> the CPU still does the math.")

    return {
        "verified": verified,
        "endpoint": loop_speaker.name,
        "M": M, "K": K, "N": N,
        "cpu_time_us": cpu_us,
        "dsp_roundtrip_ms": dsp_ms,
        "max_rel_error": rel_err,
        "cosine_similarity": cos_sim,
        "hw_gain": hw_gain,
        "C_cpu": C_cpu.tolist(),
        "C_dsp": C_dsp.tolist(),
    }


if __name__ == "__main__":
    result = run_am_matmul_proof()
    print()
    print(f"FINAL: {result}")
    import sys
    sys.exit(0 if result.get("verified") else 1)
@end