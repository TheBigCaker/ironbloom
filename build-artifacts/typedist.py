#!/usr/bin/env python3
"""Where each joint type sits: type against the groups of the bones that meet."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

for tag, cloud in (("jupiter", "/tmp/up/ib/frame.bin"), ("susanoo", "/tmp/up/ib/both.side1.bin")):
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, False)
    byid = {b["id"]: b for b in res["members"]}
    print("== %s" % tag)
    for t in ("pivot", "hinge", "ball"):
        js = [j for j in res["joints"] if j.get("type") == t]
        bucket = {}
        for j in js:
            gs = sorted(set(byid[i]["group"] for i in j["bones"]))
            k = "-".join(gs)
            bucket[k] = bucket.get(k, 0) + 1
        print("  %s %d: %s" % (t, len(js), "  ".join(
            "%s %d" % (k, v) for k, v in sorted(bucket.items(), key=lambda x: -x[1]))))
