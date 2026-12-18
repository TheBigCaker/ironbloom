#!/usr/bin/env python3
"""Project joint centres to pixels with the dump's camera, so a close-up can be
cropped to the hand or the foot. Also prints the box of every joint, which must
sit inside the picture's content box if the projection is right."""
import json
import math
import sys

W, H = int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 2160
res = json.load(open("/tmp/up/ib/frame.bones.json"))
meta = json.load(open("/tmp/up/ib/frame.json"))
pos, tgt, fov = meta["cam_pos"], meta["cam_target"], meta["fov_deg"]
byid = {b["id"]: b for b in res["members"]}

f = [tgt[i] - pos[i] for i in range(3)]
n = math.sqrt(sum(v * v for v in f))
f = [v / n for v in f]
up = [0.0, 1.0, 0.0]
r = [f[1] * up[2] - f[2] * up[1], f[2] * up[0] - f[0] * up[2], f[0] * up[1] - f[1] * up[0]]
n = math.sqrt(sum(v * v for v in r))
r = [v / n for v in r]
u = [r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]]
t = math.tan(math.radians(fov) / 2.0)
asp = W / float(H)

def px(p):
    d = [p[i] - pos[i] for i in range(3)]
    z = sum(d[i] * f[i] for i in range(3))
    x = sum(d[i] * r[i] for i in range(3))
    y = sum(d[i] * u[i] for i in range(3))
    return (0.5 + 0.5 * x / (z * t * asp)) * W, (0.5 - 0.5 * y / (z * t)) * H

def box(pts):
    xs = [px(p) for p in pts]
    return (min(p[0] for p in xs), min(p[1] for p in xs), max(p[0] for p in xs), max(p[1] for p in xs))

print("all joints box: %.0f,%.0f..%.0f,%.0f" % box([j["at"] for j in res["joints"]]))
for g in ("hand", "foot", "head", "torso"):
    js = [j for j in res["joints"] if any(byid[b]["group"] == g for b in j["bones"])]
    if js:
        b = box([j["at"] for j in js])
        print("%-6s %2d joints box: %.0f,%.0f..%.0f,%.0f" % (g, len(js), *b))
