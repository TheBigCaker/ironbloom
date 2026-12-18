import struct
raw = "abcd"
x = struct.unpack("<i", raw[:4])[0]
print(x + 1)
