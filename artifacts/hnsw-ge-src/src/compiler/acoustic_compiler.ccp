/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@both
from __future__ import annotations
from array import array
from typing import List, Tuple, Dict, Any
from src.core.tri_hnsw import ResonanceVector12

class AcousticCompiler:
    """
    Transforms traditional 3D assets (meshes/materials) into
    the resonance-based matrices used by HNSW-GE.
    """
    __slots__ = ('target_resolution', 'material_library', 'peak_library')

    def __init__(self, target_resolution: float = 0.1):
        self.target_resolution = target_resolution
        self.material_library: Dict[str, array] = {}
        self.peak_library: Dict[str, List[float]] = {}

    def compile_asset(self, mesh_data: Any, material_properties: Dict[str, float]) -> List[ResonanceVector12]:
        """
        Converts a mesh and its materials into a set of resonance vectors for TriHNSWNodes.
        """
        voxels = self._voxelize(mesh_data)
        resonance_vectors = []
        for voxel in voxels:
            vector = self._map_to_resonance(voxel, material_properties)
            resonance_vectors.append(vector)
        return resonance_vectors

    def _voxelize(self, mesh_data: Any) -> List[Tuple[float, float, float]]:
        """
        Simulates converting a mesh into a point cloud of HNSW nodes.
        """
        return [
            (0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0),
            (1.0, 1.0, 0.0), (1.0, 0.0, 1.0), (0.0, 1.0, 1.0), (1.0, 1.0, 1.0)
        ]

    def _map_to_resonance(self, voxel: Tuple[float, float, float], props: Dict[str, float]) -> ResonanceVector12:
        spatial = [voxel[0], voxel[1], voxel[2], 0.0, 0.0, 0.0]
        energy = [
            props.get("conductivity", 0.1),
            props.get("density", 1.0),
            props.get("thermal_cap", 0.5),
            props.get("mass", 1.0),
            props.get("viscosity", 0.1),
            props.get("spin", 0.0)
        ]
        return ResonanceVector12(spatial + energy)

    def generate_material_matrix(self, material_id: str, props: Dict[str, float], peak_res: Optional[List[float]] = None) -> array:
        """
        Generates a specific 12x12 anisotropic interaction matrix and defines harmonic peaks.
        """
        tension = props.get("tension", 1.0)
        gauge = props.get("gauge", 1.0)

        # Anisotropy: Different strings scale differently based on material properties
        matrix = [0.0] * (12 * 12)
        for i in range(12):
            scale = tension * gauge * (1.0 + props.get(f"string_{i}_modifier", 0.0))
            matrix[i * 12 + i] = scale

        res = array('f', matrix)
        self.material_library[material_id] = res

        if peak_res:
            self.peak_library[material_id] = peak_res

        return res
@end
