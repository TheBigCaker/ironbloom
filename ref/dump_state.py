# Runs the ORIGINAL tap_somynence_48_sim.py unmodified (imported as a module),
# replays its three scenarios in its own order, and dumps the full 48-species
# state after every step, plus every field step() returns.
import json, os, sys, importlib.util
sys.path.insert(0, "ref/stub")
spec = importlib.util.spec_from_file_location("tap48", "ref/tap_somynence_48_sim.py")
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

SCEN = [
    ("Threat/Combat (The Vicious Cycle)", {"Threat":1.5,"PainLoad":0.8,"SocialSafety":0.0,"BreathDrive":0.05,"ActivityDemand":0.9,"FocusedTraining":0.0}),
    ("Active Recovery/Ritual (The Reset)", {"Threat":0.0,"PainLoad":0.1,"SocialSafety":1.2,"BreathDrive":1.0,"ActivityDemand":0.1,"FocusedTraining":0.5}),
    ("Proactive Tensegrity (The Harmonious Loop)", {"Threat":0.0,"PainLoad":0.0,"SocialSafety":1.5,"BreathDrive":1.5,"ActivityDemand":0.5,"FocusedTraining":1.5}),
]

sim = mod.Somynence48Simulator()
dt, steps = 0.1, 100
out = {}
for name, inputs in SCEN:
    sim.C[9] = 1.0; sim.C[13] = 1.0; sim.C[14] = 1.0; sim.C[15] = 1.0; sim.C[7] = 1.0
    hist = []
    for s in range(steps):
        m = sim.step(dt, inputs)
        hist.append({"C": [sim.C[i] for i in range(1, 49)], "m": m})
    out[name] = hist

with open("ref/state_ref.json", "w") as f:
    json.dump({"dt": dt, "steps": steps, "scenarios": SCEN, "results": out}, f)
print("wrote ref/state_ref.json", os.path.getsize("ref/state_ref.json"), "bytes")
