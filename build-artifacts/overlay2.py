#!/usr/bin/env python3
"""The two upper arms colour-coded over their own meshes.

Bone 87 (and its mesh) red, bone 117 (and its mesh) blue. Every other bone's
mesh grey, its segment green. If a red line does not sit on the red mesh, it
shows at once.
"""
import shutil
import struct
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)

ARMS = {87: ((1.0, 0.35, 0.30), (1.0, 0.75, 0.10)),
        117: ((0.35, 0.55, 1.0), (0.20, 0.95, 1.0))}
draw = []
for i in range(n):
    if ids[i] > 0:
        col = ARMS[ids[i]][0] if ids[i] in ARMS else (0.45, 0.48, 0.52)
        draw.append((pts[i], col, 0.006))
for b in res["members"]:
    h, t = b["head"], b["tail"]
    col = ARMS[b["id"]][1] if b["id"] in ARMS else (0.05, 1.0, 0.10)
    k = 16
    for j in range(k):
        u = j / float(k - 1)
        draw.append(([h[d] + (t[d] - h[d]) * u for d in range(3)], col,
                     max(b["thickness"], 0.005)))
buf = [struct.pack("<i", len(draw))]
buf.append(b"".join(struct.pack("<3f", *p) for p, c, r in draw))
buf.append(b"".join(struct.pack("<3f", *c) for p, c, r in draw))
buf.append(b"".join(struct.pack("<f", r) for p, c, r in draw))
with open("/tmp/up/ib/overlay2.bin", "wb") as f:
    f.write(b"".join(buf))
shutil.copy("/tmp/up/ib/frame.joints.json", "/tmp/up/ib/overlay2.json")
print("wrote /tmp/up/ib/overlay2.bin  %d points" % len(draw))
