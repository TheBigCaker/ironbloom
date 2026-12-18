#!/usr/bin/env python3
"""What is around each upper-arm bone's shoulder end? The nearest point of every
other bone, with that bone's group, so we can see what the arm's mesh is near."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}

for bid in (87, 117):
    b = byid[bid]
    own = [i for i in range(n) if ids[i] == bid]
    print("bone %d group %s: %d points, head %s" % (
        bid, b["group"], len(own), ["%.3f" % v for v in b["head"]]))
    # the arm's own point nearest the torso group's points, and what it is near
    for e in ("head", "tail"):
        p = b[e]
        best = (9.9, None)
        for i in range(n):
            if ids[i] == bid:
                continue
            d = bb.dist3(p, pts[i])
            if d < best[0]:
                best = (d, i)
        d, i = best
        o = byid.get(ids[i], {})
        print("  %s: nearest other point %.3f, bone %s group %s" % (
            e, d, ids[i], o.get("group")))
    # the arm's own points: which other bone's points are nearest to the arm
    near = {}
    for i in own[::10]:
        p = pts[i]
        best = (9.9, None)
        for j in range(n):
            if ids[j] == bid:
                continue
            d = bb.dist3(p, pts[j])
            if d < best[0]:
                best = (d, j)
        d, j = best
        k = ids[j]
        if k not in near or d < near[k][0]:
            near[k] = (d, j)
    for k in sorted(near, key=lambda k: near[k][0])[:5]:
        o = byid.get(k, {})
        print("  arm point %.3f from bone %s group %s" % (near[k][0], k, o.get("group")))
