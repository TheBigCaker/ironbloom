#!/usr/bin/env python3
"""Where does an upper arm's mesh actually touch the torso's mesh?

No rule is applied here. For each upper arm, every one of its own mesh points is
measured against every torso-group mesh point, and the closest pair is reported
with the two points and the bones that own them.
"""
import math
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
bags = {}
for i in range(n):
    if ids[i] > 0:
        bags.setdefault(ids[i], []).append(pts[i])

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
torso = [b for b in res["members"] if b["group"] == "torso"]

print("bones by link:", {k: len([b for b in res["members"] if b["link"] == k])
                         for k in set(b["link"] for b in res["members"])})
cross = [b for b in res["members"] if b["link"] == "group"
         and byid[b["parent"]]["group"] != b["group"]]
print("group links that cross a group:", len(cross))
for b in cross:
    print("   bone %d (%s) -> parent %d (%s)" % (b["id"], b["group"], b["parent"],
                                                 byid[b["parent"]]["group"]))

for bid in (87, 117):
    b = byid[bid]
    mine = bags[bid]
    print()
    print("=== upper arm %d (%s) ===" % (bid, b["group"]))
    print("  mesh points %d  centroid %s" % (len(mine), ["%.3f" % v for v in b["centroid"]]))
    for k, ax in enumerate("xyz"):
        lo = min(p[k] for p in mine)
        hi = max(p[k] for p in mine)
        print("  mesh %s %.3f .. %.3f" % (ax, lo, hi))
    best = (9.9, None, None, None)
    for p in mine:
        for o in torso:
            for q in bags[o["id"]]:
                d = math.sqrt((p[0]-q[0])**2 + (p[1]-q[1])**2 + (p[2]-q[2])**2)
                if d < best[0]:
                    best = (d, p, q, o["id"])
    d, p, q, oid = best
    print("  closest gap to the torso mesh: %.4f" % d)
    print("    arm point   %s" % ["%.3f" % v for v in p])
    print("    torso point %s  (torso bone %d)" % (["%.3f" % v for v in q], oid))
    print("    middle      %s" % ["%.3f" % v for v in [(p[k]+q[k])*0.5 for k in range(3)]])
    # how far is that arm point from the arm's own two ends?
    print("    that arm point is %.3f from head, %.3f from tail" %
          (bb.dist3(p, b["head"]), bb.dist3(p, b["tail"])))
    # nearest of the arm's own mesh points to each torso group bone centroid
    tb = byid[oid]
    print("    parent bone %d: mid %s len %.3f" % (oid, ["%.3f" % v for v in tb["mid"]], tb["length"]))
