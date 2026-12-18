#!/usr/bin/env python3
"""Measure why joints come out bare, and where the shape numbers fall."""
import json
import math
import os
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

CLOUD = "/tmp/up/ib/frame.bin"
res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, False)
bones = res["members"]
byid = {b["id"]: b for b in bones}
hw_pts, hw_owner, hw_part = res["_hw_pts"], res["_hw_owner"], res["_hw_part"]  # noqa
joints = res["joints"]

print("joints", len(joints))
bare = [j for j in joints if j["type"] == "bare"]
print("bare", len(bare))

# distance from each joint centre to the nearest hardware point owned by one of
# its own bones, and to the nearest part point at all
def nearest(j, owners=None):
    c = j["at"]
    best = (1e9, None, None)
    for i, p in enumerate(hw_pts):
        if owners is not None and hw_owner[i] not in owners:
            continue
        d = math.sqrt((p[0] - c[0]) ** 2 + (p[1] - c[1]) ** 2 + (p[2] - c[2]) ** 2)
        if d < best[0]:
            best = (d, hw_owner[i], hw_part[i] if hw_part else None)
    return best

print("\nbare joints: nearest owned part point, and its owner")
for j in sorted(bare, key=lambda j: nearest(j, set(j["bones"]))[0]):
    d, o, p = nearest(j, set(j["bones"]))
    tg = [byid[b]["thickness"] for b in j["bones"]]
    gap = j.get("gap")
    print("  %-6s bones %-14s gap %-6s thick %.3f/%.3f  near owned %.3f (bone %s part %s)  near any %.3f"
          % (j.get("kind"), " ".join(str(b) for b in j["bones"]),
             ("%.3f" % gap) if gap is not None else "-", tg[0], tg[1], d, o, p, nearest(j)[0]))

# where the shape numbers actually fall: every part in every joint
rows = []
for j in joints:
    c = j["at"]
    owners = set(j["bones"])
    groups = {}
    for i, p in enumerate(hw_pts):
        if hw_owner[i] not in owners:
            continue
        d = math.sqrt((p[0] - c[0]) ** 2 + (p[1] - c[1]) ** 2 + (p[2] - c[2]) ** 2)
        if d > 0.03:
            continue
        groups.setdefault(hw_part[i] if hw_part else 0, []).append((p, d))
    for pid, lst in groups.items():
        if len(lst) < 4:
            continue
        pts = [p for p, _ in lst]
        n = float(len(pts))
        m = [sum(p[k] for p in pts) / n for k in range(3)]
        cov = bb._cov(pts, m)
        cols = ((cov[0], cov[1], cov[2]), (cov[1], cov[3], cov[4]), (cov[2], cov[4], cov[5]))
        best = max(range(3), key=lambda k: cols[k][0] ** 2 + cols[k][1] ** 2 + cols[k][2] ** 2)
        l1, v1 = bb._top(cov, cols[best])
        c2 = (cov[0] - l1 * v1[0] * v1[0], cov[1] - l1 * v1[0] * v1[1], cov[2] - l1 * v1[0] * v1[2],
              cov[3] - l1 * v1[1] * v1[1], cov[4] - l1 * v1[1] * v1[2], cov[5] - l1 * v1[2] * v1[2])
        start = [0.0, 0.0, 0.0]
        k = min(range(3), key=lambda i: abs(v1[i]))
        start[k] = 1.0
        l2, v2 = bb._top(c2, start)
        l3 = max(0.0, (cov[0] + cov[3] + cov[5]) - l1 - l2)
        disc = (v1[1] * v2[2] - v1[2] * v2[1], v1[2] * v2[0] - v1[0] * v2[2], v1[0] * v2[1] - v1[1] * v2[0])
        nn = math.sqrt(sum(x * x for x in disc)) or 1.0
        disc = [x / nn for x in disc]
        along = 0.0
        for bid in owners:
            b = byid[bid]
            d3 = [b["tail"][q] - b["head"][q] for q in range(3)]
            ln = math.sqrt(sum(x * x for x in d3)) or 1.0
            along = max(along, abs(sum(disc[q] * d3[q] for q in range(3)) / ln))
        rows.append({"joint": j, "pid": pid, "n": len(pts),
                     "r2": l2 / l1 if l1 > 0 else 0, "r3": l3 / l1 if l1 > 0 else 0,
                     "ax": v1, "disc_ax": disc, "along": along,
                     "spread": math.sqrt((l1 + l2 + l3) / 3.0)})

print("\nparts found in joints: %d (points>=4)" % len(rows))
print("  l2/l1  (flat test): ", " ".join("%.2f" % r["r2"] for r in sorted(rows, key=lambda r: r["r2"])))
print("  l3/l1  (thin test): ", " ".join("%.2f" % r["r3"] for r in sorted(rows, key=lambda r: r["r3"])))
print("  along (pivot test): ", " ".join("%.2f" % r["along"] for r in sorted(rows, key=lambda r: r["along"])))
sizes = sorted(r["n"] for r in rows)
print("  part points: min %d p10 %d p50 %d p90 %d max %d"
      % (sizes[0], sizes[len(sizes) // 10], sizes[len(sizes) // 2], sizes[int(len(sizes) * 0.9)], sizes[-1]))
