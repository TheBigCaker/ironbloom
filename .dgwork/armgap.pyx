#!/usr/bin/env python3
"""Each upper-arm bone's own mesh against the torso group's mesh: the true gap,
and where on the arm the gap is (how far along the arm's axis)."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    n, pts = bb.read_cloud(cloud)
    ids = bb.read_bone_ids(cloud[:-4] + ".bone.bin", n)
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    byid = {b["id"]: b for b in res["members"]}
    tids = {b["id"] for b in res["members"] if b["group"] == "torso"}
    tpts = [pts[i] for i in range(n) if ids[i] in tids]
    print("== %s" % tag)
    for b in res["members"]:
        if b["group"] != "upper":
            continue
        own = [pts[i] for i in range(n) if ids[i] == b["id"]]
        best = (9.9, None, None)
        for a in own:
            for t in tpts:
                d = bb.dist3(a, t)
                if d < best[0]:
                    best = (d, a, t)
        d, a, t = best
        # how far along the arm's axis the touching point is, 0 at head, 1 at tail
        ax = b["axis"]
        s = sum((a[k] - b["head"][k]) * ax[k] for k in range(3))
        print("  bone %d: mesh gap %.3f at %.3f along its %.3f length (%.0f%%), "
              "stray %.2fx, %d points" % (
                  b["id"], d, s, b["length"], 100.0 * s / b["length"] if b["length"] else 0.0,
                  b["stray_ratio"], len(own)))
        print("    arm point %s, torso point %s" % (["%.3f" % v for v in a],
                                                    ["%.3f" % v for v in t]))
