import struct
raw = "abcd"
q = struct.unpack("<i", raw)[0]
r = [3][0]
print(r + 1)
print(q)
