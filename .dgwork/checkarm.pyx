#!/usr/bin/env python3
"""What the rebuilt segments do at the two shoulders."""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
byid = {b["id"]: b for b in res["members"]}
jof = {}
for j in res["joints"]:
    for i in j["bones"]:
        for k in j["bones"]:
            if i != k:
                jof.setdefault((i, k), j["at"])
for bid in (87, 117):
    b = byid[bid]
    par = byid[b["parent"]]
    print("bone %d %s: attach %s  socket_gap %s" % (bid, b["group"], b["attach"], b.get("socket_gap")))
    print("   segment %s .. %s  length %.3f  stray %.2fx" %
          (["%.3f" % v for v in b["head"]], ["%.3f" % v for v in b["tail"]], b["length"], b["stray_ratio"]))
    print("   parent %d %s  joint with parent: %s" %
          (par["id"], par["group"], jof.get((bid, par["id"]))))
    for ch in res["members"]:
        if ch["parent"] == bid:
            print("   child %d %s at joint %s" % (ch["id"], ch["group"], jof.get((bid, ch["id"]))))
print()
gaps = sorted(b["socket_gap"] for b in res["members"] if b.get("socket_gap"))
print("socket gaps: %d bones  p50 %.3f  p90 %.3f  max %.3f" %
      (len(gaps), gaps[len(gaps)//2], gaps[int(len(gaps)*0.9)], gaps[-1]))
