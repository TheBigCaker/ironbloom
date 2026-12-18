#!/usr/bin/env python3
"""Render a dumped point frame through hnswge_wash_points_cam.

    python3 render_frame.py FRAME.bin OUT.png WxH [--internal WxH] [--taps N]
                            [--energy E] [--absorb A] [--radius K]
                            [--repeats K] [--bone-only] [--crop [--crop-margin N]]
                            [--crop-box X0,Y0,X1,Y1] [--lib PATH]

Prints splats (what the bridge kept), lit pixels, render ms and reconstruct ms,
each taken as the minimum-of-repeats pass (this machine swings, so keep the
repeats interleaved with whatever it is compared against). The camera and fov
come from the .json sidecar written by dump_endoframe.mjs.

--internal renders the field at that size and reconstructs to WxH, which is the
bridge's existing fb_resolve_scaled path (in_w/in_h != out_w/out_h): a 4K output
that costs 1080p of fill.

--bone-only drops every point whose .bone.bin sidecar id is 0 — the frame
hardware that is not one of the 206 bone members. That hardware is 50,004 of the
frame's 61,332 triangles (81.5%), so this draws the 206 bones, not the whole
endoframe. It reports what it filtered.

--crop-box cuts the output to that pixel box of the rendered image, for a
close-up of one part of the frame; --crop instead cuts to the content box.

--radius K multiplies every splat's radius before the bridge sees it (default
1.0, the radii the dump wrote). One splat sized by its triangle's *area* cannot
cover a long thin triangle, so a surface drawn that way reads as a bead chain;
K > 1 closes those gaps at the cost of spilling past the silhouette. Measured
values are in README.md under "How solid the bones read".

The library is src/native/build/libhnswge_wave.so under this repo; override with
--lib or build it with `make -f src/native/Makefile`.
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

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DEFAULT_LIB = os.path.join(REPO, "src", "native", "build", "libhnswge_wave.so")


def load(path):
    raw = open(path, "rb").read()
    n = struct.unpack("<i", raw[:4])[0]
    assert len(raw) == 4 + n * 28, (len(raw), 4 + n * 28)
    xyz = array.array("f"); xyz.frombytes(raw[4:4 + n * 12])
    rgb = array.array("f"); rgb.frombytes(raw[4 + n * 12:4 + n * 24])
    rad = array.array("f"); rad.frombytes(raw[4 + n * 24:4 + n * 28])
    return n, xyz, rgb, rad


def load_bone_ids(path):
    side = path[:-4] + ".bone.bin" if path.endswith(".bin") else path + ".bone.bin"
    ids = array.array("i")
    ids.frombytes(open(side, "rb").read())
    return ids


def keep_bones(n, xyz, rgb, rad, ids):
    """Rebuild the cloud with only the points a bone member emitted (id > 0)."""
    assert len(ids) == n, (len(ids), n)
    k = sum(1 for v in ids if v > 0)
    ox = array.array("f", bytes(k * 12))
    orr = array.array("f", bytes(k * 12))
    orad = array.array("f", bytes(k * 4))
    j = 0
    for i in range(n):
        if ids[i] <= 0:
            continue
        ox[3 * j:3 * j + 3] = xyz[3 * i:3 * i + 3]
        orr[3 * j:3 * j + 3] = rgb[3 * i:3 * i + 3]
        orad[j] = rad[i]
        j += 1
    return k, ox, orr, orad, n - k


def content_box(w, h, buf, thresh=6):
    """Every pixel more than `thresh`/765 off the background colour at 0,0."""
    bg = buf[0:3]
    x0, y0, x1, y1 = w, h, -1, -1
    for y in range(h):
        row = y * w * 3
        for x in range(w):
            o = row + x * 3
            if (abs(buf[o] - bg[0]) + abs(buf[o + 1] - bg[1]) + abs(buf[o + 2] - bg[2])) > thresh:
                if x < x0: x0 = x
                if x > x1: x1 = x
                if y < y0: y0 = y
                if y > y1: y1 = y
    if x1 < 0:
        return 0, 0, w - 1, h - 1
    return x0, y0, x1, y1


def crop(w, h, buf, x0, y0, x1, y1):
    cw, ch = x1 - x0 + 1, y1 - y0 + 1
    out = bytearray(cw * ch * 3)
    for y in range(ch):
        src = ((y0 + y) * w + x0) * 3
        out[y * cw * 3:(y + 1) * cw * 3] = buf[src:src + cw * 3]
    return cw, ch, out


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
    if len(sys.argv) < 4:
        sys.exit(__doc__.strip())
    binpath, out, wh = sys.argv[1], sys.argv[2], sys.argv[3]
    w, h = (int(v) for v in wh.split("x"))
    taps, energy, absorb, repeats, bones_only, rscale = 10, 0.8, -1.0, 3, False, 1.0
    iw, ih, lib_path = None, None, DEFAULT_LIB
    do_crop, margin, box = False, 24, None
    a = sys.argv[4:]
    i = 0
    while i < len(a):
        if a[i] == "--taps": taps = int(a[i + 1]); i += 2
        elif a[i] == "--energy": energy = float(a[i + 1]); i += 2
        elif a[i] == "--absorb": absorb = float(a[i + 1]); i += 2
        elif a[i] == "--radius": rscale = float(a[i + 1]); i += 2
        elif a[i] == "--repeats": repeats = int(a[i + 1]); i += 2
        elif a[i] == "--internal": iw, ih = (int(v) for v in a[i + 1].split("x")); i += 2
        elif a[i] == "--bone-only": bones_only = True; i += 1
        elif a[i] == "--crop": do_crop = True; i += 1
        elif a[i] == "--crop-margin": margin = int(a[i + 1]); i += 2
        elif a[i] == "--crop-box":
            box = [int(v) for v in a[i + 1].replace("..", ",").split(",")]
            i += 2
        elif a[i] == "--lib": lib_path = a[i + 1]; i += 2
        else: raise SystemExit("bad arg " + a[i])

    if iw is None:
        iw, ih = w, h
    if not os.path.exists(lib_path):
        sys.exit("render_frame: no %s — run `make -f src/native/Makefile` or pass --lib" % lib_path)

    n, xyz, rgb, rad = load(binpath)
    stem = binpath[:-4] if binpath.endswith(".bin") else binpath
    meta = json.load(open(stem + ".json"))
    cp, ct, fov = meta["cam_pos"], meta["cam_target"], meta["fov_deg"]
    dropped = 0
    if bones_only:
        n, xyz, rgb, rad, dropped = keep_bones(n, xyz, rgb, rad, load_bone_ids(binpath))

    lib = ctypes.CDLL(lib_path)
    fn = lib.hnswge_wash_points_cam
    fn.restype = I
    fn.argtypes = [ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I,
                   ctypes.POINTER(F), ctypes.POINTER(F), F, I, F, F,
                   I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L),
                   ctypes.POINTER(D)]
    if rscale != 1.0:
        rad = array.array("f", [v * rscale for v in rad])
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
    ow, oh, obuf = w, h, bytes(out_buf)
    if box:
        x0, y0, x1, y1 = box
        x0, y0 = max(0, x0), max(0, y0)
        x1, y1 = min(w - 1, x1), min(h - 1, y1)
        ow, oh, obuf = crop(w, h, out_buf, x0, y0, x1, y1)
        print("crop box %d,%d..%d,%d -> %dx%d" % (x0, y0, x1, y1, ow, oh))
    elif do_crop:
        x0, y0, x1, y1 = content_box(w, h, out_buf)
        x0, y0 = max(0, x0 - margin), max(0, y0 - margin)
        x1, y1 = min(w - 1, x1 + margin), min(h - 1, y1 + margin)
        ow, oh, obuf = crop(w, h, out_buf, x0, y0, x1, y1)
        print("crop %d,%d..%d,%d -> %dx%d" % (x0, y0, x1, y1, ow, oh))
    write_png(out, ow, oh, bytes(obuf))
    print("%s  %dx%d from %dx%d  points %d%s  taps %d  splats %d  lit px %d  "
          "render %.1f ms  recon %.1f ms  total %.1f ms"
          % (out, ow, oh, iw, ih, n,
             " (bone-only, %d non-bone points dropped)" % dropped if bones_only else "",
             taps, best[2], best[3], best[0], best[1], best[0] + best[1]))
    print("lib %s  camera %s -> %s fov %s" % (lib_path, cp, ct, fov))
    return 0


if __name__ == "__main__":
    sys.exit(main())
