import struct
import sys
p = sys.argv[1]
raw = open(p, "rb").read()
print("len", len(raw))
q = raw[:4]
print("qlen", len(q), q[0], q[1], q[2], q[3])
d = struct.unpack("<i", q)[0]
print("d", d)
