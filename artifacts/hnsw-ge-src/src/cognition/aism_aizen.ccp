/*
 * Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
 * Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
 */

@py
from __future__ import annotations
from typing import Dict, Any, List, Optional, Callable
from src.core.tri_hnsw import TriHNSWNode, ResonanceVector12
from ccp.scriptographs import (
    DragonRuntimeRegistry,
    scriptograph_execute_dragon_step,
    create_default_dragon_registry,
)
from ccp.native_db import CCPNativeDB


class AISMBlackboard:
    """
    Advanced 8AISM pub/sub memory space supporting turn persistence.
    """
    def __init__(self):
        self.data: Dict[str, Any] = {}
        self.subscribers: Dict[str, List[Callable]] = {}
        self.last_updated: float = 0.0

    def subscribe(self, key: str, callback: Callable):
        if key not in self.subscribers:
            self.subscribers[key] = []
        self.subscribers[key].append(callback)

    def set(self, key: str, value: Any):
        self.data[key] = value
        if key in self.subscribers:
            for cb in self.subscribers[key]:
                cb(key, value)

    def get(self, key: str, default: Any = None) -> Any:
        return self.data.get(key, default)

    def __repr__(self) -> str:
        return f"<AISMBlackboard keys={list(self.data.keys())}>"


class AISM_Aizen:
    """
    AISM/Aizen: Pure Symbolic Cognitive OS (8AISM mapped to HNSW nodes).
    """
    def __init__(self, node: TriHNSWNode, db: CCPNativeDB):
        self.node = node
        self.db = db
        self.blackboard = AISMBlackboard()
        self.node.blackboard = self.blackboard

        self.registry = DragonRuntimeRegistry(create_default_dragon_registry())

        # The pure symbolic 16-state cognitive loop from 8AISM (No ML placeholders)
        self.cognitive_cycle = [
            "SYMBOLIC", "FUZZY", "EXPERT", "BAYESIAN", "EVOLUTIONARY", "GENERATOR",
            "CNN", "RL", "MEMORY", "TOOL", "SANDBOX", "SUBGRAPH", "PLANNER",
            "SENSOR", "WORLD", "REASONER"
        ]

        self.state = {
            "graph_id": f"aizen-brain-{node.node_id}",
            "events": [],
            "status": "idle",
            "active_node_id": None,
            "dragon_last_provider": None
        }

    def tick(self, current_resonance: List[float]):
        """
        Executes one cycle of the true 8AISM symbolic loop.
        """
        self.blackboard.set("input_resonance", current_resonance)

        for state_id in self.cognitive_cycle:
            provider_name = self._resolve_provider_for_state(state_id)
            payload = {
                "node_id": self.node.node_id,
                "resonance": self.node.resonance_vector.to_list(),
                "blackboard": self.blackboard,
                "state": state_id
            }

            result = scriptograph_execute_dragon_step(
                state=self.state,
                registry=self.registry,
                provider_name=provider_name,
                operation="process",
                payload=payload,
                db=self.db
            )

            if "output_resonance" in result["event"]:
                new_res = result["event"]["output_resonance"]
                # Update physical geometry directly from cognitive thought
                self.node.update_resonance(ResonanceVector12(new_res))

            self.blackboard.set(f"state_{state_id}_out", result["event"].get("result"))

    def _resolve_provider_for_state(self, state_id: str) -> str:
        mapping = {
            # Logic & Fact (Urokoma)
            "SYMBOLIC": "urokoma",
            "REASONER": "urokoma",
            "WORLD": "urokoma",
            "PLANNER": "urokoma",
            "TOOL": "urokoma",
            "SANDBOX": "urokoma",
            
            # Emotion & Meta (Souryuu)
            "FUZZY": "souryuu",
            "EXPERT": "souryuu",
            
            # Somatic & Generative (Senryuu)
            "BAYESIAN": "senryuu",
            "EVOLUTIONARY": "senryuu",
            "GENERATOR": "senryuu",
            "CNN": "senryuu",
            "RL": "senryuu",
            
            # Memory (Ryujin)
            "MEMORY": "ryujin",
            "SENSOR": "ryujin",
            "SUBGRAPH": "ryujin",
        }
        return mapping.get(state_id, "souryuu")

    def __repr__(self) -> str:
        return f"AISM_Aizen(node={self.node.node_id}, status={self.state['status']})"

@end
