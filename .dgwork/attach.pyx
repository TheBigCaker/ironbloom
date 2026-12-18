#!/usr/bin/env python3
"""Every limb attachment: does the child group have a joint to its parent group,
and how far is its attachment end from the parent group's bones?"""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

PAIRS = (("upper", "torso"), ("fore", "upper"), ("hand", "fore"),
         ("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin"),
         ("neck", "torso"), ("head", "neck"), ("pelvis", "torso"))

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    byid = {b["id"]: b for b in res["members"]}
    print("== %s" % tag)
    for child, parent in PAIRS:
        kids = [b for b in res["members"] if b["group"] == child]
        pars = [b for b in res["members"] if b["group"] == parent]
        if not kids or not pars:
            print("  %-6s -> %-6s  no such group" % (child, parent))
            continue
        joined = 0
        gaps = []
        for k in kids:
            js = [j for j in res["joints"] if k["id"] in j["bones"]
                  and set(j["bones"]) & {p["id"] for p in pars}]
            if js:
                joined += 1
            # the child's end nearest the parent group, and how far it is
            d = min(min(bb.point_seg(k[e], p["head"], p["tail"]) for e in ("head", "tail"))
                    for p in pars)
            gaps.append(d)
        print("  %-6s -> %-6s  %d of %d bones have a joint to the parent group; "
              "nearest end to the parent's axis: %s"
              % (child, parent, joined, len(kids),
                 " ".join("%.3f" % g for g in sorted(gaps))))
