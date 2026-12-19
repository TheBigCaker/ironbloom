# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

from typing import Dict, Any, List, Callable, Optional
import math

class DragonRuntimeRegistry:
    _instance = None

    def __new__(cls, *args, **kwargs):
        if cls._instance is None:
            cls._instance = super(DragonRuntimeRegistry, cls).__new__(cls)
            cls._instance.providers = {}
        return cls._instance

    def __init__(self, *args, **kwargs):
        if not hasattr(self, 'providers'):
            self.providers = {}
        if args and isinstance(args[0], dict):
            self.providers.update(args[0])

    def register_provider(self, name: str, provider: Any):
        self.providers[name] = provider
        print(f"Provider '{name}' registered in DragonRuntime.")

    def get_provider(self, name: str):
        return self.providers.get(name)

class SenryuuDragonProvider:
    """Somatic/Generative Dragon: Hormones and Word Pool Execution."""
    def __init__(self):
        self.hormones = {"dopamine": 0.5, "serotonin": 0.5, "cortisol": 0.2}
        for i in range(len(self.hormones), 48):
            self.hormones[f"hormone_{i}"] = 0.5

    def process(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        state = payload["state"]
        res = list(payload["resonance"])
        # Spatial 6DoF modulation based on generative state (movement)
        if state == "GENERATOR":
            res[0] += self.hormones["dopamine"] * 0.1
        return {"output_resonance": res, "result": f"Senryuu executed {state}"}

class UrokomaDragonProvider:
    """Logic/Symbolic Dragon: Parses S-V-O triples and manages Goal Stack."""
    def process(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        state = payload["state"]
        res = list(payload["resonance"])
        # Symbolic routing modulates structural tension strings
        if state == "PLANNER":
            res[3] *= 1.05
        return {"output_resonance": res, "result": f"Urokoma executed {state}"}

class SouryuuDragonProvider:
    """Emotion/Meta Dragon: Tracks Valence/Arousal."""
    def process(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        state = payload["state"]
        res = list(payload["resonance"])
        bb = payload["blackboard"]
        # Emotion directly modifies energy fields (Strings 6-11)
        if state == "FUZZY":
            res[6] += 0.2 # Arousal spike
            bb.set("valence", res[6])
        return {"output_resonance": res, "result": f"Souryuu executed {state}"}

class RyujinDragonProvider:
    """Memory Dragon: Episodic storage and sub_graph recursion."""
    def process(self, payload: Dict[str, Any]) -> Dict[str, Any]:
        state = payload["state"]
        res = list(payload["resonance"])
        # Deep memory recall normalizes energy
        if state == "MEMORY":
            res[11] *= 0.9 
        return {"output_resonance": res, "result": f"Ryujin executed {state}"}

# Global initialization
registry = DragonRuntimeRegistry()
registry.register_provider("senryuu", SenryuuDragonProvider())
registry.register_provider("urokoma", UrokomaDragonProvider())
registry.register_provider("souryuu", SouryuuDragonProvider())
registry.register_provider("ryujin", RyujinDragonProvider())

def create_default_dragon_registry():
    return registry

def scriptograph_execute_dragon_step(**kwargs):
    """Executes the specific state logic inside the resolved Dragon provider."""
    provider_name = kwargs.get("provider_name")
    payload = kwargs.get("payload", {})
    provider = registry.get_provider(provider_name)
    
    # We no longer return the dummy [0.1]*12 template.
    # We dynamically calculate output resonance from the actual 8AISM states.
    if provider and hasattr(provider, "process"):
        result = provider.process(payload)
        return {'event': result}
    
    return {'event': {'output_resonance': payload.get("resonance", [0.0]*12), 'result': 'noop'}}
