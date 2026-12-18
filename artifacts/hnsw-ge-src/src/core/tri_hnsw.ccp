/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@both

from __future__ import annotations
from array import array
from typing import Dict, List, Optional, Set, Any

class ResonanceVector12:
    """
    The 12-string state of a node in HNSW-GE.
    Strings 0-5: Spatial 6DoF (X, Y, Z, Roll, Pitch, Yaw)
    Strings 6-11: Energy Fields (EM, Acoustic, Thermal, Gravitational, Hydrodynamic, Quantum)
    """
    __slots__ = ('data',)

    def __init__(self, values: Optional[List[float]] = None):
        # Using array.array('f') for C-level memory layout compatibility with CyGemm
        self.data = array('f', values if values is not None else [0.0] * 12)

    def __getitem__(self, idx: int) -> float:
        return self.data[idx]

    def __setitem__(self, idx: int, value: float):
        self.data[idx] = value

    def __len__(self) -> int:
        return 12

    def to_list(self) -> List[float]:
        return self.data.tolist()

    def __repr__(self) -> str:
        return f"ResonanceVector12({self.to_list()})"


class TriHNSWNode:
    """
    A fractal node within the Tri-HNSW system.
    Each node is itself a graph, and exists across three temporal/spatial layers.
    """
    __slots__ = ('node_id', 'resonance_vector', 'blackboard', 'local_edges', 'meta_edges', 'chrono_events', 'sub_graph', 'material_id')

    def __init__(self, node_id: str):
        self.node_id = node_id
        self.resonance_vector = ResonanceVector12()

        # Corrected to use the AISMBlackboard for structured cognitive memory
        try:
            from temp_run.src.cognition.aism_aizen import AISMBlackboard
            self.blackboard = AISMBlackboard()
        except ImportError:
            class DummyBlackboard:
                def __init__(self):
                    self.data = {}
                def set(self, k, v):
                    self.data[k] = v
                def get(self, k, d=None):
                    return self.data.get(k, d)
            self.blackboard = DummyBlackboard()

        self.material_id: str = "default"

        # connectivity layers
        self.local_edges: Set[str] = set() # High-resolution proximity links
        self.meta_edges: Set[str] = set()  # Topological shortcuts
        self.chrono_events: List[int] = [] # Sequence of event IDs from CCPNativeDB

        # Fractal property: this node can be a root for another HNSW graph
        self.sub_graph: Optional[TriHNSWGraph] = None

    def update_resonance(self, new_vector: ResonanceVector12):
        self.resonance_vector = new_vector

    def aggregate_resonance(self) -> ResonanceVector12:
        """Bottom-up aggregation: The node's resonance is the average of its sub-graph children."""
        if not self.sub_graph or not self.sub_graph.nodes:
            return self.resonance_vector

        sum_vec = [0.0] * 12
        for child_node in self.sub_graph.nodes.values():
            child_res = child_node.aggregate_resonance().to_list()
            for i in range(12):
                sum_vec[i] += child_res[i]

        n = len(self.sub_graph.nodes)
        avg_vec = [v / n for v in sum_vec]
        return ResonanceVector12(avg_vec)

    def propagate_resonance(self, parent_vec: ResonanceVector12):
        """Top-down propagation: The parent resonance modulates the child graph."""
        if not self.sub_graph:
            return

        parent_vals = parent_vec.to_list()
        for child_node in self.sub_graph.nodes.values():
            # Simple modulation: Add parent's resonance as a baseline offset
            current_vals = child_node.resonance_vector.to_list()
            modulated_vals = [cv + pv * 0.1 for cv, pv in zip(current_vals, parent_vals)]
            child_node.update_resonance(ResonanceVector12(modulated_vals))
            # Recurse down
            child_node.propagate_resonance(parent_vec)

    def trigger_fracture(self, threshold: float, graph: TriHNSWGraph):
        """
        Destruction/Fracture Physics:
        Deletes local_edges if the acoustic tension violently exceeds the threshold.
        String 7 is Acoustic Energy.
        """
        acoustic_tension = self.resonance_vector[7]
        if acoustic_tension > threshold:
            # Sever all local physics constraints (bones breaking, walls shattering)
            for neighbor_id in list(self.local_edges):
                graph.unlink(self.node_id, neighbor_id, layer="local")
            # Add an event for VFX/Audio trigger via blackboard
            self.blackboard.set("fractured", True)

    def __repr__(self) -> str:
        return f"TriHNSWNode(id={self.node_id}, resonance={self.resonance_vector})"


class TriHNSWGraph:
    """
    A Hierarchical Navigable Small World graph that manages fractal nodes.
    """
    def __init__(self, graph_id: str):
        self.graph_id = graph_id
        self.nodes: Dict[str, TriHNSWNode] = {}

    def add_node(self, node_id: str) -> TriHNSWNode:
        if node_id not in self.nodes:
            self.nodes[node_id] = TriHNSWNode(node_id)
        return self.nodes[node_id]

    def link(self, id_a: str, id_b: str, layer: str = "local"):
        node_a = self.nodes.get(id_a)
        node_b = self.nodes.get(id_b)
        if not node_a or not node_b:
            raise ValueError(f"Nodes {id_a} or {id_b} not found in graph {self.graph_id}")

        if layer == "local":
            node_a.local_edges.add(id_b)
            node_b.local_edges.add(id_a)
        elif layer == "meta":
            node_a.meta_edges.add(id_b)
            node_b.meta_edges.add(id_a)
        else:
            raise ValueError(f"Unknown layer: {layer}")

    def unlink(self, id_a: str, id_b: str, layer: str = "local"):
        node_a = self.nodes.get(id_a)
        node_b = self.nodes.get(id_b)
        if not node_a or not node_b:
            return

        if layer == "local":
            node_a.local_edges.discard(id_b)
            node_b.local_edges.discard(id_a)
        elif layer == "meta":
            node_a.meta_edges.discard(id_b)
            node_b.meta_edges.discard(id_a)

    def spawn_actor(self, actor_graph: TriHNSWGraph, target_node_id: str):
        """
        Core Object Model: UE5 SpawnActor equivalent.
        Inserts a new actor graph organically into the main HNSW without breaking meta_edges.
        """
        target_node = self.nodes.get(target_node_id)
        if not target_node:
            raise ValueError(f"Target node {target_node_id} not found.")

        # 1. Merge the actor's nodes into the world graph
        for n_id, n_obj in actor_graph.nodes.items():
            self.nodes[n_id] = n_obj

        # 2. Attach the topological root
        if actor_graph.nodes:
            root_id = list(actor_graph.nodes.keys())[0]
            # Link via local edge to physically attach it to the world
            self.link(target_node_id, root_id, layer="local")
            
            # Maintain meta_edges to preserve distance-agnostic routing shortcuts
            for n_id in actor_graph.nodes.keys():
                if n_id != root_id:
                    self.link(target_node_id, n_id, layer="meta")

    def get_neighbors(self, node_id: str, layer: str = "local") -> Set[str]:
        node = self.nodes.get(node_id)
        if not node: return set()
        return node.local_edges if layer == "local" else node.meta_edges

    def __repr__(self) -> str:
        return f"TriHNSWGraph(id={self.graph_id}, nodes={len(self.nodes)})"



@end
