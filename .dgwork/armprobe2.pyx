#!/usr/bin/env python3
"""How far is each upper-arm bone's shoulder end from the torso group's own
points, and from the torso group's bones? The mesh is the frame; the bones are
our guess at it."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
pts = res["_hw_pts"]
owner = res["_hw_owner"]
torso = [b for b in res["members"] if b["group"] == "torso"]
tids = {t["id"] for t in torso}
tpts = [pts[i] for i in range(len(pts)) if owner[i] in tids]
print("torso group: %d bones, %d points" % (len(torso), len(tpts)))

for bid in (87, 117):
    b = byid[bid]
    for e in ("head", "tail"):
        p = b[e]
        dmin = min(bb.dist3(p, q) for q in tpts)
        dbone = min(bb.point_seg(p, t["head"], t["tail"]) for t in torso)
        print("bone %d %s: nearest torso point %.3f, nearest torso bone axis %.3f"
              % (bid, e, dmin, dbone))
    # the arm's own points: how far does its mesh reach toward the torso?
    own = [pts[i] for i in range(len(pts)) if owner[i] == bid]
    if own:
        dmin = min(min(bb.dist3(p, q) for q in tpts) for p in own)
        print("  bone %d: its own %d points come within %.3f of a torso point"
              % (bid, len(own), dmin))
