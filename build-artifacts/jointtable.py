#!/usr/bin/env python3
"""The typed joint table, and whether the shape read depends on part size."""
import json
import sys

res = json.load(open("/tmp/up/ib/frame.bones.json"))
byid = {b["id"]: b for b in res["members"]}
for j in res["joints"]:
    p = j.get("part") or {}
    print("%-5s %-8s n=%-4s along=%-6s %-26s %s"
          % (j["type"], (j.get("part_shape") or "-"), p.get("points", "-"),
             ("%.2f" % j["along"]) if j.get("along") is not None else "-",
             " ".join("%d:%s" % (b, byid[b]["group"]) for b in j["bones"][:4]),
             "from %s p%s" % (p.get("from", "-"), p.get("id", "-"))))

# does the read depend on how many points a part has?
print()
for lo, hi in ((0, 8), (9, 20), (21, 50), (51, 2000)):
    t = [j["type"] for j in res["joints"] if lo <= ((j.get("part") or {}).get("points") or 0) <= hi]
    if t:
        print("parts of %d..%d points: %d joints  %s" % (lo, hi, len(t),
              " ".join("%s %d" % (k, t.count(k)) for k in ("pivot", "hinge", "ball"))))
print()
for j in res["joints"]:
    gs = {byid[b]["group"] for b in j["bones"]}
    if gs & {"thigh", "shin", "knee"}:
        p = j.get("part") or {}
        print("leg joint %s bones %s part %s/%s along %s axis %s"
              % (j["type"], j["bones"], p.get("from"), p.get("points"),
                 j.get("along"), j.get("axis")))
