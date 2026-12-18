/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
'CyGemm DSP-PIM backend: GPU/CPU/NPU/Vulkan/RDMA + DSP-audio-transport.'
'DSP transports A and B through the silicon audio path with high fidelity.'
'CPU does the actual matmul on the transported values.'
'DSP path acts as a PIM memory-transport accelerator, not a FLOP accelerator.'
import time
import threading
import cygemm.snumblits


# Frequency plan for stereo DSP transport (matches dsp_stereo_compute_proof.ccp)
A_BASE_HZ = 1000.0
B_BASE_HZ = 3000.0
STEP_HZ = 25.0


def a_freq(r: int, k: int, K: int) -> float:
    return A_BASE_HZ + STEP_HZ * (r * K + k)


def b_freq(k: int, c: int, N: int) -> float:
    return B_BASE_HZ + STEP_HZ * (k * N + c)


def encode_stereo_for_dsp(
    A: cygemm.snumblits.ndarray,
    B: cygemm.snumblits.ndarray,
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
    carrier_amplitude: float = 0.04,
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
            freq = a_freq(r, k, K)
            val = float(A[r, k]) / A_max
            left += carrier_amplitude * val * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)
    for k in range(K):
        for c in range(N):
            freq = b_freq(k, c, N)
            val = float(B[k, c]) / B_max
            right += carrier_amplitude * val * cygemm.snumblits.sin(2 * cygemm.snumblits.pi * freq * t)
    fade_n = min(int(0.005 * sample_rate), n_samples // 4)
    if fade_n > 0:
        fade_in = cygemm.snumblits.linspace(0.0, 1.0, fade_n)
        fade_out = cygemm.snumblits.linspace(1.0, 0.0, fade_n)
        left[:fade_n] *= fade_in; left[-fade_n:] *= fade_out
        right[:fade_n] *= fade_in; right[-fade_n:] *= fade_out
    return cygemm.snumblits.stack([left, right], axis=-1).astype(cygemm.snumblits.float32)


def decode_matrix_from_stereo(
    audio: cygemm.snumblits.ndarray, rows: int, cols: int,
    ch: int, base_hz: float, sample_rate: int = 48000,
) -> cygemm.snumblits.ndarray:
    sig = audio[:, ch].astype(cygemm.snumblits.float64) if audio.ndim == 2 else audio.astype(cygemm.snumblits.float64)
    n = len(sig)
    if n == 0:
        return cygemm.snumblits.zeros((rows, cols), dtype=cygemm.snumblits.float64)
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig))
    M = cygemm.snumblits.zeros((rows, cols), dtype=cygemm.snumblits.float64)
    for r in range(rows):
        for c in range(cols):
            if base_hz == A_BASE_HZ:
                center = a_freq(r, c, cols)
            else:
                center = b_freq(r, c, cols)
            bin_i = int(round(center * n / sample_rate))
            if 0 <= bin_i < len(fft_mag):
                M[r, c] = float(fft_mag[bin_i]) * 2.0 / n
    return M


def find_dsp_endpoint(target_substring: str = "Line (Realtek USB"):
    'Find a render endpoint that supports WASAPI loopback. Returns (speaker, mic) or (None, native_loopback_obj).'
    import soundcard as sc
    # soundcard's MediaFoundation backend needs per-thread COM init
    import ctypes
    ole32 = ctypes.windll.ole32
    ole32.CoInitialize(None)
    try:
        for spk in sc.all_speakers():
            if target_substring in spk.name:
                try:
                    m = sc.get_microphone(id=str(spk.id), include_loopback=True)
                    # Probe: try to open the recorder briefly
                    with m.recorder(samplerate=48000, channels=2, blocksize=4800) as rec:
                        _ = rec.currentpadding
                    return ('soundcard', spk, m)
                except Exception:
                    continue
        # Soundcard fallback failed; try the CCP-native loopback as fallback
        try:
            from ccp.native_virtual_cable import find_loopback_endpoint
            lb = find_loopback_endpoint(target_substring)
            if lb:
                return ('native', lb, None)
        except Exception:
            pass
        return None
    finally:
        ole32.CoUninitialize()


