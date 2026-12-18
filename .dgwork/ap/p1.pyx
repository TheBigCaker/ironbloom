import sys
import struct
import json
p = sys.argv[1]
print("A")
raw = open(p, "rb").read()
print("B", len(raw))
n = struct.unpack("<i", raw[:4])[0]
print("C", n)
side = open(p[:-4] + ".bone.bin", "rb").read()
print("D", len(side))
meta = json.load(open(p[:-4] + ".json"))
print("E")
