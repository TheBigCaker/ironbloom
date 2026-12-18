/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@both
from src.core.tri_hnsw import TriHNSWGraph

def create_resonant_monolith(graph_id: str = "monolith_01", height: int = 10) -> TriHNSWGraph:
    """
    Constructs a brittle tuning fork / monolith out of fractal nodes.
    It has a solid base, a central pillar, and two prongs at the top.
    """
    graph = TriHNSWGraph(graph_id)
    
    # 1. The Base Node (Root)
    base = graph.add_node(f"{graph_id}_base")
    base.material_id = "brittle_crystal"
    base.resonance_vector[7] = 0.0 # Baseline acoustic tension
    
    # 2. Build the Pillar (Spine)
    prev_node = base
    for i in range(1, height):
        node = graph.add_node(f"{graph_id}_pillar_{i}")
        node.material_id = "brittle_crystal"
        
        # Connect vertically
        graph.link(prev_node.node_id, node.node_id, layer="local")
        
        # Meta edge from base to tip for rapid energy transfer
        if i == height - 1:
            graph.link(base.node_id, node.node_id, layer="meta")
            
        prev_node = node
        
    # 3. Add the Tuning Fork Prongs
    left_prong = graph.add_node(f"{graph_id}_prong_L")
    right_prong = graph.add_node(f"{graph_id}_prong_R")
    
    left_prong.material_id = "brittle_crystal"
    right_prong.material_id = "brittle_crystal"
    
    graph.link(prev_node.node_id, left_prong.node_id, layer="local")
    graph.link(prev_node.node_id, right_prong.node_id, layer="local")
    
    return graph
@end
