#!/usr/bin/env python3
"""For each upper arm, the closest mesh point of every other group, on both
frames. If the arm's sleeve touches the body anywhere, this names the group."""
import json
import math
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

for cloud in ("/tmp/up/ib/frame.bin", "/tmp/up/ib/both.side1.bin"):
    n, pts = bb.read_cloud(cloud)
    ids = bb.read_bone_ids(cloud[:-4] + ".bone.bin", n)
    with open(cloud[:-4] + ".json") as f:
        side = json.load(f)
    grp = {m["bone"]: m.get("parent") for m in side.get("members", [])}
    bags = {}
    for i in range(n):
        if ids[i] > 0:
            bags.setdefault(ids[i], []).append(pts[i])
    ups = [bid for bid, g in grp.items() if g == "upper"]
    print()
    print("%s  upper arms %s" % (cloud.split("/")[-1], ups))
    for bid in sorted(ups):
        mine = bags.get(bid, ())
        if not mine:
            continue
        best = {}
        for o, g in grp.items():
            if o == bid or g is None or g in ("upper", "fore", "hand"):
                continue
            for p in mine:
                for q in bags.get(o, ()):
                    d = (p[0]-q[0])**2 + (p[1]-q[1])**2 + (p[2]-q[2])**2
                    if g not in best or d < best[g][0]:
                        best[g] = (d, o, p, q)
        row = sorted((math.sqrt(v[0]), g, v[1]) for g, v in best.items())
        print("  bone %d: closest to each other group" % bid)
        for d, g, o in row[:4]:
            print("     %-6s %.4f  (bone %d)" % (g, d, o))
