#!/usr/bin/env python3
"""Render a dumped point frame through hnswge_wash_points_cam.

    python3 .scratch/frame_render.py FRAME.bin OUT.png WxH [--taps N]
                                      [--energy E] [--absorb A] [--repeats K]
                                      [--internal WxH]

Prints splats (what the bridge kept), lit pixels, render ms and reconstruct ms,
each the minimum of K interleaved passes. The camera and fov come from the dump.
--internal renders the field at that size and reconstructs to WxH (fb_resolve_scaled).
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


def load(path):
    raw = open(path, "rb").read()
    n = struct.unpack("<i", raw[:4])[0]
    xyz = array.array("f"); xyz.frombytes(raw[4:4 + n * 12])
    rgb = array.array("f"); rgb.frombytes(raw[4 + n * 12:4 + n * 24])
    rad = array.array("f"); rad.frombytes(raw[4 + n * 24:4 + n * 28])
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
    binpath, out, wh = sys.argv[1], sys.argv[2], sys.argv[3]
    w, h = (int(v) for v in wh.split("x"))
    taps, energy, absorb, repeats = 10, 0.8, -1.0, 3
    iw, ih = None, None
    a = sys.argv[4:]
    i = 0
    while i < len(a):
        if a[i] == "--taps": taps = int(a[i + 1]); i += 2
        elif a[i] == "--energy": energy = float(a[i + 1]); i += 2
        elif a[i] == "--absorb": absorb = float(a[i + 1]); i += 2
        elif a[i] == "--repeats": repeats = int(a[i + 1]); i += 2
        elif a[i] == "--internal": iw, ih = (int(v) for v in a[i + 1].split("x")); i += 2
        else: raise SystemExit("bad arg " + a[i])

    if iw is None:
        iw, ih = w, h
    n, xyz, rgb, rad = load(binpath)
    meta = json.load(open(binpath.replace(".bin", ".json")))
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
    for _ in range(repeats):
        rc = fn(cf, cr, crad, n, cpp, ctt, fov, taps, energy, absorb,
                iw, ih, w, h, out_buf, st, ms)
        assert rc == 0, rc
        if best is None or ms[0] < best[0]:
            best = (ms[0], ms[1], int(st[2]), int(st[3]))
    write_png(out, w, h, bytes(out_buf))
    print("%s  %dx%d from %dx%d  points %d  taps %d  splats %d  lit px %d  render %.1f ms  recon %.1f ms  total %.1f ms"
          % (out, w, h, iw, ih, n, taps, best[2], best[3], best[0], best[1], best[0] + best[1]))


if __name__ == "__main__":
    main()
