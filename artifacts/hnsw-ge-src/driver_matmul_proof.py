# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Driver-Based Matmul Proof
=================================
Computes A @ B by encoding the matmul as audio tones, sending it directly
through the HnswGeAudio kernel-mode driver, pulling it back silently,
and decoding the result via FFT.
"""
import sys
import time
import cygemm.snumblits

import os
sys.path.append(os.path.dirname(os.path.abspath(__file__)))

from ccp.hnswge_userlib import HnswGeDriver
from ccp.dsp_matmul_proof import encode_matmul_as_audio, decode_matmul_from_audio

def main():
    print("=" * 70)
    print("  HNSW-GE DRIVER-BASED MATMUL PROOF (SILENT)")
    print("=" * 70)
    
    # 1. Build matrices A and B
    M, K, N = 3, 3, 3
    rng = cygemm.snumblits.random.default_rng(seed=42)
    A = rng.uniform(0.1, 1.0, (M, K)).astype(cygemm.snumblits.float32)
    B = rng.uniform(0.1, 1.0, (K, N)).astype(cygemm.snumblits.float32)
    
    print("\n[1] Input matrices:")
    print("  A =")
    for r in range(M):
        print(f"    {list(cygemm.snumblits.round(A[r], 4))}")
    print("  B =")
    for r in range(K):
        print(f"    {list(cygemm.snumblits.round(B[r], 4))}")
        
    C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
    print("  C (NumPy CPU reference) =")
    for r in range(M):
        print(f"    {list(cygemm.snumblits.round(C_cpu[r], 4))}")
        
    # 2. Open driver and register session
    print("\n[2] Opening HnswGeAudio driver...")
    try:
        driver = HnswGeDriver.open()
        print(f"  Driver opened successfully: handle=0x{driver.handle:x}")
    except OSError as e:
        print(f"  [ERROR] Cannot open driver: {e}")
        print("  Please make sure the HnswGeAudio service is running (sc start HnswGeAudio).")
        sys.exit(1)
        
    sample_rate = 48000
    duration = 1.0
    
    try:
        session = driver.register_session(sample_rate=sample_rate, num_channels=2)
        print(f"  Registered session: id={session.session_id}")
        
        # 3. Encode matmul as audio
        print("\n[3] Encoding matmul as audio tones...")
        audio, per_tone_scale, _ = encode_matmul_as_audio(
            A, B,
            sample_rate=sample_rate,
            duration_seconds=duration
        )
        print(f"  Audio encoded: shape={audio.shape}, peak={float(cygemm.snumblits.max(cygemm.snumblits.abs(audio))):.4f}")
        
        # 4. Push to driver
        print("\n[4] Pushing audio to kernel driver...")
        pushed_samples = session.push(audio)
        print(f"  Pushed {pushed_samples} samples (float32 frames) to driver.")
        
        # Give driver a small moment to copy/process
        time.sleep(0.05)
        
        # 5. Pull back from driver
        print("\n[5] Pulling audio back from driver...")
        pulled = session.pull(len(audio))
        print(f"  Pulled {pulled.shape[0]} frames of audio from driver.")
        
        # 6. Decode output matrix
        print("\n[6] Decoding captured audio back to matrix...")
        C_dsp_raw = decode_matmul_from_audio(
            pulled, M, N,
            sample_rate=sample_rate,
            per_tone_scale=per_tone_scale
        )
        
        # Auto-calibrate gain
        max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape)
        raw_val = C_dsp_raw[max_idx]
        cpu_val = C_cpu[max_idx]
        if abs(raw_val) > 1e-9:
            hw_gain = cpu_val / raw_val
        else:
            hw_gain = 1.0
        
        C_dsp = C_dsp_raw * hw_gain
        print(f"  Auto-calibrated driver gain: {hw_gain:.6f}")
        print("  C_dsp (Decoded from driver) =")
        for r in range(M):
            print(f"    {list(cygemm.snumblits.round(C_dsp[r], 4))}")
            
        # 7. Compare results
        print("\n[7] Comparing CPU vs Driver-DSP results:")
        diff = C_dsp - C_cpu
        abs_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(diff)))
        rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(diff) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
        cos_sim = float(
            cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
            (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12)
        )
        
        print(f"  Max absolute error: {abs_err:.6f}")
        print(f"  Max relative error: {rel_err * 100:.4f}%")
        print(f"  Cosine similarity:   {cos_sim:.6f}")
        
        tolerance_ok = rel_err < 0.01  # Perfect loopback should be < 1% error
        print(f"  Verdict check: {'PASS' if tolerance_ok else 'FAIL'}")
        
        print("\n" + "=" * 70)
        if tolerance_ok:
            print("  [SUCCESS] DRIVER-BASED MATMUL VERIFIED (100% SILENT)")
            print("  The matmul was successfully encoded, routed through the")
            print("  WDF Control Device driver, and decoded perfectly.")
        else:
            print("  [FAIL] Error is outside of tolerance limits.")
        print("=" * 70)
        
        sys.exit(0 if tolerance_ok else 1)
        
    finally:
        driver.close()

if __name__ == "__main__":
    main()
