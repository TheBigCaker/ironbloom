import struct
raw = "abcd"
q = struct.unpack("<i", raw)
print(q)
