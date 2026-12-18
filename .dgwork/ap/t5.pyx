import struct
raw = "abcd"
n = struct.unpack("<i", raw)[0]
print(n + 1)
