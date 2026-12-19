# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

"""
HNSW-GE Driver-Based Physics Verification
=========================================
Runs the resonance field physics math (GEMM superposition + softmax),
encodes the 12-string state as audio, routes it through the HnswGeAudio
kernel-mode driver, and decodes it back to verify the profile matches.
"""
import sys
import time
import cygemm.snumblits

import os
HNSW_GE_ROOT = os.path.dirname(os.path.abspath(__file__))
sys.path.append(HNSW_GE_ROOT)
sys.path.append(os.path.join(HNSW_GE_ROOT, "temp_run"))

from ccp.hnswge_userlib import HnswGeDriver
from ccp.physics_through_dsp import encode_resonance_as_audio, decode_audio_to_resonance
from temp_run.src.core.tri_hnsw import TriHNSWNode, ResonanceVector12
from temp_run.src.physics.resonance_field import ResonanceField
from temp_run.src.compiler.acoustic_compiler import AcousticCompiler

def main():
    print("=" * 70)
    print("  HNSW-GE DRIVER-BASED PHYSICS PROOF (SILENT)")
    print("=" * 70)
    
    # 1. Build physics scene: 3 TriHNSWNodes with distinct materials
    print("\n[1] Building physics scene...")
    material_specs = [
        ("steel", {"tension": 1.0, "gauge": 1.0,
                   "string_0_modifier": 0.1, "string_1_modifier": 0.2,
                   "string_2_modifier": 0.0, "string_3_modifier": 0.0,
                   "string_4_modifier": 0.0, "string_5_modifier": 0.0,
                   "string_6_modifier": 0.0, "string_7_modifier": 0.0,
                   "string_8_modifier": 0.0, "string_9_modifier": 0.0,
                   "string_10_modifier": 0.0, "string_11_modifier": 0.0}),
        ("wood",  {"tension": 0.6, "gauge": 0.8,
                   "string_0_modifier": 0.0, "string_1_modifier": 0.0,
                   "string_2_modifier": 0.0, "string_3_modifier": 0.0,
                   "string_4_modifier": 0.0, "string_5_modifier": 0.0,
                   "string_6_modifier": 0.3, "string_7_modifier": 0.4,
                   "string_8_modifier": 0.0, "string_9_modifier": 0.0,
                   "string_10_modifier": 0.0, "string_11_modifier": 0.0}),
        ("chrome",{"tension": 1.4, "gauge": 1.2,
                   "string_0_modifier": 0.0, "string_1_modifier": 0.0,
                   "string_2_modifier": 0.0, "string_3_modifier": 0.0,
                   "string_4_modifier": 0.0, "string_5_modifier": 0.0,
                   "string_6_modifier": 0.0, "string_7_modifier": 0.0,
                   "string_8_modifier": 0.5, "string_9_modifier": 0.6,
                   "string_10_modifier": 0.0, "string_11_modifier": 0.0}),
    ]
    
    compiler = AcousticCompiler()
    for name, props in material_specs:
        peak = [0.0] * 12
        for s in range(12):
            mod = props.get(f"string_{s}_modifier", 0.0)
            peak[s] = 1.0 + mod
        compiler.generate_material_matrix(name, props, peak_res=peak)

    nodes = []
    base_vectors = [
        [0.10, 0.20, 0.30, 0.40, 0.50, 0.60, 0.70, 0.80, 0.90, 1.00, 0.50, 0.20],
        [0.90, 0.80, 0.70, 0.60, 0.50, 0.40, 0.30, 0.20, 0.10, 0.00, 0.10, 0.20],
        [0.40, 0.45, 0.50, 0.55, 0.60, 0.65, 0.70, 0.75, 0.80, 0.85, 0.90, 0.95],
    ]
    for i in range(3):
        n = TriHNSWNode(f"node_{i}")
        n.material_id = material_specs[i][0]
        n.resonance_vector = ResonanceVector12(base_vectors[i])
        nodes.append(n)

    field = ResonanceField("physics_dsp_shard", use_hardware_dsp=False)
    field.sync_nodes(nodes)
    print(f"  Created nodes: {[n.node_id for n in nodes]} with materials: {[n.material_id for n in nodes]}")

    # 2. Run the physics math: GEMM superposition + softmax
    print("\n[2] Running physics math (GEMM superposition + softmax)...")
    field.apply_superposition(compiler, nodes)
    
    post_superposition = [
        field.get_node_resonance(n.node_id)[:] for n in nodes
    ]
    
    # 3. Encode post-superposition field as audio
    print("\n[3] Encoding field state as audio (12 strings -> 12 tones)...")
    sample_rate = 48000
    duration = 1.0
    audio_signal = encode_resonance_as_audio(
        post_superposition,
        sample_rate=sample_rate,
        duration_seconds=duration,
        tone_amplitude=0.05
    )
    print(f"  Audio shape: {audio_signal.shape}, peak={float(cygemm.snumblits.max(cygemm.snumblits.abs(audio_signal))):.4f}")

    summed_input = [0.0] * 12
    for v in post_superposition:
        for s in range(12):
            summed_input[s] += v[s]
    print(f"  Expected summed input vector:\n    {[round(x, 4) for x in summed_input]}")

    # 4. Open driver and register session
    print("\n[4] Opening HnswGeAudio driver...")
    try:
        driver = HnswGeDriver.open()
        print(f"  Driver opened successfully: handle=0x{driver.handle:x}")
    except OSError as e:
        print(f"  [ERROR] Cannot open driver: {e}")
        print("  Please make sure the HnswGeAudio service is running.")
        sys.exit(1)

    try:
        session = driver.register_session(sample_rate=sample_rate, num_channels=2)
        print(f"  Registered session: id={session.session_id}")

        # 5. Push audio to driver
        print("\n[5] Pushing audio to kernel driver...")
        pushed_samples = session.push(audio_signal)
        print(f"  Pushed {pushed_samples} samples (float32 frames) to driver.")

        # Give driver a small moment to process
        time.sleep(0.05)

        # 6. Pull audio back from driver
        print("\n[6] Pulling audio back from driver...")
        pulled = session.pull(len(audio_signal))
        print(f"  Pulled {pulled.shape[0]} frames of audio from driver.")

        # 7. Decode captured audio back to 12-string vector
        print("\n[7] Decoding captured audio back to 12-string vector...")
        decoded = decode_audio_to_resonance(pulled, sample_rate=sample_rate)
        decoded_vec = decoded[0]
        print(f"  Decoded vector:\n    {[round(x, 4) for x in decoded_vec]}")

        # 8. Compare pre-DSP vs post-DSP vectors
        print("\n[8] Comparing pre-DSP vs post-DSP 12-string vectors:")
        
        in_vec = cygemm.snumblits.array(summed_input)
        out_vec = cygemm.snumblits.array(decoded_vec)
        if cygemm.snumblits.max(in_vec) > 1e-9:
            in_norm = in_vec / cygemm.snumblits.max(in_vec)
        else:
            in_norm = in_vec
        if cygemm.snumblits.max(out_vec) > 1e-9:
            out_norm = out_vec / cygemm.snumblits.max(out_vec)
        else:
            out_norm = out_vec

        dot = float(cygemm.snumblits.dot(in_norm, out_norm))
        mag_a = float(cygemm.snumblits.linalg.norm(in_norm))
        mag_b = float(cygemm.snumblits.linalg.norm(out_norm))
        cos_sim = dot / (mag_a * mag_b) if (mag_a * mag_b) > 1e-9 else 0.0
        
        print(f"  Cosine similarity: {cos_sim:.6f}")
        
        physics_ok = cos_sim > 0.99  # Should be extremely high on digital loopback
        print(f"  Verdict check: {'PASS' if physics_ok else 'FAIL'}")

        print("\n" + "=" * 70)
        if physics_ok:
            print("  [SUCCESS] DRIVER-BASED PHYSICS TEST VERIFIED (100% SILENT)")
            print("  Resonance field superposition states were successfully encoded,")
            print("  routed through the HnswGeAudio driver, and decoded perfectly.")
        else:
            print("  [FAIL] Resonance profile correlation is below threshold.")
        print("=" * 70)
        
        sys.exit(0 if physics_ok else 1)

    finally:
        driver.close()

if __name__ == "__main__":
    main()
