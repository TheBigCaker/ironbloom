#!/usr/bin/env python3
"""Count the dumped frame's per-bone membership from the artifact itself.

    python3 .scratch/verify_bones.py FRAME.bin

Reads the .bin point cloud and its .bone.bin sidecar, recounts points per bone
member and prints the named groups, the members with no points, and any member
of the declared frame that never appears.
"""
import array
import json
import struct
import sys
from collections import Counter

path = sys.argv[1]
raw = open(path, "rb").read()
n = struct.unpack("<i", raw[:4])[0]
side = array.array("i")
side.frombytes(open(path.replace(".bin", ".bone.bin"), "rb").read())
assert len(side) == n, (len(side), n)
meta = json.load(open(path.replace(".bin", ".json")))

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
