import array
side = array.array("i")
side.frombytes(open("/tmp/ib-frame.bone.bin", "rb").read())
print(len(side))
print(side[0])
