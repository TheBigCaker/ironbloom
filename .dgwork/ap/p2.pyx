import struct
raw = "abcd"
n = struct.unpack("<i", raw[:4])[0]
print(n + 1)
