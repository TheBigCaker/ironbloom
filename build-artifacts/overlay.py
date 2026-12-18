#!/usr/bin/env python3
"""One cloud with two layers: every bone mesh point in grey, every bone segment
on top in bright green. Where a segment does not follow its mesh, it shows."""
import shutil
import struct
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)

draw = []
for i in range(n):
    if ids[i] > 0:
        draw.append((pts[i], (0.55, 0.58, 0.62), 0.006))
grey = len(draw)
for b in res["members"]:
    h, t = b["head"], b["tail"]
    k = bb.seg_count(b, 2, 0.75) if hasattr(bb, "seg_count") else 12
    for j in range(k):
        u = j / float(k - 1)
        p = [h[d] + (t[d] - h[d]) * u for d in range(3)]
        draw.append((p, (0.05, 1.0, 0.10), max(b["thickness"], 0.004)))
print("mesh points %d, segment points %d" % (grey, len(draw) - grey))
buf = [struct.pack("<i", len(draw))]
buf.append(b"".join(struct.pack("<3f", *p) for p, c, r in draw))
buf.append(b"".join(struct.pack("<3f", *c) for p, c, r in draw))
buf.append(b"".join(struct.pack("<f", r) for p, c, r in draw))
with open("/tmp/up/ib/overlay.bin", "wb") as f:
    f.write(b"".join(buf))
shutil.copy("/tmp/up/ib/frame.joints.json", "/tmp/up/ib/overlay.json")
print("wrote /tmp/up/ib/overlay.bin")
