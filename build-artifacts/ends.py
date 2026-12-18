#!/usr/bin/env python3
"""Every segment end against the frame's nearest bone point: how far a joint sits
from real geometry. Also counts the ends."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
bone_pts = [pts[i] for i in range(n) if ids[i] != 0]
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
ds = []
for b in res["members"]:
    for e in ("head", "tail"):
        p = b[e]
        ds.append(min(bb.dist3(p, q) for q in bone_pts))
ds.sort()
print("segments %d, ends %d" % (len(res["members"]), len(ds)))
print("end to nearest bone point: median %.3f, p90 %.3f, max %.3f"
      % (ds[len(ds) // 2], ds[int(len(ds) * 0.9)], ds[-1]))
print("ends within 0.056: %d of %d" % (sum(1 for d in ds if d <= 0.056), len(ds)))