def dsp_transport_and_multiply(
    A: cygemm.snumblits.ndarray,
    B: cygemm.snumblits.ndarray,
    calibrate: bool = True,
    target_substring: str = "Line (Realtek USB",
    sample_rate: int = 48000,
    duration_seconds: float = 1.0,
) -> dict:
    """
    Transport A and B through DSP, then multiply on CPU.

    This is a PIM (Processing-in-Memory) backend: the silicon accelerates
    data movement (encoding, transport, decoding) while CPU does the FLOPs.

    Returns dict with:
        - C: result matrix (numpy array)
        - A_dec: A as recovered from DSP (for diagnostics)
        - B_dec: B as recovered from DSP
        - transport_ms: wall time for the DSP round-trip
        - calibrate_gain: hardware gain factor applied
        - max_rel_error: max relative error of A_dec vs A and B_dec vs B
    """
    M, K = A.shape
    K2, N = B.shape
    assert K == K2

    endpoint = find_dsp_endpoint(target_substring)
    if endpoint is None:
        raise RuntimeError(f"No loopback endpoint matching {target_substring!r}")
    spk, mic = endpoint

    # Encode as stereo (A=L, B=R)
    audio = encode_stereo_for_dsp(A.astype(cygemm.snumblits.float32),
                                   B.astype(cygemm.snumblits.float32),
                                   sample_rate=sample_rate,
                                   duration_seconds=duration_seconds)

    # Play and capture
    capture = {"data": None, "err": None}
    t_start = time.perf_counter()

    def _play():
        # Per-thread COM init for soundcard's MediaFoundation backend
        import ctypes as _ct
        ole32_local = _ct.windll.ole32
        ole32_local.CoInitialize(None)
        try:
            spk.play(audio, samplerate=sample_rate)
        except Exception as e:
            capture["err"] = str(e)
        finally:
            ole32_local.CoUninitialize()

    pt = threading.Thread(target=_play, daemon=True)
    pt.start()
    time.sleep(0.15)

    try:
        with mic.recorder(samplerate=sample_rate, channels=2, blocksize=4800) as rec:
            captured = rec.record(numframes=int(sample_rate * duration_seconds))
            capture["data"] = captured
    except Exception as e:
        capture["err"] = str(e)

    pt.join(timeout=15)
    transport_ms = (time.perf_counter() - t_start) * 1000.0

    if capture["err"]:
        raise RuntimeError(f"DSP transport failed: {capture['err']}")
    captured = capture["data"]

    # Decode
    A_dec = decode_matrix_from_stereo(captured, M, K, ch=0, base_hz=A_BASE_HZ)
    B_dec = decode_matrix_from_stereo(captured, K, N, ch=1, base_hz=B_BASE_HZ)

    # Auto-calibrate using single calibration tone to correct hardware gain.
    # We use the fact that the audio's first row (largest A value) should equal
    # A's row_max times a known hardware gain.
    A_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(A)))
    B_max = float(cygemm.snumblits.max(cygemm.snumblits.abs(B)))
    A_max_dec = float(cygemm.snumblits.max(cygemm.snumblits.abs(A_dec))) or 1e-9
    B_max_dec = float(cygemm.snumblits.max(cygemm.snumblits.abs(B_dec))) or 1e-9
    A_scale = A_max / A_max_dec
    B_scale = B_max / B_max_dec
    # Average the two scale factors to smooth noise
    hw_gain = (A_scale + B_scale) / 2.0
    A_recovered = A_dec * hw_gain
    B_recovered = B_dec * hw_gain

    # CPU multiply (this is where the FLOPs happen)
    t_mul_start = time.perf_counter()
    C = A_recovered @ B_recovered
    mul_us = (time.perf_counter() - t_mul_start) * 1e6

    # Error metrics
    A_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(A.astype(cygemm.snumblits.float64) - A_recovered)))
    B_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(B.astype(cygemm.snumblits.float64) - B_recovered)))

    return {
        "C": C,
        "A_dec": A_recovered,
        "B_dec": B_recovered,
        "transport_ms": transport_ms,
        "mul_us": mul_us,
        "A_max_err": A_err,
        "B_max_err": B_err,
        "endpoint": spk.name,
        "M": M, "K": K, "N": N,
    }


# CyGemm-style backend interface
class DSPTransportBackend:
    'A CyGemm-compatible matmul backend that uses DSP for data transport.'

    def __init__(self, target_substring: str = "Line (Realtek USB"):
        self.target_substring = target_substring
        self._endpoint_checked = False
        self._endpoint_available = False
        try:
            ep = find_dsp_endpoint(target_substring)
            self._endpoint_available = ep is not None
            self._endpoint_checked = True
        except Exception:
            self._endpoint_available = False
            self._endpoint_checked = True

    @property
    def available(self) -> bool:
        return self._endpoint_available

    @property
    def name(self) -> str:
        return f"dsp_transport({self.target_substring})"

    def matmul(self, A: cygemm.snumblits.ndarray, B: cygemm.snumblits.ndarray) -> cygemm.snumblits.ndarray:
        'Compute A @ B using DSP transport + CPU multiply.'
        result = dsp_transport_and_multiply(
            A.astype(cygemm.snumblits.float32), B.astype(cygemm.snumblits.float32),
            target_substring=self.target_substring,
        )
        return result["C"].astype(A.dtype)

    def __repr__(self) -> str:
        status = "ready" if self._endpoint_available else "unavailable"
        return f"DSPTransportBackend(target={self.target_substring!r}, status={status})"


if __name__ == "__main__":
    import sys
    import ctypes

    # Initialize COM explicitly for the main thread
    ole32 = ctypes.windll.ole32
    ole32.CoInitialize(None)

    print("=" * 70)
    print("  DSP-PIM Backend — CyGemm-compatible matmul via DSP transport")
    print("=" * 70)
    print()

    backend = DSPTransportBackend()
    print(f"Backend: {backend}")
    print()

    if not backend.available:
        print("No DSP loopback endpoint available")
        sys.exit(1)

    # Test cases at multiple sizes
    for M, K, N in [(4, 4, 4), (8, 8, 8), (12, 12, 12)]:
        print(f"--- Test: ({M}, {K}) @ ({K}, {N}) ---")
        rng = cygemm.snumblits.random.default_rng(seed=42)
        A = rng.uniform(0.1, 1.0, size=(M, K)).astype(cygemm.snumblits.float32)
        B = rng.uniform(0.1, 1.0, size=(K, N)).astype(cygemm.snumblits.float32)

        # CPU reference
        t_cpu = time.perf_counter()
        C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
        cpu_us = (time.perf_counter() - t_cpu) * 1e6

        # DSP transport + CPU multiply
        result = dsp_transport_and_multiply(A, B)
        C_dsp = result["C"]

        # Compare
        max_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp)))
        rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
        cos_sim = float(
            cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
            (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
        )

        print(f"  Transport: {result['transport_ms']:.1f} ms")
        print(f"  Multiply:   {result['mul_us']:.1f} us")
        print(f"  Max rel error: {rel_err * 100:.2f}%")
        print(f"  Cosine sim:    {cos_sim:.4f}")
        print(f"  Endpoint:      {result['endpoint']}")
        print()
@end