#!/usr/bin/env python3
"""Put two rendered frames side by side at one scale, cropped to what they draw.

    python3 compare_frames.py LEFT.png RIGHT.png OUT.png
                             [--rect x0,y0,x1,y1] [--gap 8] [--threshold N]

Two dumps that share a camera (dump_endoframe.mjs --both, or --cam) already draw
at one distance and one pixel scale, but each pose covers a different part of
the frame: the wider stance reaches further left and lower than the narrower one.
This finds each image's content box — the pixels more than N/765 off the
background colour, which is read from the pixel at 0,0 — takes the union of the
two boxes, crops both to that one rectangle and writes them side by side with
`--gap` background pixels between them.

One crop rectangle for both halves is the point: cropping each image to its own
box would put a wider pose and a narrower pose in the same sized picture, which
is a rescale, and the comparison would silently be about nothing. Nothing here
is resampled either — every pixel written is a pixel of one of the inputs at
1:1. The rectangle is printed in `--rect` form, so a later run can pin it.

`--rect x0,y0,x1,y1` skips the search and uses that rectangle, inclusive of x1
and y1. `--threshold` is the per-channel byte difference that counts as content
(default 6, the cut the README's coverage numbers use).

No image library is needed: the PNG reader handles all five row filters and the
writer emits filter 0. It reads 8-bit RGB and RGBA.
"""
import struct
import sys
import zlib


def read_png(path):
    raw = open(path, 'rb').read()
    if raw[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit(path + ': not a PNG')
    i, w, h, ct, idat = 8, None, None, None, bytearray()
    while i < len(raw):
        ln = struct.unpack('>I', raw[i:i + 4])[0]
        tag, data = raw[i + 4:i + 8], raw[i + 8:i + 8 + ln]
        i += 12 + ln
        if tag == b'IHDR':
            w, h, bd, ct, comp, filt, inter = struct.unpack('>IIBBBBB', data[:13])
            if bd != 8 or ct not in (2, 6) or inter != 0:
                raise SystemExit('%s: need 8-bit RGB or RGBA, non-interlaced (depth %d, '
                                 'colour type %d, interlace %d)' % (path, bd, ct, inter))
        elif tag == b'IDAT':
            idat += data
        elif tag == b'IEND':
            break
    bpp = 3 if ct == 2 else 4
    buf = zlib.decompress(bytes(idat))
    stride = w * bpp
    if len(buf) != h * (stride + 1):
        raise SystemExit('%s: %d bytes of image data, expected %d'
                         % (path, len(buf), h * (stride + 1)))
    out = bytearray(h * stride)
    prev = bytearray(stride)
    pos = 0
    for y in range(h):
        f = buf[pos]
        line = bytearray(buf[pos + 1:pos + 1 + stride])
        pos += stride + 1
        if f == 1:                                  # Sub
            for x in range(bpp, stride):
                line[x] = (line[x] + line[x - bpp]) & 255
        elif f == 2:                                # Up
            for x in range(stride):
                line[x] = (line[x] + prev[x]) & 255
        elif f == 3:                                # Average
            for x in range(stride):
                a = line[x - bpp] if x >= bpp else 0
                line[x] = (line[x] + ((a + prev[x]) >> 1)) & 255
        elif f == 4:                                # Paeth
            for x in range(stride):
                a = line[x - bpp] if x >= bpp else 0
                b = prev[x]
                c = prev[x - bpp] if x >= bpp else 0
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 255
        elif f != 0:
            raise SystemExit('%s: bad row filter %d on row %d' % (path, f, y))
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return w, h, bpp, out


def write_png(path, w, h, rows):
    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF))

    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(bytes(rows), 6))
    png += chunk(b'IEND', b'')
    open(path, 'wb').write(png)


