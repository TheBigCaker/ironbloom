#!/usr/bin/env python3
"""Where does the frame put the shoulder? Look at the arm bones, the joints
that touch them, and the torso's own shape. No new rule, just the facts."""
import json
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}

with open("/tmp/up/ib/frame.json") as f:
    meta = json.load(f)
print("sidecar keys:", sorted(meta.keys()))
for m in meta.get("members", [])[:3]:
    print("  member:", json.dumps(m)[:300])

print()
print("=== upper arm bones (group 'upper') ===")
for b in res["members"]:
    if b["group"] != "upper":
        continue
    par = byid.get(b["parent"])
    print("bone %d  len %.3f  thick %.4f  head %s  tail %s" %
          (b["id"], b["length"], b["thickness"],
           ["%.3f" % v for v in b["head"]], ["%.3f" % v for v in b["tail"]]))
    print("     parent %s (group %s)  link %s  attach %s" %
          (b["parent"], par["group"] if par else None, b["link"], b["attach"]))
    for j in res["joints"]:
        if b["id"] in j["bones"]:
            others = [(o, byid[o]["group"]) for o in j["bones"] if o != b["id"]]
            print("     joint %s at %s  bones %s" %
                  (j.get("kind"), ["%.3f" % v for v in j["at"]],
                   " ".join("%d(%s)" % o for o in others)))

print()
print("=== torso bones ===")
for b in res["members"]:
    if b["group"] == "torso":
        print("bone %d  len %.3f  thick %.4f  mid %s" %
              (b["id"], b["length"], b["thickness"], ["%.3f" % v for v in b["mid"]]))
