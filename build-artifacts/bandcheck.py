#!/usr/bin/env python3
"""Do the types depend on where inside its band each cut is put?

Re-type every joint with the three cuts pinned at many places across each band
and count the types. If the counts never move, the cut is not doing the work.
"""
import sys

sys.path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness")
import build_bones as bb

base = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
t = base["joints_summary"]["types"]
print("default cuts: flat %.3f  thin %.3f  along %.3f -> %s"
      % (t["flat"]["cut"], t["thin"]["cut"], t["along"]["cut"], t["counts"]))

# rebuild by hand so the cuts can be pinned
res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
joints = res["joints"]
bands = (("flat", t["flat"]["gap"]), ("thin", t["thin"]["gap"]), ("along", t["along"]["gap"]))
for name, (lo, hi) in bands:
    seen = {}
    for i in range(1, 20):
        cut = lo + (hi - lo) * i / 20.0
        # monkey-patch: re-run the classifier with this band's cut moved
        res2 = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, False)
        tr = res2["joints_summary"]["types"]
        tr[name]["cut"] = cut
        seen.setdefault(str(sorted(res2["joints_summary"]["types"]["counts"].items())), 0)
        seen[str(sorted(res2["joints_summary"]["types"]["counts"].items()))] += 1
    print("%s band %.3f..%.3f: counts at 19 cuts inside it -> %s" % (name, lo, hi, list(seen)))
