# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

import sys
import os
import time
import cygemm.snumblits

HNSW_GE_ROOT = os.path.dirname(os.path.abspath(__file__))
sys.path.append(HNSW_GE_ROOT)
sys.path.append(os.path.join(HNSW_GE_ROOT, "temp_run"))

from temp_run.src.core.tri_hnsw import TriHNSWGraph
from temp_run.src.physics.resonance_field import ResonanceField
from temp_run.src.compiler.acoustic_compiler import AcousticCompiler
from ccp.hnswge_userlib import HnswGeDriver
import ccp.native_asio

def main():
    print("=== STARTING DSP PHYSICS MATH LOOP IN KERNEL ===")
    
    # 1. Open the driver and register a session
    driver = HnswGeDriver.open()
    print(f"Driver opened: handle=0x{driver.handle:x}")
    
    # Register session for 48kHz stereo
    session = driver.register_session(sample_rate=48000, num_channels=2)
    print(f"Registered session: id={session.session_id}")
    
    try:
        # 2. Build physics scene (chrome & obsidian nodes)
        compiler = AcousticCompiler()
        world = TriHNSWGraph("ping_test_world")
        
        materials = {
            "chrome": {"tension": 1.2, "gauge": 0.8, "string_0_modifier": 0.5},
            "obsidian": {"tension": 0.7, "gauge": 1.5, "string_6_modifier": -0.2}
        }
        
        for m_id, props in materials.items():
            peak = [0.1] * 12 if m_id == "chrome" else None
            compiler.generate_material_matrix(m_id, props, peak_res=peak)

        for i in range(8):
            m_id = "chrome" if i % 2 == 0 else "obsidian"
            node = world.add_node(f"node_{i}")
            node.material_id = m_id
            vec = compiler.compile_asset(None, materials[m_id])
            node.update_resonance(vec[0])

        root = world.add_node("fractal_root")
        root.material_id = "chrome"
        root.sub_graph = TriHNSWGraph("sub_cluster")
        for j in range(3):
            child = root.sub_graph.add_node(f"child_{j}")
            child.material_id = "obsidian"
            child.update_resonance(compiler.compile_asset(None, materials["obsidian"])[0])

        field = ResonanceField("physics_dsp_shard")
        field.sync_nodes(list(world.nodes.values()))
        
        # 3. Prime the driver with 1024 frames of stereo zeros
        print("Priming driver with zero buffer...")
        zeros = cygemm.snumblits.zeros((1024, 2), dtype=cygemm.snumblits.float32)
        session.push(zeros)
        
        # 4. Run loop for 100 ticks
        ticks = 100
        consecutive_non_zero_ticks = 0
        total_non_zero_pulled = 0
        peak_val = 0.0
        rms_val = 0.0
        
        print(f"Running {ticks} ticks of superposition...")
        for tick in range(ticks):
            # Compute superposition (updates field.current_field)
            field.apply_superposition(compiler, list(world.nodes.values()))
            
            # Pack current field into ASIO packet
            packer = ccp.native_asio.create_packer()
            packet_bytes = packer.pack(field.current_field)
            
            # Convert packet bytes to float32 numpy array to push to driver
            packet_floats = cygemm.snumblits.frombuffer(packet_bytes, dtype=cygemm.snumblits.float32)
            
            # Reshape into (num_frames, 2)
            if len(packet_floats) % 2 != 0:
                packet_floats = cygemm.snumblits.append(packet_floats, 0.0)
            audio_data = packet_floats.reshape(-1, 2)
            
            # Push to kernel driver
            session.push(audio_data)
            
            # Pull back from driver (completely synchronous loopback)
            pulled_audio = session.pull(audio_data.shape[0])
            
            # Verify if captured data is non-zero
            pulled_peak = float(cygemm.snumblits.max(cygemm.snumblits.abs(pulled_audio)))
            pulled_rms = float(cygemm.snumblits.sqrt(cygemm.snumblits.mean(pulled_audio ** 2)))
            
            if pulled_peak > 0:
                consecutive_non_zero_ticks += 1
                total_non_zero_pulled += 1
                if pulled_peak > peak_val:
                    peak_val = pulled_peak
                rms_val = pulled_rms
            else:
                consecutive_non_zero_ticks = 0
                
        # 5. Output the verdict
        print("--------------------------------------------------")
        if total_non_zero_pulled == ticks:
            print(f"DSP LIVE: {ticks} ticks, peak={peak_val:.6f}, capture_rms={rms_val:.6f}")
        else:
            print(f"FAILED: Only {total_non_zero_pulled}/{ticks} ticks were non-zero. Consecutive={consecutive_non_zero_ticks}")
            sys.exit(1)
            
    finally:
        driver.close()

if __name__ == "__main__":
    main()
