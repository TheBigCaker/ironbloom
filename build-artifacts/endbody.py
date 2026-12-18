#!/usr/bin/env python3
"""How many bone ends sit inside another bone's body (within its own thickness of
its segment)? That is the joint the end-to-end rule cannot see: the arm meets the
chest's side, not its end."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    bones = res["members"]
    pairs = []
    for b in bones:
        for e in ("head", "tail"):
            for o in bones:
                if o["id"] == b["id"]:
                    continue
                d = bb.point_seg(b[e], o["head"], o["tail"])
                if d <= max(o["thickness"], 0.005):
                    pairs.append((b["id"], b["group"], e, o["id"], o["group"], d, o["thickness"]))
    print("== %s: %d end-in-body pairs" % (tag, len(pairs)))
    for p in pairs[:25]:
        print("  %3d %-6s %s inside %3d %-6s at %.3f (its thickness %.3f)" % p)
    # the limb pairs we care about
    want = (("upper", "torso"), ("hand", "fore"), ("foot", "shin"),
            ("thigh", "pelvis"), ("head", "neck"), ("neck", "torso"), ("pelvis", "torso"))
    for cg, pg in want:
        k = [p for p in pairs if p[1] == cg and p[4] == pg]
        print("  %-6s -> %-6s  %d end-in-body pairs" % (cg, pg, len(k)))
