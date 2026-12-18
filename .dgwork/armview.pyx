#!/usr/bin/env python3
"""Each arm bag in its own colour, the built segment as a thick line."""
import json, math, struct, sys
sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

CLOUD = "/tmp/up/ib/both.side0.bin"
BIN = "/tmp/up/ib/armview.bin"
meta = json.load(open(CLOUD[:-4] + ".json"))
res = bb.build(CLOUD, 2.0)
n, pts = bb.read_cloud(CLOUD)
ids = bb.read_bone_ids(CLOUD[:-4] + ".bone.bin", n)
by = {b["id"]: b for b in res["members"]}

COL = {87: (0.95, 0.25, 0.20), 88: (0.95, 0.55, 0.10), 89: (0.95, 0.85, 0.15),
       117: (0.30, 0.45, 0.95), 118: (0.25, 0.75, 0.95), 119: (0.55, 0.95, 0.95)}
draw = []
for i in range(n):
    b = ids[i]
    if b <= 0:
        continue
    if by[b]["group"] in ("torso", "pelvis", "neck", "head"):
        draw.append((pts[i], (0.55, 0.57, 0.60), 0.004))
    elif b in COL:
        draw.append((pts[i], COL[b], 0.008))
for bid in (87, 117):
    b = by[bid]
    h, t = b["head"], b["tail"]
    k = 24
    for j in range(k):
        u = j / float(k - 1)
        draw.append(([h[d] + (t[d] - h[d]) * u for d in range(3)],
                     (1.0, 0.85, 0.10) if bid == 87 else (0.2, 1.0, 1.0), 0.02))
buf = [struct.pack("<i", len(draw))]
buf.append(b"".join(struct.pack("<3f", *p) for p, c, r in draw))
buf.append(b"".join(struct.pack("<3f", *c) for p, c, r in draw))
buf.append(b"".join(struct.pack("<f", r) for p, c, r in draw))
open(BIN, "wb").write(b"".join(buf))

cp, ct, fov = meta["cam_pos"], meta["cam_target"], meta["fov_deg"]
f = [cp[k] - ct[k] for k in range(3)]
f[1] = 0.0
l = math.sqrt(sum(v * v for v in f)); f = [v / l for v in f]
tgt = [(by[87]["centroid"][0] + by[117]["centroid"][0]) * 0.5, 3.25, -0.536]
dist = 1.9
views = {"front": [tgt[0] + f[0] * dist, tgt[1] + 0.15, tgt[2] + f[2] * dist],
         "side": [tgt[0] + f[2] * dist, tgt[1] + 0.15, tgt[2] - f[0] * dist]}
for name, cam in views.items():
    out = {"cam_pos": cam, "cam_target": tgt, "fov_deg": 55.0}
    json.dump(out, open(BIN[:-4] + "." + name + ".json", "w"))
    print(name, [round(v, 3) for v in cam])
