/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Scaling test: how big a matrix can the DSP stereo transport carry?'
import time
import threading
import cygemm.snumblits


def encode_ab_as_stereo_am(
    A: cygemm.snumblits.ndarray,
    B: cygemm.snumblits.ndarray,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    carrier_amplitude: float = 0.04,
    step_hz: float = 25.0,
    a_base: float = 1000.0,
    b_base: float = 3000.0,
) -> cygemm.snumblits.ndarray:
    M, K = A.shape
    K2, N = B.shape
    assert K == K2
    n_samples = int(sample_rate * duration_seconds)
    t = cygemm.snumblits.arange(n_samples) / sample_rate
    left = cygemm.snumblits.zeros(n_samples, dtype=cygemm.snumblits.float64)
    right = cygemm.snumblits.zeros(n_samples, dtype=cygemm.snumblits.float64)
    A_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(A))) or 1.0
    B_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(B))) or 1.0
    for r in range(M):
        for k in range(K):
            freq = a_base + step_hz * (r * K + k)
            val = float(A[r, k]) / A_max
            left += carrier_amplitude * val * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)
    for k in range(K):
        for c in range(N):
            freq = b_base + step_hz * (k * N + c)
            val = float(B[k, c]) / B_max
            right += carrier_amplitude * val * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)
    fade_n = min(int(0.005 * sample_rate), n_samples // 4)
    if fade_n > 0:
        fade_in = cygemm.snumblits.linspace(0.0, 1.0, fade_n)
        fade_out = cygemm.snumblits.linspace(1.0, 0.0, fade_n)
        left[:fade_n] *= fade_in; left[-fade_n:] *= fade_out
        right[:fade_n] *= fade_in; right[-fade_n:] *= fade_out
    return cygemm.snumblits.stack([left, right], axis=-1).astype(cygemm.snumblits.float32)


def decode_matrix(audio: cygemm.snumblits.ndarray, rows: int, cols: int,
                  ch: int, base_hz: float, step_hz: float,
                  sample_rate: int = 48000) -> cygemm.snumblits.ndarray:
    sig = audio[:, ch].astype(cygemm.snumblits.float64) if audio.ndim == 2 else audio.astype(cygemm.snumblits.float64)
    n = len(sig)
    if n == 0:
        return cygemm.snumblits.zeros((rows, cols), dtype=cygemm.snumblits.float64)
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    M = cygemm.snumblits.zeros((rows, cols), dtype=cygemm.snumblits.float64)
    for r in range(rows):
        for c in range(cols):
            center = base_hz + step_hz * (r * cols + c)
            bin_i = int(round(center * n / sample_rate))
            if 0 <= bin_i < len(fft_mag):
                M[r, c] = float(fft_mag[bin_i]) * 2.0 / n
    return M


def test_size(M: int, K: int, N: int, step_hz: float = 25.0):
    import soundcard as sc
    rng = cygemm.snumblits.random.default_rng(seed=42)
    A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)
    sr = 48000
    dur = 1.0

    # Check frequency plan fits in 0..24000 Hz (Nyquist)
    a_top = 1000.0 + step_hz * (M * K - 1)
    b_top = 3000.0 + step_hz * (K * N - 1)
    if a_top > 20000 or b_top > 20000:
        return None, f"freq out of range: A_top={a_top}, B_top={b_top}"

    spk = None
    for s in sc.all_speakers():
        if 'Line (Realtek USB' in s.name:
            spk = s; break
    if not spk:
        return None, "no loopback endpoint"
    mic = sc.get_microphone(id=str(spk.id), include_loopback=True)

    audio = encode_ab_as_stereo_am(A, B, sample_rate=sr,
                                    duration_seconds=dur,
                                    step_hz=step_hz)
    capture = {"data": None, "err": None}
    def play():
        try: spk.play(audio, samplerate=sr)
        except Exception as e: capture["err"] = str(e)
    pt = threading.Thread(target=play, daemon=True); pt.start()
    time.sleep(0.15)
    try:
        with mic.recorder(samplerate=sr, channels=2, blocksize=4800) as rec:
            cap = rec.record(numframes=int(sr * dur))
            capture["data"] = cap
    except Exception as e:
        capture["err"] = str(e)
    pt.join(timeout=15)
    if capture["err"]:
        return None, capture["err"]
    cap = capture["data"]

    A_dec = decode_matrix(cap, M, K, ch=0, base_hz=1000.0,
                          step_hz=step_hz, sample_rate=sr)
    B_dec = decode_matrix(cap, K, N, ch=1, base_hz=3000.0,
                          step_hz=step_hz, sample_rate=sr)

    A_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(A)))
    B_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(B)))
    A_dec_scaled = A_dec * A_max
    B_dec_scaled = B_dec * B_max
    A_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(A.astype(cygemm.snumblits.float64) - A_dec_scaled)))
    B_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(B.astype(cygemm.snumblits.float64) - B_dec_scaled)))

    return {
        "shape": (M, K, N),
        "A_max_err": A_err,
        "B_max_err": B_err,
        "a_top_hz": a_top,
        "b_top_hz": b_top,
    }, None


def main():
    print("=" * 70)
    print("  DSP MATMUL SCALING TEST")
    print("  How big a matrix can stereo DSP transport carry?")
    print("=" * 70)
    print()

    # For step_hz=25, A tones occupy (M*K)*25 Hz starting at 1000.
    # For 12x12: 144 tones * 25 = 3600 Hz, top = 4600 Hz — fits
    # For 16x16: 256 tones * 25 = 6400 Hz, top = 7400 Hz — fits

    sizes = [
        (3, 3, 3, 25.0),
        (4, 4, 4, 25.0),
        (6, 6, 6, 25.0),
        (8, 8, 8, 25.0),
        (10, 10, 10, 25.0),
        (12, 12, 12, 25.0),
        (16, 16, 16, 25.0),
    ]

    print(f"{'Shape':<12} {'A_top':<10} {'B_top':<10} {'A_err':<12} {'B_err':<12}")
    print("-" * 60)
    for M, K, N, step in sizes:
        result, err = test_size(M, K, N, step)
        if err:
            print(f"{f'{M}x{K}x{N}':<12} SKIP: {err}")
            continue
        print(f"{f'{M}x{K}x{N}':<12} "
              f"{result['a_top_hz']:<10.0f} "
              f"{result['b_top_hz']:<10.0f} "
              f"{result['A_max_err']:<12.4f} "
              f"{result['B_max_err']:<12.4f}")


if __name__ == "__main__":
    main()
@end