#!/usr/bin/env python3
"""What is the far arm's mesh nearest to? The nearest point of every other bone's
mesh, with that bone's group, for the arm that does not touch the torso."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

for tag, cloud, bid in (("jupiter", "/tmp/up/ib/frame.bin", 117),
                        ("susanoo", "/tmp/up/ib/both.side1.bin", 87)):
    n, pts = bb.read_cloud(cloud)
    ids = bb.read_bone_ids(cloud[:-4] + ".bone.bin", n)
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    byid = {b["id"]: b for b in res["members"]}
    own = [pts[i] for i in range(n) if ids[i] == bid]
    near = {}
    for a in own[::2]:
        best = (9.9, None)
        for j in range(n):
            if ids[j] == bid or ids[j] == 0:
                continue
            d = bb.dist3(a, pts[j])
            if d < best[0]:
                best = (d, j)
        d, j = best
        k = ids[j]
        if k not in near or d < near[k][0]:
            near[k] = (d, j)
    print("== %s bone %d group %s" % (tag, bid, byid[bid]["group"]))
    for k in sorted(near, key=lambda k: near[k][0])[:6]:
        o = byid.get(k, {})
        print("  %.3f from bone %3d group %-6s (len %.3f thick %.3f)" % (
            near[k][0], k, o.get("group"), o.get("length", 0), o.get("thickness", 0)))
