#!/usr/bin/env python3
"""Render a slice of the Ironbloom cloud through the current wash engine.

    python3 .scratch/cloud_render.py OUT.png [WxH] [--radius-scale S]
                                       [--keep N] [--taps N]

`--keep N` renders only the first N points (the cloud is written in kind
order: 17,061 bone points first, then organ, lymph, muscle). `--radius-scale`
multiplies every point radius, the knob that sets how much the blobs overlap.
"""
import array
import ctypes
import json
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


def write_png(path, w, h, rgb):
    rows = bytearray()
    for y in range(h):
        rows.append(0)
        rows += rgb[y * w * 3:(y + 1) * w * 3]

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data +
                struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 6))
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def main():
    out = sys.argv[1]
    w, h = (int(v) for v in (sys.argv[2] if len(sys.argv) > 2 else "1920x1080").split("x"))
    scale, keep, taps = 1.0, 0, 10
    a = sys.argv[3:]
    i = 0
    while i < len(a):
        if a[i] == "--radius-scale":
            scale = float(a[i + 1]); i += 2
        elif a[i] == "--keep":
            keep = int(a[i + 1]); i += 2
        elif a[i] == "--taps":
            taps = int(a[i + 1]); i += 2
        else:
            raise SystemExit("bad arg " + a[i])

    n, xyz, rgb, rad = load_cloud("/tmp/ib-cloud.bin")
    if keep:
        n = keep
        xyz, rgb, rad = xyz[:n * 3], rgb[:n * 3], rad[:n]
    if scale != 1.0:
        rad = array.array("f", (r * scale for r in rad))

    meta = json.load(open("/tmp/ib-cloud.json"))
    cp, ct, fov = meta["cam_pos"], meta["cam_target"], meta["fov_deg"]

    lib = ctypes.CDLL("artifacts/hnsw-ge-live/src/native/build/libhnswge_wave.so")
    fn = lib.hnswge_wash_points_cam
    fn.restype = I
    fn.argtypes = [ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I,
                   ctypes.POINTER(F), ctypes.POINTER(F), F, I, F, F,
                   I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L),
                   ctypes.POINTER(D)]
    cf = (F * len(xyz))(*xyz)
    cr = (F * len(rgb))(*rgb)
    crad = (F * len(rad))(*rad)
    cpp = (F * 3)(*cp)
    ctt = (F * 3)(*ct)
    out_buf = (U * (w * h * 3))()
    st = (L * 6)()
    ms = (D * 2)()
    best = None
    for _ in range(3):
        rc = fn(cf, cr, crad, n, cpp, ctt, fov, taps, 0.8, -1.0,
                w, h, w, h, out_buf, st, ms)
        assert rc == 0, rc
        if best is None or ms[0] < best[0]:
            best = (ms[0], ms[1])
    write_png(out, w, h, bytes(out_buf))
    print("%s  %dx%d  points %d  keep %d  radius x%.2f  taps %d  splats %d  "
          "lit px %d  render %.1f ms  recon %.1f ms"
          % (out, w, h, len(rad) if keep == 0 else keep, keep, scale, taps,
             st[2], st[3], best[0], best[1]))


if __name__ == "__main__":
    main()
