# throwaway: python .scratch/crop.py IN.png OUT.png x0 x1 y0 y1 scale
import zlib, struct, sys

def read_png(p):
    raw = open(p, 'rb').read()
    i = 8; w = h = None; idat = b''
    while i < len(raw):
        ln = struct.unpack('>I', raw[i:i+4])[0]
        tag = raw[i+4:i+8]; data = raw[i+8:i+8+ln]; i += 12 + ln
        if tag == b'IHDR': w, h = struct.unpack('>II', data[:8])
        elif tag == b'IDAT': idat += data
    return w, h, zlib.decompress(idat)

def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)

src, dst = sys.argv[1], sys.argv[2]
x0, x1, y0, y1, s = (int(v) for v in sys.argv[3:8])
w, h, buf = read_png(src)
stride = w * 3 + 1
rows = bytearray()
for y in range(y0, y1):
    line = bytearray()
    for x in range(x0, x1):
        line += buf[y * stride + 1 + x * 3: y * stride + 1 + x * 3 + 3] * s
    for _ in range(s):
        rows += b'\x00' + bytes(line)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', (x1 - x0) * s, (y1 - y0) * s, 8, 2, 0, 0, 0))
png += chunk(b'IDAT', zlib.compress(bytes(rows), 6)) + chunk(b'IEND', b'')
open(dst, 'wb').write(png)
print(dst, (x1 - x0) * s, (y1 - y0) * s)
