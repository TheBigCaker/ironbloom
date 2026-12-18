#!/usr/bin/env python3
"""The two upper-arm bones and the bones around them: where they are, who their
parent is, and how far their ends are from the torso."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
torso = [b for b in res["members"] if b["group"] == "torso"]


def near_torso(b):
    best = (9.9, None, None)
    for t in torso:
        for e in ("head", "tail"):
            d = bb.point_seg(b[e], t["head"], t["tail"])
            if d < best[0]:
                best = (d, t["id"], e)
    return best


for bid in (87, 117):
    b = byid[bid]
    d, tid, te = near_torso(b)
    print("bone %d group %s parent %s attach %s" % (bid, b["group"], b["parent"], b.get("attach")))
    print("  head %s tail %s len %.3f thick %.3f" % (
        ["%.3f" % v for v in b["head"]], ["%.3f" % v for v in b["tail"]],
        b["length"], b["thickness"]))
    print("  nearest torso bone %s (%s end) at %.3f" % (tid, te, d))
    p = byid.get(b["parent"])
    if p:
        print("  parent bone %d group %s head %s tail %s len %.3f thick %.3f" % (
            p["id"], p["group"], ["%.3f" % v for v in p["head"]],
            ["%.3f" % v for v in p["tail"]], p["length"], p["thickness"]))
        print("  parent nearest point to my head: %s  dist %.3f" % (
            ["%.3f" % v for v in bb.closest_on_seg(b["head"], p["head"], p["tail"])],
            bb.point_seg(b["head"], p["head"], p["tail"])))
    kids = [k for k in res["members"] if k["parent"] == bid]
    print("  children: %s" % " ".join("%d(%s)" % (k["id"], k["group"]) for k in kids))
    print("  joints with this bone: %s" % " ".join(
        "%s%s" % (j["kind"], j["bones"]) for j in res["joints"] if bid in j["bones"]))
print()
print("arm-group bones near the torso:")
for b in res["members"]:
    if b["group"] != "upper":
        continue
    d, tid, te = near_torso(b)
    print("  %3d parent %s  head->torso %.3f  tail->torso %.3f  len %.3f" % (
        b["id"], b["parent"], bb.point_seg(b["head"], byid[tid]["head"], byid[tid]["tail"]),
        bb.point_seg(b["tail"], byid[tid]["head"], byid[tid]["tail"]), b["length"]))
