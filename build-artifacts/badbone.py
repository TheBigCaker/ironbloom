#!/usr/bin/env python3
"""The bones whose segment swung off their mesh: where the mesh is, where the
segment is, and which end moved."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}

for bid in (179, 88, 177, 84):
    b = byid[bid]
    own = [pts[i] for i in range(n) if ids[i] == bid]
    print("bone %d group %s parent %s attach %s thick %.3f len %.3f" % (
        bid, b["group"], b["parent"], b.get("attach"), b["thickness"], b["length"]))
    print("  segment head %s tail %s" % (["%.3f" % v for v in b["head"]],
                                         ["%.3f" % v for v in b["tail"]]))
    # the mesh's own extent along the segment's axis
    ax = b["axis"]
    ts = [sum((p[k] - b["head"][k]) * ax[k] for k in range(3)) for p in own]
    print("  mesh along the segment's axis: %.3f .. %.3f (segment is 0 .. %.3f)"
          % (min(ts), max(ts), b["length"]))
    worst = max(own, key=lambda p: bb.point_seg(p, b["head"], b["tail"]))
    print("  worst point %s at %.3f from the segment" % (
        ["%.3f" % v for v in worst], bb.point_seg(worst, b["head"], b["tail"])))
    p = byid.get(b["parent"])
    if p:
        print("  parent %d group %s head %s tail %s thick %.3f" % (
            p["id"], p["group"], ["%.3f" % v for v in p["head"]],
            ["%.3f" % v for v in p["tail"]], p["thickness"]))
    for k in res["members"]:
        if k["parent"] == bid:
            print("  child %d group %s head %s tail %s" % (
                k["id"], k["group"], ["%.3f" % v for v in k["head"]],
                ["%.3f" % v for v in k["tail"]]))
