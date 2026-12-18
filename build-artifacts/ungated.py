#!/usr/bin/env python3
"""The part test with no distance gate: how many pairs does it join, and does it
join the limb boundaries?"""
import math
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

PAIRS = (("upper", "torso"), ("fore", "upper"), ("hand", "fore"),
         ("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin"),
         ("neck", "torso"), ("head", "neck"), ("pelvis", "torso"))

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    bones = res["members"]
    byid = {b["id"]: b for b in bones}
    hw, owner = res["_hw_pts"], res["_hw_owner"]
    touch = {b["id"]: max(b["thickness"], 0.005) for b in bones}
    cell = 0.05
    grid = {}
    for p, o in zip(hw, owner):
        k = (int(math.floor(p[0] / cell)), int(math.floor(p[1] / cell)), int(math.floor(p[2] / cell)))
        grid.setdefault(k, []).append((p, o))
    segs = {b["id"]: (b["head"], b["tail"]) for b in bones}

    def part_touches(a, b):
        """A hardware point owned by a or b that is on both bones."""
        ta, tb = touch[a], touch[b]
        reach = max(ta, tb)
        for p, o in zip(hw, owner):
            if o not in (a, b):
                continue
            if bb.point_seg(p, *segs[a]) <= ta and bb.point_seg(p, *segs[b]) <= tb:
                return True
        return False

    found = []
    for i in range(len(bones)):
        for k in range(i + 1, len(bones)):
            a, b = bones[i]["id"], bones[k]["id"]
            if part_touches(a, b):
                found.append((a, b))
    print("== %s: %d pairs joined by a part, no distance gate" % (tag, len(found)))
    for child, parent in PAIRS:
        kids = [b for b in bones if b["group"] == child]
        pars = {b["id"] for b in bones if b["group"] == parent}
        if not kids or not pars:
            continue
        joined = [k["id"] for k in kids
                  if any((min(k["id"], p), max(k["id"], p)) in {(min(x, y), max(x, y)) for x, y in found}
                         for p in pars)]
        print("  %-6s -> %-6s  %d of %d bones joined" % (child, parent, len(joined), len(kids)))
