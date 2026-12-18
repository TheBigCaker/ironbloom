#!/usr/bin/env python3
"""Count the dumped frame's per-bone membership from the artifact itself.

    python3 verify_bones.py FRAME.bin

Reads the .bin point cloud and its .bone.bin sidecar, recounts points per bone
member straight out of the sidecar — not from the dump's own JSON — and prints
the named groups, the members with no points, and any member of the declared
frame that never appears. The .json sidecar (written next to the .bin by
dump_endoframe.mjs) supplies the declared member count and the group names; the
per-member point totals printed at the end are the ones the dump recorded, so a
mismatch between the recount and the dump is visible rather than hidden.

    python3 tools/skeleton-harness/verify_bones.py /tmp/ib-frame.bin
"""
import argparse
import array
import json
import os
import struct
import sys
from collections import Counter


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("frame", help="the dumped point cloud (.bin)")
    args = ap.parse_args()

    path = args.frame
    stem = path[:-4] if path.endswith(".bin") else path
    side_path, meta_path = stem + ".bone.bin", stem + ".json"
    for p in (path, side_path, meta_path):
        if not os.path.exists(p):
            sys.exit("verify_bones: missing %s (run dump_endoframe.mjs first)" % p)

    raw = open(path, "rb").read()
    n = struct.unpack("<i", raw[:4])[0]
    assert len(raw) == 4 + n * 28, (len(raw), 4 + n * 28)
    side = array.array("i")
    side.frombytes(open(side_path, "rb").read())
    assert len(side) == n, (len(side), n)
    meta = json.load(open(meta_path))

    per = Counter(side)
    declared = meta["bones_declared"]
    present = sorted(b for b in per if b > 0)
    empty = [b for b in range(1, declared + 1) if per.get(b, 0) == 0]
    extra = [b for b in present if b > declared]

    print("points in .bin      %d" % n)
    print("sidecar length      %d" % len(side))
    print("declared members    %d" % declared)
    print("members in .bin     %d  (ids %d..%d)" % (len(present), present[0], present[-1]))
    print("members with 0 pts  %s" % (empty or "none"))
    print("ids above declared  %s" % (extra or "none"))
    print("bone points         %d" % sum(v for k, v in per.items() if k > 0))
    print("non-bone points     %d (frame hardware, id 0)" % per.get(0, 0))
    print("sum check           %d == %d" % (sum(per.values()), n))

    mismatch = [m["bone"] for m in meta["members"] if m["points"] != per.get(m["bone"], 0)]
    print("dump vs sidecar     %s" % ("agrees on all %d members" % declared
                                      if not mismatch else "MISMATCH on %s" % mismatch))
    print()
    by_parent = {}
    for m in meta["members"]:
        by_parent.setdefault(m["parent"] or "(missing)", []).append(m)
    print("%-10s %5s  %s" % ("group", "bones", "points"))
    for g, ms in sorted(by_parent.items()):
        print("%-10s %5d  %6d" % (g, len(ms), sum(m["points"] for m in ms)))
    print()
    for m in meta["members"]:
        print("%3d  %-10s %-8s %5d pts%s" % (m["bone"], m["parent"] or "-", m["material"] or "-",
                                             m["points"], "  <-- NO POINTS" if m["points"] == 0 else ""))
    return 1 if (mismatch or extra) else 0


if __name__ == "__main__":
    sys.exit(main())
