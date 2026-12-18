#!/usr/bin/env python3
"""Bone 0 and every bone with no group: what they are, where they are, and which
bones their points touch."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
print("members: %d, ids %d..%d" % (len(res["members"]),
                                   min(byid), max(byid)))
nogroup = [b for b in res["members"] if not b["group"]]
print("bones with no group: %s" % " ".join(str(b["id"]) for b in nogroup))
for b in nogroup:
    print("  %d head %s tail %s len %.3f thick %.3f points %d" % (
        b["id"], ["%.3f" % v for v in b["head"]], ["%.3f" % v for v in b["tail"]],
        b["length"], b["thickness"], b["points"]))
print("bone 0 in members: %s" % (0 in byid))
print("points with bone id 0: %d" % sum(1 for i in range(n) if ids[i] == 0))
# which bones' points are nearest to bone 0's points
own = [i for i in range(n) if ids[i] == 0]
near = {}
for i in own[::5]:
    p = pts[i]
    best = (9.9, None)
    for j in range(n):
        if ids[j] == 0:
            continue
        d = bb.dist3(p, pts[j])
        if d < best[0]:
            best = (d, j)
    d, j = best
    k = ids[j]
    if k not in near or d < near[k][0]:
        near[k] = (d, j)
for k in sorted(near, key=lambda k: near[k][0])[:8]:
    o = byid.get(k, {})
    print("  bone 0 point %.3f from bone %s group %s" % (near[k][0], k, o.get("group")))
