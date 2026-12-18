#!/usr/bin/env python3
"""The true gap between two groups' meshes: the nearest pair of points that
belong to the two groups' bones. This is what the frame shows, not what the
bones' axes say."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

PAIRS = (("upper", "torso"), ("fore", "upper"), ("hand", "fore"),
         ("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin"),
         ("neck", "torso"), ("head", "neck"), ("pelvis", "torso"))

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    n, pts = bb.read_cloud(cloud)
    ids = bb.read_bone_ids(cloud[:-4] + ".bone.bin", n)
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    grp = {}
    for b in res["members"]:
        grp.setdefault(b["group"], set()).add(b["id"])
    print("== %s" % tag)
    for child, parent in PAIRS:
        cids = grp.get(child, set())
        pids = grp.get(parent, set())
        cp = [pts[i] for i in range(n) if ids[i] in cids]
        pp = [pts[i] for i in range(n) if ids[i] in pids]
        if not cp or not pp:
            print("  %-6s -> %-6s  no points" % (child, parent))
            continue
        best = (9.9, None, None)
        for a in cp[::3]:
            for b in pp:
                d = bb.dist3(a, b)
                if d < best[0]:
                    best = (d, a, b)
        print("  %-6s -> %-6s  nearest mesh points %.3f  (%d vs %d points)"
              % (child, parent, best[0], len(cp), len(pp)))
