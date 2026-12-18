#!/usr/bin/env python3
"""Raw mesh boxes and joints for the two arms and the bones around them."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
n, pts = bb.read_cloud("/tmp/up/ib/frame.bin")
ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n)
bags = {}
for i in range(n):
    if ids[i] > 0:
        bags.setdefault(ids[i], []).append(pts[i])

for b in res["members"]:
    if b["group"] not in ("upper", "fore", "hand"):
        continue
    p = bags[b["id"]]
    lo = [min(q[k] for q in p) for k in range(3)]
    hi = [max(q[k] for q in p) for k in range(3)]
    print("bone %3d %-5s  box %s .. %s  n=%d  thick %.4f" %
          (b["id"], b["group"], ["%.2f" % v for v in lo], ["%.2f" % v for v in hi],
           len(p), b["thickness"]))
    print("        centroid %s  segment now %s .. %s" %
          (["%.2f" % v for v in b["centroid"]],
           ["%.2f" % v for v in b["head"]], ["%.2f" % v for v in b["tail"]]))
    js = [j for j in res["joints"] if b["id"] in j["bones"]]
    for j in js:
        others = " ".join("%d(%s)" % (o, byid[o]["group"]) for o in j["bones"] if o != b["id"])
        print("        %s joint at %s  with %s" % (j.get("kind"),
              ["%.3f" % v for v in j["at"]], others))
    if not js:
        print("        no joint")
