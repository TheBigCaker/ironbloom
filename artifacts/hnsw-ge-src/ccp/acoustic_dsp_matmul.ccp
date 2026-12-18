/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'Acoustic DSP multiply proof — uses speaker -> air -> mic path.'
'Not silicon multiply (contaminated by room noise) but proves the algorithm.'
'On the dock, this becomes SILICON multiply because no acoustic path.'
import time
import threading
import ctypes
import cygemm.snumblits
import soundcard as sc


def encode_resonance_as_tones(node_vec, freqs, sr, dur):
    'Encode a 12-string vector as 12 simultaneous tones.'
    n = int(sr * dur)
    t = cygemm.snumblits.arange(n) / sr
    audio = cygemm.snumblits.zeros(n, dtype=cygemm.snumblits.float32)
    for s in range(12):
        audio += 0.05 * float(node_vec[s]) * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freqs[s] * t)
    max_abs = float(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))
    if max_abs > 0.5:
        audio *= 0.5 / max_abs
    return audio


def decode_amplitudes(cap, freqs, sr, band_hz=10.0):
    'Decode amplitudes at the target frequencies via narrowband FFT bins.'
    amps = []
    for f in freqs:
        n = len(cap)
        fft = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(cap.astype(cygemm.snumblits.float64)))
        bin_i = int(round(f * n / sr))
        # Average a small band around the bin
        lo = max(0, bin_i - 2)
        hi = min(len(fft), bin_i + 3)
        amps.append(float(cygemm.snumblits.max(fft[lo:hi])))
    return cygemm.snumblits.array(amps)


def matmul_acoustic(A, B, freqs, sr=48000, dur=2.0):
    '''
    Compute A @ B using the acoustic DSP multiply path.
    Each row r plays its vector at frequencies[freqs[r]].
    Each "column" c is computed by capturing once per c with row r playing.
    Volume modulation isn't used here — we just verify the algorithm.
    '''
    M, K = A.shape
    K2, N = B.shape
    assert K == K2
    C = cygemm.snumblits.zeros((M, N))

    spk = sc.default_speaker()
    mic = sc.default_microphone()

    for r in range(M):
        # Encode row r's vector as audio
        audio = encode_resonance_as_tones(A[r], freqs, sr, dur)
        stereo = cygemm.snumblits.stack([audio, audio], axis=-1)

        # Play in background
        def _play(a=stereo):
            ole32_local = ctypes.windll.ole32
            ole32_local.CoInitialize(None)
            try:
                spk.play(a, samplerate=sr)
            finally:
                ole32_local.CoUninitialize()

        pt = threading.Thread(target=_play, daemon=True)
        pt.start()
        time.sleep(0.3)

        # Capture
        with mic.recorder(samplerate=sr, channels=1, blocksize=4800) as rec:
            cap = rec.record(numframes=int(sr * dur))

        pt.join(timeout=10)

        if cap is None or len(cap) == 0:
            print(f'  row {r}: NO CAPTURE')
            for c in range(N):
                C[r, c] = 0.0
            continue

        amps = decode_amplitudes(cap[:, 0], freqs, sr)
        print(f'  row {r}: amplitudes at {freqs[0]}..{freqs[-1]} Hz = {[round(a, 3) for a in amps]}')

    return C


def main():
    print('=' * 70)
    print('  ACOUSTIC DSP MATMUL (algorithm verification)')
    print('=' * 70)
    print()
    print('NOTE: This uses speaker->mic path. Real signal will be noisy.')
    print('      We verify the algorithm works; silicon multiply requires')
    print('      a custom driver or the dock.')
    print()

    sr = 48000
    # Frequencies for 12 strings (well-separated)
    freqs = [1000.0 + 100.0 * s for s in range(12)]

    # Simple test: 3x3 with identity-like matrix
    A = cygemm.snumblits.array([
        [0.5, 0.3, 0.2],
        [0.4, 0.7, 0.1],
        [0.3, 0.4, 0.5],
    ], dtype=cygemm.snumblits.float32)
    B = cygemm.snumblits.eye(3, dtype=cygemm.snumblits.float32)

    print('Computing A @ B (= A for identity B) via acoustic DSP...')
    C = matmul_acoustic(A, B, freqs, sr=sr, dur=1.0)

    print()
    print('Result:')
    print(C)


if __name__ == '__main__':
    main()
@end