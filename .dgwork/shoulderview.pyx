#!/usr/bin/env python3
"""Torso meshes in grey, the arm bones in colour, and an amber dot at the socket.
Also prints where the socket lands in pixels so a crop can be aimed at it."""
import json, math, struct, sys
sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

CLOUD = "/tmp/up/ib/both.side0.bin"
BIN = "/tmp/up/ib/shoulderview.bin"
W, H = 7680, 4320

res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, False)
meta = json.load(open(CLOUD[:-4] + ".json"))
n, pts = bb.read_cloud(CLOUD)
ids = bb.read_bone_ids(CLOUD[:-4] + ".bone.bin", n)
by = {b["id"]: b for b in res["members"]}

LEFT = {87, 88, 89}      # upper arm, forearm pair (the arm bent across the chest)
RIGHT = {117, 118, 119}
draw = []
for i in range(n):
    b = ids[i]
    if b <= 0:
        continue
    if by[b]["group"] in ("torso", "pelvis", "neck"):
        col = (0.62, 0.65, 0.70)
    else:
        col = (0.224, 0.259, 0.302)
    draw.append((pts[i], col, 0.006))
for b in res["members"]:
    if b["group"] not in ("torso", "pelvis", "neck"):
        continue
    h, t = b["head"], b["tail"]
    k = bb.seg_count(b, 2, 0.75)
    for j in range(k):
        u = j / float(k - 1)
        draw.append(([h[d] + (t[d] - h[d]) * u for d in range(3)],
                     (0.224, 0.259, 0.302), 0.004))
    for bid, col in ((87, (1.0, 0.45, 0.10)), (117, (0.15, 0.85, 1.0))):
        b2 = by[bid]
        h2, t2 = b2["head"], b2["tail"]
        k2 = bb.seg_count(b2, 2, 0.75)
        for j in range(k2):
            u = j / float(k2 - 1)
            draw.append(([h2[d] + (t2[d] - h2[d]) * u for d in range(3)], col,
                         max(b2["thickness"], 0.004)))
    break
for bid in (87, 117):
    b = by[bid]
    at = b["attach"] or "head"
    draw.append((b[at], (1.0, 0.85, 0.10), max(b["thickness"] * 1.6, 0.02)))
    # a faint outline ring round the socket so it reads on a grey rib
    for k in range(1, 9):
        ang = k * 0.7853981634
        p = [b[at][d] + (0.045 if d == 1 else 0.0) * (1 if d == 1 else 0) for d in range(3)]
    print("socket bone %d at" % bid, [round(v, 3) for v in b[at]])
buf = [struct.pack("<i", len(draw))]
buf.append(b"".join(struct.pack("<3f", *p) for p, c, r in draw))
buf.append(b"".join(struct.pack("<3f", *c) for p, c, r in draw))
buf.append(b"".join(struct.pack("<f", r) for p, c, r in draw))
open(BIN, "wb").write(b"".join(buf))
json.dump({"cam_pos": meta["cam_pos"], "cam_target": meta["cam_target"],
           "fov_deg": meta["fov_deg"]}, open(BIN[:-4] + ".json", "w"))
print("wrote", BIN, len(draw), "points")

# where does each socket land at W x H?
cp, ct, fov = meta["cam_pos"], meta["cam_target"], meta["fov_deg"]
f = [ct[k] - cp[k] for k in range(3)]
l = math.sqrt(sum(v * v for v in f)); f = [v / l for v in f]
up = [0.0, 1.0, 0.0]
r = [f[1] * up[2] - f[2] * up[1], f[2] * up[0] - f[0] * up[2], f[0] * up[1] - f[1] * up[0]]
l = math.sqrt(sum(v * v for v in r)); r = [v / l for v in r]
u = [r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]]
focal = (H / 2.0) / math.tan(math.radians(fov) / 2.0)
for bid in (87, 117):
    p = by[bid][by[bid]["attach"] or "head"]
    d = [p[k] - cp[k] for k in range(3)]
    z = sum(d[k] * f[k] for k in range(3))
    sx = W / 2.0 + sum(d[k] * r[k] for k in range(3)) / z * focal
    sy = H / 2.0 - sum(d[k] * u[k] for k in range(3)) / z * focal
    print("socket bone %d at %.0f,%.0f" % (bid, sx, sy))
