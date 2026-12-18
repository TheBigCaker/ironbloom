import struct
import sys
p = sys.argv[1]
raw = open(p, "rb").read()
n = struct.unpack("<i", raw[:4])[0]
print("n is", n)
print("sum", n + 1)
