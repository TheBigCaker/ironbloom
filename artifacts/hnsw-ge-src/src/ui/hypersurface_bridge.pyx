# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

from __future__ import annotations
from typing import Dict, Any, List
from ccp.webdsl import render_component
from src.core.tri_hnsw import TriHNSWGraph

class HypersurfaceBridge:
    """
    Bridges the HNSW-GE topological world to the Hypersurface UI.
    """
    def __init__(object self, object world, object field_source):
        self.world = world
        self.field_source = field_source
        self.active_slice = {"axis": "XY", "offset": 0.0}

    def set_slice(object self, str axis, double offset):
        self.active_slice = {"axis": axis, "offset": offset}

    def generate_ui_bindings(object self):
        intersecting_nodes = []
        for node_id, node in self.world.nodes.items():
            val = node.resonance_vector[0 if self.active_slice["axis"] == "XY" else 2]
            if abs(val - self.active_slice["offset"]) < 0.1:
                intersecting_nodes.append(node_id)

        bindings = {
            "slice_axis": self.active_slice["axis"],
            "slice_offset": str(self.active_slice["offset"]),
            "visible_nodes_count": str(len(intersecting_nodes)),
            "top_node": intersecting_nodes[0] if intersecting_nodes else "None",
            "resonance_peak": "432.12 Hz"
        }
        return bindings

    def render_overlay(object self, str component_name="HNSW_HUD"):
        bindings = self.generate_ui_bindings()
        return render_component({"HNSW_HUD": {"markup": "<div>{{visible_nodes_count}} nodes in slice</div>", "style": ""}}, component_name, bindings)

    def __repr__(object self):
        return f"HypersurfaceBridge(slice={self.active_slice})"
