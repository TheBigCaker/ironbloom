import argparse
import array
import json
import os
import struct
import sys
from collections import Counter

ap = argparse.ArgumentParser()
ap.add_argument("frame")
args = ap.parse_args()
print("S1")
path = args.frame
stem = path[:-4] if path.endswith(".bin") else path
side_path, meta_path = stem + ".bone.bin", stem + ".json"
print("S2", path)
for p in (path, side_path, meta_path):
    if not os.path.exists(p):
        sys.exit("missing %s" % p)
print("S3")
raw = open(path, "rb").read()
n = struct.unpack("<i", raw[:4])[0]
print("S4", n, len(raw))
side = array.array("i")
side.frombytes(open(side_path, "rb").read())
print("S5", len(side))
meta = json.load(open(meta_path))
print("S6")
per = Counter(side)
print("S7", per.get(1, 0))
print("S8", meta["bones_declared"])
