#!/usr/bin/env python3
"""Every segment end against the nearest real bone point: the claim on the
README's segment page, re-measured for the joint-to-joint build."""
import math
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
bone_pts = [pts[i] for i in range(n) if ids[i] > 0]
d = []
for b in res["members"]:
    for e in ("head", "tail"):
        p = b[e]
        d.append(min(math.dist(p, q) for q in bone_pts))
d.sort()
k = len(d)
print("ends %d  p50 %.4f  p90 %.4f  max %.4f  over 0.1: %d" %
      (k, d[k // 2], d[min(k - 1, int(k * 0.9))], d[-1], len([v for v in d if v > 0.1])))
