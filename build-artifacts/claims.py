#!/usr/bin/env python3
"""Count the typed joints by the groups they join, and check the claims."""
import json
from collections import Counter

res = json.load(open("/tmp/up/ib/frame.bones.json"))
byid = {b["id"]: b for b in res["members"]}

def pairs(j):
    gs = sorted({byid[b]["group"] for b in j["bones"]})
    return "+".join(gs)

for t in ("hinge", "pivot", "ball"):
    c = Counter(pairs(j) for j in res["joints"] if j["type"] == t)
    print("%-5s %2d joints: %s" % (t, sum(c.values()),
                                   "  ".join("%s %d" % kv for kv in c.most_common())))

print("\nhinges:")
for j in res["joints"]:
    if j["type"] == "hinge":
        p = j["part"]
        print("  %-22s part %s/%d %-4s along %.2f" % (pairs(j), p["from"], p["points"],
                                                     j["part_shape"], j["along"]))
print("\npivots in the hand and their parts:")
for j in res["joints"]:
    if j["type"] == "pivot" and {byid[b]["group"] for b in j["bones"]} == {"hand"}:
        p = j["part"]
        print("  %-22s part %s/%d %-4s along %.2f" % ("+".join(str(b) for b in j["bones"]),
                                                     p["from"], p["points"], j["part_shape"], j["along"]))
print("\nbone-mesh joints:")
for j in res["joints"]:
    if (j.get("part") or {}).get("from") == "bone":
        print("  %-16s %s" % ("+".join(str(b) for b in j["bones"]), j["type"]))
