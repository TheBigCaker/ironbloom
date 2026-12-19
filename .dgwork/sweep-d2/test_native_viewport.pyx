# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

import os
import sys
import time

# Add temp_run to path so Python finds the transpiled native_viewport
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "temp_run"))

from src.assets.monolith import create_resonant_monolith
from src.physics.resonance_field import ResonanceField
from src.compiler.acoustic_compiler import AcousticCompiler
from src.rendering.holographic_renderer import HolographicRenderer

try:
    from src.rendering.native_viewport import NativeViewport
except ImportError as e:
    print(f"Failed to import NativeViewport: {e}")
    print("Make sure you transpiled native_viewport.ccp to temp_run/src/rendering/native_viewport.py")
    sys.exit(1)

def main():
    print("=== HNSW-GE NATIVE GPU VIEWPORT TEST ===")
    
    # 1. Setup physics and materials
    compiler = AcousticCompiler()
    # Brittle crystal peaks extremely high at 150.0
    compiler.generate_material_matrix("brittle_crystal", {"tension": 2.0, "gauge": 0.5}, peak_res=[150.0]*12)
    compiler.generate_material_matrix("steel", {"tension": 1.0, "gauge": 1.0}, peak_res=[10.0]*12)
    
    # 2. Forge Monolith
    monolith = create_resonant_monolith()
    
    # 3. Boot Resonance Field
    resonance_field = ResonanceField("test_shard")
    resonance_field.sync_nodes(list(monolith.nodes.values()))
    
    # 4. Initialize Renderer and Viewport
    renderer = HolographicRenderer()
    viewport = NativeViewport(1280, 720, "HNSW-GE Autonomous GPU Viewport")
    
    try:
        viewport.init_engine()
        print("[GPU] GLFW Window initialized and Shader Pipeline bound.")
    except Exception as e:
        print(f"[ERROR] {e}")
        return

    # 5. Inject shockwave
    base_node = monolith.nodes.get("obsidian_spire_base")
    if base_node:
        print("\nInjecting 250dB Acoustic Shockwave into the base node...")
        base_node.resonance_vector[7] = 250.5
        resonance_field.sync_nodes([base_node])

    # 6. Render Loop
    print("\n[RENDER] Entering interactive physics loop. Close window to exit.")
    tick = 0
    while not viewport.should_close():
        # Step Physics
        if tick % 60 == 0:  # Apply physical superposition wave once per 60 frames
            resonance_field.apply_superposition(compiler, list(monolith.nodes.values()))
            
            # Fracture threshold check
            for n_id, node in monolith.nodes.items():
                if node.resonance_vector[7] > 150.0:
                    node.trigger_fracture(threshold=150.0, graph=monolith)

        # Sync visual VRAM buffer
        num_points = viewport.update_vram_buffer(renderer, resonance_field, monolith)
        
        # Dispatch 3D draw call
        viewport.draw_frame(num_points)
        
        # Dispatch 2D DSP-Driven Text
        # The text visually jitters and turns red as the base_node acoustic tension increases
        tension = monolith.nodes.get("obsidian_spire_base").resonance_vector[7] if "obsidian_spire_base" in monolith.nodes else 0.0
        gauge = 1.0 # default simulation gauge
        viewport.draw_dsp_text("DSP TENSION", -0.9, 0.8, tension, gauge)
        viewport.draw_dsp_text(f"{tension:.1f} DB", -0.9, 0.7, tension, gauge)
        if tension > 150.0:
            viewport.draw_dsp_text("FRACTURED", -0.9, 0.6, tension, gauge)
        
        # Present frame
        viewport.present()
        
        tick += 1
        time.sleep(0.016) # ~60fps target

    viewport.close()
    print("[GPU] Viewport closed cleanly.")

if __name__ == "__main__":
    main()
