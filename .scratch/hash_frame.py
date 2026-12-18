#!/usr/bin/env python3
"""Compare two wash libs frame-for-frame (same cloud, same camera, same knobs)."""
import array
import ctypes
import hashlib
import json
import struct
import sys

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


def render(fn, cloud, cam, res, taps):
    n, xyz, rgb, rad = cloud
    w, h = res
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
    return bytes(out), list(st)


def main():
    a, b = sys.argv[1], sys.argv[2]
    cloud = load_cloud("/tmp/ib-cloud.bin")
    meta = json.load(open("/tmp/ib-cloud.json"))
    cam = (meta["cam_pos"], meta["cam_target"], meta["fov_deg"])
    fa, fb = bind(a), bind(b)
    cases = [(1920, 1080, 10), (3840, 2160, 10), (960, 540, 10),
             (1920, 1080, 4), (1920, 1080, 18)]
    worst = 0
    for w, h, taps in cases:
        pa, sa = render(fa, cloud, cam, (w, h), taps)
        pb, sb = render(fb, cloud, cam, (w, h), taps)
        if pa != pb:
            d = [abs(x - y) for x, y in zip(pa, pb)]
            worst = max(worst, max(d))
            n_diff = sum(1 for v in d if v)
            print("%dx%d taps=%2d  DIFFER: %d of %d channels, max %d, mean %.4f"
                  % (w, h, taps, n_diff, len(d), max(d), sum(d) / float(len(d))))
        else:
            print("%dx%d taps=%2d  identical  %d bytes  sha %s  splats %d px %d"
                  % (w, h, taps, len(pa), hashlib.sha256(pa).hexdigest()[:16],
                     sa[2], sa[3]))
        assert sa[:4] == sb[:4], (sa, sb)
    print("worst channel delta:", worst)
    return 0 if worst == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
