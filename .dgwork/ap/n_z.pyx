import struct
raw = "abcd"
z = struct.unpack("<i", raw)[0]
print(z + 1)
