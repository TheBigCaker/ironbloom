#!/usr/bin/env python3
"""Project a joint set to pixels with its dump's camera: where the balls are, and
the box of every joint, so a close-up can be cropped to them."""
import json
import math
import sys

bones_json, cloud_json, W, H = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
res = json.load(open(bones_json))
meta = json.load(open(cloud_json))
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

print("camera %s -> %s fov %s" % (pos, tgt, fov))
print("all joints box: %.0f,%.0f..%.0f,%.0f" % box([j["at"] for j in res["joints"]]))
balls = [j for j in res["joints"] if j["type"] == "ball"]
print("balls %d, box: %.0f,%.0f..%.0f,%.0f" % ((len(balls),) + box([j["at"] for j in balls])))
groups = {}
for j in balls:
    for b in j["bones"]:
        groups.setdefault(byid[b]["group"], []).append(j)
for g, js in sorted(groups.items(), key=lambda kv: -len(kv[1])):
    print("  %-8s %2d balls, box %.0f,%.0f..%.0f,%.0f" % ((g, len(js)) + box([j["at"] for j in js])))
for j in balls:
    print("  ball %-18s px %.0f,%.0f  part %s/%d" % (" ".join(str(b) for b in j["bones"]),
          px(j["at"])[0], px(j["at"])[1], j["part"]["from"], j["part"]["points"]))
