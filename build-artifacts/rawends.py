#!/usr/bin/env python3
"""The raw mesh ends of each arm bone: before any socket rule runs.

For every bone, the principal axis of its own points and the two extreme points
along it. Then, for each raw end, the distance to the torso mesh, so the read of
"which end sits at the shoulder" is not made by the socket rule that is being
checked.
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
meta = bb.read_cloud_full("/tmp/up/ib/frame.bin")  # unused, keeps the ABI warm

groups = {}
import json
with open("/tmp/up/ib/frame.json") as f:
    side = json.load(f)
for m in side.get("members", []):
    groups[m["bone"]] = m.get("parent")
torso_ids = [bid for bid, g in groups.items() if g == "torso"]
torso_pts = []
for bid in torso_ids:
    torso_pts.extend(bags.get(bid, ()))
print("torso bones %d, torso points %d" % (len(torso_ids), len(torso_pts)))

def raw_ends(bid):
    p = bags[bid]
    k = float(len(p))
    c = [sum(q[d] for q in p) / k for d in range(3)]
    ax = bb.principal_axis(p, c)
    tmin, tmax = 1e9, -1e9
    lo = hi = None
    for q in p:
        t = sum((q[d] - c[d]) * ax[d] for d in range(3))
        if t < tmin:
            tmin, lo = t, q
        if t > tmax:
            tmax, hi = t, q
    return c, ax, lo, hi, tmax - tmin

def near_torso(q, bone_of=None):
    best = (9.9, None)
    for o in torso_ids:
        for r in bags[o]:
            d = bb.dist3(q, r)
            if d < best[0]:
                best = (d, o)
    return best

joints = {}
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
for j in res["joints"]:
    for a in j["bones"]:
        for b in j["bones"]:
            if a != b:
                joints.setdefault((a, b), j["at"])

for bid in (87, 117, 88, 89, 118, 119):
    if bid not in bags:
        continue
    c, ax, lo, hi, ln = raw_ends(bid)
    print()
    print("bone %3d %-5s raw length %.3f  centroid %s" %
          (bid, groups.get(bid), ln, ["%.3f" % v for v in c]))
    for name, q in (("end A", lo), ("end B", hi)):
        d, o = near_torso(q)
        print("   %s %s  nearest torso %.3f (bone %d)" % (name, ["%.3f" % v for v in q], d, o))
    for other in (88, 89, 87, 118, 119, 117):
        if other == bid or (bid, other) not in joints:
            continue
        at = joints[(bid, other)]
        print("   joint with %3d at %s  dist to end A %.3f  end B %.3f" %
              (other, ["%.3f" % v for v in at], bb.dist3(at, lo), bb.dist3(at, hi)))
