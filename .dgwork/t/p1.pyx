import struct
import sys

raw = open("/tmp/ib-frame.bin", "rb").read()
n = struct.unpack("<i", raw[:4])[0]
print(n)
print(len(raw))
