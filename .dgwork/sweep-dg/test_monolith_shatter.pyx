# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

import time
import sys
import os

# Add the project root to sys.path to allow temp_run imports
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "temp_run"))

from src.assets.monolith import create_resonant_monolith
from src.physics.resonance_field import ResonanceField
from src.compiler.acoustic_compiler import AcousticCompiler

def main():
    print("=== FRACTAL RESONANT MONOLITH SHATTER TEST ===")
    
    print("1. Booting Resonance Field (Hardware DSP / CythOS enabled)...")
    field = ResonanceField(shard_id="local_test", use_hardware_dsp=True)
    
    print("2. Compiling material matrices (AcousticCompiler)...")
    compiler = AcousticCompiler()
    # Generate Brittle Crystal matrix with a massive tension multiplier
    compiler.generate_material_matrix(
        material_id="brittle_crystal", 
        props={"tension": 2.5, "gauge": 1.1},
        peak_res=[0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0]  # Peak purely on String 7 (Acoustic)
    )
    
    print("3. Forging the Monolith in the Graph...")
    monolith = create_resonant_monolith("obsidian_spire", height=5)
    nodes_list = list(monolith.nodes.values())
    field.sync_nodes(nodes_list)
    print(f"   -> Forged with {len(nodes_list)} fractal nodes.")
    print(f"   -> Monolith local_edges on base: {len(monolith.nodes['obsidian_spire_base'].local_edges)}")
    
    print("\n4. Injecting 250dB Acoustic Shockwave into the base node...")
    base_node = monolith.nodes["obsidian_spire_base"]
    # String 7 is acoustic tension.
    base_node.resonance_vector[7] = 250.0 
    
    field.sync_nodes(nodes_list)
    
    print("\n5. Running Wave Superposition Ticks...")
    for tick in range(1, 4):
        print(f"--- Tick {tick} ---")
        
        # Compute wave propagation (CythOS Tri-Core / Realtek DSP)
        field.apply_superposition(compiler, nodes_list)
        
        shattered_count = 0
        for node in nodes_list:
            # Sync the computed resonance field back to the node's vector for the fracture check
            current_res = field.get_node_resonance(node.node_id)
            for i in range(12):
                node.resonance_vector[i] += current_res[i] * 0.5 # accumulate wave energy
                
            # Fracture threshold set to 150.0
            pre_edges = len(node.local_edges)
            node.trigger_fracture(threshold=150.0, graph=monolith)
            post_edges = len(node.local_edges)
            
            if post_edges < pre_edges:
                print(f"   [SHATTER] {node.node_id} acoustic tension ({node.resonance_vector[7]:.1f}) exceeded limits! Local edges severed.")
                shattered_count += 1
                
        if shattered_count == 0:
            print("   -> Structure holding...")
            
        time.sleep(0.5)

    print("\nSimulation complete. Base node edges post-impact:")
    print(f"   -> Monolith local_edges on base: {len(monolith.nodes['obsidian_spire_base'].local_edges)}")
    field.close()

if __name__ == "__main__":
    main()
