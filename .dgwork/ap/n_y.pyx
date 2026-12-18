import struct
raw = "abcd"
y = struct.unpack("<i", raw)[0]
print(y + 1)
