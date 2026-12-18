#!/usr/bin/env python3
"""Draw the meshes themselves: the torso group grey, one upper arm blue, the
other red. The segments are left out, so the picture shows the frame's own gap."""
import struct
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

cloud = "/tmp/up/ib/frame.bin"
out = "/tmp/up/ib/armcloud.bin"
n, pts = bb.read_cloud(cloud)
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
grp = {}
for b in res["members"]:
    grp.setdefault(b["group"], set()).add(b["id"])
torso = grp["torso"]
draw = []
for i in range(n):
    k = ids[i]
    if k == 0:
        continue
    if k in torso:
        c = (0.55, 0.55, 0.58)
    elif k == 87:
        c = (0.15, 0.45, 1.0)
    elif k == 117:
        c = (1.0, 0.15, 0.15)
    else:
        c = (0.16, 0.18, 0.20)
    draw.append((pts[i], c, 0.006))
print("drawing %d points" % len(draw))
buf = [struct.pack("<i", len(draw))]
buf.append(b"".join(struct.pack("<3f", *p[0]) for p in draw))
buf.append(b"".join(struct.pack("<3f", *p[1]) for p in draw))
buf.append(b"".join(struct.pack("<f", p[2]) for p in draw))
with open(out, "wb") as f:
    f.write(b"".join(buf))
print("wrote %s" % out)
