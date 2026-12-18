import struct
raw = "abcd"
x = struct.unpack("<i", raw)[0]
print(x + 1)
