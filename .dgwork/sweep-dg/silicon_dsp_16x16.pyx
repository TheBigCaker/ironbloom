# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Silicon DSP 16x16 Matmul Test
=====================================
Computes a 16x16 matrix multiplication (256 cells) using a 50ms FFT window
through the on-chip Realtek DSP loopback.
"""
import sys
import cygemm.snumblits
from silicon_dsp_session import SiliconDSPSession

def main():
    print("=" * 64)
    print("  HNSW-GE SILICON 16x16 MATMUL PROOF (50ms FFT window)")
    print("=" * 64)

    session = SiliconDSPSession()
    
    # Configure session parameters for high-density 16x16 (256 cells) at 50ms
    session.BASE_HZ = 1000.0
    session.STEP_HZ = 75.0          # 1000Hz to 1000 + 255*75 = 20125Hz
    session.CALIB_AMP = 0.0015      # Scale down per-tone amplitude to avoid clipping with 256 tones
    session.DATA_PEAK = 0.25
    session.CALIB_DUR = 0.05        # 50ms
    session.DATA_DUR = 0.05         # 50ms

    try:
        session.open()

        # Generate the list of 256 frequencies for the 16x16 matrix
        freqs = [session.BASE_HZ + session.STEP_HZ * i for i in range(256)]
        
        # 1. Autotune: calibrate the DSP gain curve for all 256 tones (n_repeats=2 to save time)
        session.autotune(freqs=freqs, n_repeats=2)

        # 2. Build 16x16 random matrices
        rng = cygemm.snumblits.random.default_rng(seed=42)
        A = rng.uniform(0.1, 1.0, (16, 16)).astype(cygemm.snumblits.float32)
        B = rng.uniform(0.1, 1.0, (16, 16)).astype(cygemm.snumblits.float32)

        # 3. Compute A @ B on silicon
        C_dsp = session.matmul(A, B, n_repeats=2)

        C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
        rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
        cos_sim = float(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
                        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12))
        
        print("\n" + "=" * 64)
        print("  16x16 SILICON RESULTS:")
        print("=" * 64)
        print(f"  Max relative error : {rel_err*100:.2f}%")
        print(f"  Cosine similarity  : {cos_sim:.6f}")
        print(f"  Status             : {'PASS' if cos_sim > 0.95 else 'FAIL'}")
        print("=" * 64)

    except Exception as e:
        print(f"\n[ERROR] Test failed: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)
    finally:
        session.close()

if __name__ == "__main__":
    main()
