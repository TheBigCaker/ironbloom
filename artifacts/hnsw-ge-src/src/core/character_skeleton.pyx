# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.


from typing import Dict, List, Optional
from src.core.tri_hnsw import TriHNSWGraph, TriHNSWNode, ResonanceVector12

class CharacterSkeleton:
    """
    Constructs a humanoid skeleton using the Tri-HNSW fractal graph structure.
    Bones are nodes, joints are local edges, and muscles/tissue exist as 
    fractal sub_graphs inside the bone nodes.
    """
    cpdef object __init__(object self, str char_id):
        self.char_id = char_id
        self.graph = TriHNSWGraph(f"skeleton_{char_id}")
        self._build_skeleton()

    cpdef object _build_skeleton(object self):
        # 1. Define the bones (Nodes)
        # These are the major articulation points.
        bones = [
            "pelvis", 
            "spine_01", "spine_02", "spine_03", "neck", "head",
            "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
            "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
            "thigh_l", "calf_l", "foot_l",
            "thigh_r", "calf_r", "foot_r"
        ]

        for bone in bones:
            node = self.graph.add_node(bone)
            # Bone material has very high structural tension (rigidity) 
            # and dense gauge (mass).
            node.material_id = "bone_calcium"
            
            # Fractal Detail: Inside each bone node is another entire HNSW graph 
            # representing the muscles, tendons, and tissues attached to it.
            node.sub_graph = TriHNSWGraph(f"tissue_{bone}")
            self._build_tissue_subgraph(node.sub_graph)

        # 2. Define the joints (Edges)
        # The edges define the topological paths that wave resonance (movement, impact) 
        # can travel through the body.
        joints = [
            ("pelvis", "spine_01"), ("spine_01", "spine_02"), 
            ("spine_02", "spine_03"), ("spine_03", "neck"), ("neck", "head"),
            ("spine_03", "clavicle_l"), ("clavicle_l", "upperarm_l"), 
            ("upperarm_l", "lowerarm_l"), ("lowerarm_l", "hand_l"),
            ("spine_03", "clavicle_r"), ("clavicle_r", "upperarm_r"), 
            ("upperarm_r", "lowerarm_r"), ("lowerarm_r", "hand_r"),
            ("pelvis", "thigh_l"), ("thigh_l", "calf_l"), ("calf_l", "foot_l"),
            ("pelvis", "thigh_r"), ("thigh_r", "calf_r"), ("calf_r", "foot_r")
        ]

        for bone_a, bone_b in joints:
            # Connect the bones topologically. 
            self.graph.link(bone_a, bone_b, layer="local")

    cpdef object _build_tissue_subgraph(object self, object tissue_graph):
        """
        Populates the fractal sub-graph of a bone with muscle and tissue nodes.
        These nodes act as acoustic/tension modifiers on the parent bone.
        """
        # A simplified example: flexors, extensors, and fascia
        muscles = ["muscle_flexor", "muscle_extensor", "connective_fascia"]
        for m in muscles:
            node = tissue_graph.add_node(m)
            node.material_id = "muscle_tissue" # High elasticity, high energy capacity
            
        # Tissues are highly interconnected locally
        tissue_graph.link("muscle_flexor", "muscle_extensor", layer="local")
        tissue_graph.link("muscle_extensor", "connective_fascia", layer="local")
        tissue_graph.link("connective_fascia", "muscle_flexor", layer="local")

    cpdef object apply_pose_resonance(object self, object pose_data, object ResonanceVector12]):
        """
        Applies a pose or animation frame by injecting spatial resonance into the bone nodes.
        """
        for bone, res_vec in pose_data.items():
            node = self.graph.nodes.get(bone)
            if node:
                node.update_resonance(res_vec)
                # Top-down propagation: The bone's spatial movement forces 
                # the muscle subgraph to respond and update its tension states.
                node.propagate_resonance(res_vec)
