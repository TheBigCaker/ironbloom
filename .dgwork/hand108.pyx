#!/usr/bin/env python3
"""A hand bone whose segment strayed 5x its own thickness: which end moved, and
how far its mesh is from the segment it now has."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
for bid in (108, 138, 111):
    b = byid[bid]
    own = [pts[i] for i in range(n) if ids[i] == bid]
    print("bone %d group %s parent %s group %s attach %s thick %.4f len %.4f stray %.2f" % (
        bid, b["group"], b["parent"], byid[b["parent"]]["group"] if b["parent"] else None,
        b.get("attach"), b["thickness"], b["length"], b["stray_ratio"]))
    print("  head %s tail %s" % (["%.4f" % v for v in b["head"]], ["%.4f" % v for v in b["tail"]]))
    print("  its mesh spans %s .. %s" % (
        ["%.4f" % min(p[k] for p in own) for k in range(3)],
        ["%.4f" % max(p[k] for p in own) for k in range(3)]))
    print("  mesh centroid %s, %d points" % (
        ["%.4f" % (sum(p[k] for p in own) / len(own)) for k in range(3)], len(own)))
    p = byid.get(b["parent"])
    if p:
        print("  parent head %s tail %s thick %.4f" % (
            ["%.4f" % v for v in p["head"]], ["%.4f" % v for v in p["tail"]], p["thickness"]))
        print("  nearest point of the parent's body to my mesh: %.4f" % min(
            bb.point_seg(q, p["head"], p["tail"]) for q in own))