def content_box(w, h, bpp, buf, bg, thresh):
    """Inclusive bounds of the pixels more than `thresh` off `bg` on any channel.

    Rows are screened without a per-pixel loop. A row is split into its three
    channels by stride (`row[0::bpp]`, `row[1::bpp]`, `row[2::bpp]`), each channel
    is translated through its own 256-entry table (1 where that byte is off the
    background on that channel, 0 where it is not), and the three translated
    channels are OR-ed as integers — one byte per pixel, bit 0 of a byte set when
    that pixel differs. A row of pure background is then a zero integer, and the
    lowest and highest set bit of a non-zero one give the first and last
    differing pixel. Splitting the channels first is what keeps a green byte from
    being judged against the red background.
    """
    tables = []
    for c in range(3):
        tables.append(bytes(1 if abs(v - bg[c]) > thresh else 0 for v in range(256)))
    x0, y0, x1, y1 = w, h, -1, -1
    stride = w * bpp
    for y in range(h):
        row = buf[y * stride:(y + 1) * stride]
        m = 0
        for c in range(3):
            m |= int.from_bytes(row[c::bpp].translate(tables[c]), 'little')
        if not m:
            continue
        first = ((m & -m).bit_length() - 1) >> 3
        last = (m.bit_length() - 1) >> 3
        if y < y0:
            y0 = y
        y1 = y
        if first < x0:
            x0 = first
        if last > x1:
            x1 = last
    if x1 < 0:
        raise SystemExit('nothing off the background colour within %d/765 in the picture' % thresh)
    return x0, y0, x1, y1


def crop_row(w, bpp, buf, y, x0, x1):
    o = (y * w + x0) * bpp
    row = buf[o:o + (x1 - x0) * bpp]
    if bpp == 4:                                    # drop alpha, keep r g b
        return bytes(row[k:k + 3] for k in range(0, len(row), 4))
    return bytes(row)


def main():
    args = sys.argv[1:]
    if len(args) < 3:
        sys.exit(__doc__.strip())
    left, right, out = args[0], args[1], args[2]
    rect, gap, thresh = None, 8, 6
    i = 3
    while i < len(args):
        if args[i] == '--rect':
            rect = [int(v) for v in args[i + 1].split(',')]
            if len(rect) != 4:
                raise SystemExit('--rect wants x0,y0,x1,y1')
            i += 2
        elif args[i] == '--gap':
            gap = int(args[i + 1]); i += 2
        elif args[i] == '--threshold':
            thresh = int(args[i + 1]); i += 2
        else:
            raise SystemExit('bad arg ' + args[i])

    imgs = []
    for p in (left, right):
        w, h, bpp, buf = read_png(p)
        imgs.append((p, w, h, bpp, buf))
    if imgs[0][1:3] != imgs[1][1:3]:
        raise SystemExit('%s is %dx%d but %s is %dx%d: two frames of different sizes '
                         'cannot share one crop'
                         % (imgs[0][0], imgs[0][1], imgs[0][2],
                            imgs[1][0], imgs[1][1], imgs[1][2]))

    boxes = []
    for p, w, h, bpp, buf in imgs:
        if rect is not None:
            boxes.append((rect[0], rect[1], rect[2], rect[3]))
            continue
        bg = tuple(buf[0:3])
        box = content_box(w, h, bpp, buf, bg, thresh)
        boxes.append(box)
        print('%-40s content box %d..%d x %d..%d  (%dx%d px)'
              % (p, box[0], box[2], box[1], box[3],
                 box[2] - box[0] + 1, box[3] - box[1] + 1))
    x0 = min(b[0] for b in boxes)
    y0 = min(b[1] for b in boxes)
    x1 = max(b[2] for b in boxes)
    y1 = max(b[3] for b in boxes)
    w, h = imgs[0][1], imgs[0][2]
    if x0 < 0 or y0 < 0 or x1 >= w or y1 >= h or x0 > x1 or y0 > y1:
        raise SystemExit('rect %d,%d..%d,%d is outside the %dx%d frame'
                         % (x0, y0, x1, y1, w, h))
    cw, ch = x1 - x0 + 1, y1 - y0 + 1
    print('shared rect %d,%d..%d,%d  (%dx%d)  --rect %d,%d,%d,%d'
          % (x0, y0, x1, y1, cw, ch, x0, y0, x1, y1))

    bg = bytes(imgs[0][4][0:3])
    rows = bytearray()
    for y in range(y0, y1 + 1):
        rows += b'\x00'
        rows += crop_row(imgs[0][1], imgs[0][3], imgs[0][4], y, x0, x1 + 1)
        rows += bg * gap
        rows += crop_row(imgs[1][1], imgs[1][3], imgs[1][4], y, x0, x1 + 1)
    ow = 2 * cw + gap
    write_png(out, ow, ch, rows)
    print('%-40s %dx%d  (two %dx%d crops, %d px gap)'
          % (out, ow, ch, cw, ch, gap))
    return 0


if __name__ == '__main__':
    sys.exit(main())
