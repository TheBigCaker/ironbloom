import struct
raw = "abcd"
n = 1
q = struct.unpack("<i", raw)[0]
print(n + 1)
print(q)
