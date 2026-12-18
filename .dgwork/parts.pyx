#!/usr/bin/env python3
"""Are the parts single pieces? Extent, owners, and which parts the types read."""
import json
import math
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
hw, owner, part = res["_hw_pts"], res["_hw_owner"], res["_hw_part"]
pts, own = {}, {}
for i, p in enumerate(hw):
    pts.setdefault(part[i], []).append(p)
    own.setdefault(part[i], set()).add(owner[i])

def diag(ps):
    lo = [min(p[k] for p in ps) for k in range(3)]
    hi = [max(p[k] for p in ps) for k in range(3)]
    return math.sqrt(sum((hi[k] - lo[k]) ** 2 for k in range(3)))

sizes = sorted(len(v) for v in pts.values())
print("parts %d, points per part: min %d p50 %d max %d;  at the 252 cap: %d"
      % (len(pts), sizes[0], sizes[len(sizes) // 2], sizes[-1],
         len([s for s in sizes if s == sizes[-1]])))
multi = len([p for p, o in own.items() if len(o) > 1])
print("parts whose points are owned by more than one bone: %d" % multi)

j = json.load(open("/tmp/up/ib/frame.bones.json"))
seen = {}
for jt in j["joints"]:
    p = (jt.get("part") or {})
    if p.get("from") != "hardware":
        continue
    pid = p["id"]
    seen[pid] = (jt["type"], jt.get("part_shape"), len(pts[pid]), diag(pts[pid]),
                 len(own[pid]))
print("\nreading part: type shape points extent owners joints")
for pid in sorted(seen, key=lambda k: -seen[k][3])[:24]:
    t, s, n, d, o = seen[pid]
    print("  p%-4d %-5s %-5s n=%-4d extent %.3f  owners %d" % (pid, t, s, n, d, o))
