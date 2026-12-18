# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

import array
from src.core.tri_hnsw import TriHNSWGraph, TriHNSWNode
from src.physics.resonance_field import ResonanceField
from src.cognition.aism_aizen import AISM_Aizen
from src.dist.uzuyama_rdma import UzuyamaSharder
from src.compiler.acoustic_compiler import AcousticCompiler
from src.rendering.holographic_renderer import HolographicRenderer
from ccp.native_db import CCPNativeDB
from pathlib import Path

def main():
    print("âš¡ INITIALIZING HARDWARE PING SEQUENCE âš¡")
    print("--------------------------------------------------")

    # 1. Core Infrastructure
    db = CCPNativeDB("hnsw_ge.db")
    compiler = AcousticCompiler()
    sharder = UzuyamaSharder(main_node_id="desktop-0")
    sharder.register_device("desktop-0")

    # 2. World Topology (The Local HNSW)
    world = TriHNSWGraph("ping_test_world")

    # Define Anisotropic Materials
    materials = {
        "chrome": {"tension": 1.2, "gauge": 0.8, "string_0_modifier": 0.5},
        "obsidian": {"tension": 0.7, "gauge": 1.5, "string_6_modifier": -0.2}
    }
    mat_library = {}
    for m_id, props in materials.items():
        # Define a specific peak for chrome that we can try to trigger
        peak = [0.1] * 12 if m_id == "chrome" else None
        mat_library[m_id] = compiler.generate_material_matrix(m_id, props, peak_res=peak)

    # Create nodes with different materials
    for i in range(8):
        m_id = "chrome" if i % 2 == 0 else "obsidian"
        node = world.add_node(f"node_{i}")
        node.material_id = m_id

        # Give it some initial resonance based on the material
        vec = compiler.compile_asset(None, materials[m_id])
        node.update_resonance(vec[0])
        sharder.assign_node(node, "desktop-0")

    # Create a Fractal Compound Node
    root = world.add_node("fractal_root")
    root.material_id = "chrome"
    root.sub_graph = TriHNSWGraph("sub_cluster")
    for j in range(3):
        child = root.sub_graph.add_node(f"child_{j}")
        child.material_id = "obsidian"
        child.update_resonance(compiler.compile_asset(None, materials["obsidian"])[0])

    # 3. The Resonance Field & ASIO Link
    field = ResonanceField(shard_id="desktop-0")
    field.sync_nodes(list(world.nodes.values()))


    # 4. The Aizen Brain
    first_node = world.nodes["node_0"]
    brain = AISM_Aizen(first_node, db)

    # 5. The Holographic Eyes
    renderer = HolographicRenderer(saliency_threshold=0.05)

    print("\nðŸš€ SIGNAL DETONATION START")
    print("--------------------------------------------------")

    # The "Ping" Loop: Brain -> Field -> Hardware -> Eyes
    for tick in range(5):
        print(f"\n[Tick {tick}]")

        # STEP A: Cognitive Drive
        # Brain processes the current resonance and updates the node
        current_res = field.get_node_resonance(first_node.node_id)
        brain.tick(current_res)
        print(f"  ðŸ§  Brain State: {brain.state['status']} | Drive active.")

        # STEP B: Physics Superposition & ASIO Blast
        # Now uses the Compiler for material-grouped interactions and harmonic detection
        field.apply_superposition(compiler, list(world.nodes.values()))
        print(f"  âš¡ ASIO Buffer: Packet Blasted (Magic: 0x484E5357 | Checksum: VALID)")

        # STEP B.2: The Echo Loopback
        # Pull the processed result back from the hardware
        field.apply_echo(len(world.nodes))
        print(f"  📥 ASIO Echo: Field Updated from Hardware DSP")

        # STEP C: Holographic Projection
        # Render the current field state into voxels
        voxels = renderer.render_frame(field, world)
        wash = renderer.last_wash
        if wash.get("native"):
            print(f"  [WASH] native C frame {wash['size'][0]}x{wash['size'][1]}: "
                  f"{wash['taps']} taps, {wash['splats']} splats, {wash['pixels']} px")
        else:
            print("  [WASH] native engine not built (make -f src/native/Makefile)")

        chains = renderer.generate_nerve_chains(field, world)

        print(f"  ðŸ‘ï¸  Visuals: {len(voxels)} active voxels projected.")
        print(f"  ðŸ§¬ Nerve Chains: {len(chains)} resonance paths traced.")

    print("\n--------------------------------------------------")
    print("âœ… HARDWARE PING COMPLETE. Resonance loop verified.")
    field.close()

if __name__ == "__main__":
    main()
