# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Silicon DSP 32x32 Matmul Test
=====================================
Computes a 32x32 matrix multiplication (1024 cells) using a 200ms FFT window
through the on-chip Realtek DSP loopback at 48kHz.
"""
import sys
import cygemm.snumblits
from silicon_dsp_session import SiliconDSPSession

def main():
    print("=" * 64)
    print("  HNSW-GE SILICON 32x32 MATMUL PROOF (200ms FFT window)")
    print("=" * 64)

    # Note: 96kHz is not natively supported by the Windows Audio Mixer in shared mode
    # on this device (it downsamples to 48kHz). So we run at the native 48kHz mix rate.
    
    session = SiliconDSPSession()
    
    # Configure session parameters for ultra-high-density 32x32 (1024 cells) at 200ms
    session.BASE_HZ = 1000.0
    session.STEP_HZ = 18.57         # 1000Hz to 1000 + 1023*18.57 = 19997Hz
    session.CALIB_AMP = 0.00025     # Scale down tone amplitude to avoid clipping with 1024 tones
    session.DATA_PEAK = 0.25
    session.CALIB_DUR = 0.20        # 200ms
    session.DATA_DUR = 0.20         # 200ms

    try:
        session.open()

        # Generate the list of 1024 frequencies for the 32x32 matrix
        freqs = [session.BASE_HZ + session.STEP_HZ * i for i in range(1024)]
        
        # 1. Autotune: calibrate the DSP gain curve for all 1024 tones (n_repeats=2)
        session.autotune(freqs=freqs, n_repeats=2)

        # 2. Build 32x32 random matrices
        rng = cygemm.snumblits.random.default_rng(seed=42)
        A = rng.uniform(0.1, 1.0, (32, 32)).astype(cygemm.snumblits.float32)
        B = rng.uniform(0.1, 1.0, (32, 32)).astype(cygemm.snumblits.float32)

        # 3. Compute A @ B on silicon
        C_dsp = session.matmul(A, B, n_repeats=2)

        C_cpu = A.astype(cygemm.snumblits.float64) @ B.astype(cygemm.snumblits.float64)
        rel_err = float(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu - C_dsp) / (cygemm.snumblits.abs(C_cpu) + 1e-9)))
        cos_sim = float(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten()) /
                        (cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp) + 1e-12))
        
        print("\n" + "=" * 64)
        print("  32x32 SILICON RESULTS:")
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
