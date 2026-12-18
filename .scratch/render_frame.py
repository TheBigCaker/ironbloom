#!/usr/bin/env python3
"""Render the same cloud frame from two wash libs and write PNGs to compare.

    python3 .scratch/render_frame.py OUTDIR BEFORE.so AFTER.so [WxH]

Writes before.png, after.png and diff.png (channel delta amplified x64), all
downscaled 2x for reading, and prints the delta statistics.
"""
import array
import ctypes
import json
import os
import struct
import sys
import zlib

F = ctypes.c_float
I = ctypes.c_int
U = ctypes.c_ubyte
L = ctypes.c_long
D = ctypes.c_double


def load_cloud(path):
    raw = open(path, "rb").read()
    n = struct.unpack("<i", raw[:4])[0]
    xyz = array.array("f"); xyz.frombytes(raw[4:4 + n * 12])
    rgb = array.array("f"); rgb.frombytes(raw[4 + n * 12:4 + n * 24])
    rad = array.array("f"); rad.frombytes(raw[4 + n * 24:4 + n * 36])
    return n, xyz, rgb, rad


def bind(path):
    lib = ctypes.CDLL(path)
    fn = lib.hnswge_wash_points_cam
    fn.restype = I
    fn.argtypes = [ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I,
                   ctypes.POINTER(F), ctypes.POINTER(F), F, I, F, F,
                   I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L),
                   ctypes.POINTER(D)]
    return fn


def render(fn, cloud, cam, w, h, taps=10):
    n, xyz, rgb, rad = cloud
    cf = (F * len(xyz))(*xyz)
    cr = (F * len(rgb))(*rgb)
    crad = (F * len(rad))(*rad)
    cp = (F * 3)(*cam[0])
    ct = (F * 3)(*cam[1])
    out = (U * (w * h * 3))()
    st = (L * 6)()
    ms = (D * 2)()
    rc = fn(cf, cr, crad, n, cp, ct, cam[2], taps, 0.8, -1.0, w, h, w, h,
            out, st, ms)
    assert rc == 0, rc
    return out, list(ms)


def write_png(path, w, h, rgb):
    """RGB bytes -> PNG, downscaled 2x by box filter."""
    ow, oh = w // 2, h // 2
    rows = bytearray()
    step = w * 3
    for y in range(oh):
        base = y * 2 * w * 3
        rows.append(0)
        for x in range(ow):
            i = base + x * 6
            j = i + step
            for c in range(3):
                v = (rgb[i + c] + rgb[i + 3 + c] + rgb[j + c] + rgb[j + 3 + c]) >> 2
                rows.append(v)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data +
                struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", ow, oh, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 6))
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def write_diff_png(path, w, h, before, after, gain=64):
    ow, oh = w // 2, h // 2
    rows = bytearray()
    for y in range(oh):
        rows.append(0)
        for x in range(ow):
            i = (y * 2 * w + x * 2) * 3
            d = max(abs(before[i] - after[i]),
                    abs(before[i + 1] - after[i + 1]),
                    abs(before[i + 2] - after[i + 2]))
            v = min(255, d * gain)
            rows += bytes((v, v, v))

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data +
                struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", ow, oh, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 6))
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def main():
    outdir, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
    w, h = (int(v) for v in (sys.argv[4] if len(sys.argv) > 4 else "3840x2160").split("x"))
    os.makedirs(outdir, exist_ok=True)
    cloud = load_cloud("/tmp/ib-cloud.bin")
    meta = json.load(open("/tmp/ib-cloud.json"))
    cam = (meta["cam_pos"], meta["cam_target"], meta["fov_deg"])
    fa, fb = bind(a), bind(b)
    oa, msa = render(fa, cloud, cam, w, h)
    ob, msb = render(fb, cloud, cam, w, h)
    ba, bb = bytes(oa), bytes(ob)
    d = [abs(x - y) for x, y in zip(ba, bb)]
    n_diff = sum(1 for v in d if v)
    print("%dx%d render before %.1f ms  after %.1f ms  (recon %.1f / %.1f)"
          % (w, h, msa[0], msb[0], msa[1], msb[1]))
    print("channels differing: %d of %d (%.6f%%), max %d, mean %.6f"
          % (n_diff, len(d), 100.0 * n_diff / len(d), max(d), sum(d) / float(len(d))))
    write_png(os.path.join(outdir, "before.png"), w, h, ba)
    write_png(os.path.join(outdir, "after.png"), w, h, bb)
    write_diff_png(os.path.join(outdir, "diff.png"), w, h, ba, bb)
    print("wrote", outdir)


if __name__ == "__main__":
    sys.exit(main())
