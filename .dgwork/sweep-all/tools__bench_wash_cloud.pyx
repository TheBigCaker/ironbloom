#!/usr/bin/env python3
"""Time the point-cloud wash through the native bridge.

The cloud file is what Ironbloom's dump-cloud tool writes:

    int32 n, float32 xyz[n*3], float32 rgb[n*3], float32 radius[n]

and the camera comes from the JSON sidecar (cam_pos, cam_target, fov_deg).

The entry point is hnswge_wash_points_cam: it washes a cloud with its own
camera, per-point radius, fov and wash knobs (taps per point, per-point energy,
absorption), at in_w x in_h, then reconstructs to out_w x out_h. When the two
resolutions differ the wash is evaluated at the field's bandwidth and resampled
once, which is what makes a 4K output cost 1080p of fill. `out_ms` from the
engine splits render from reconstruct.

    python3 tools/bench_wash_cloud.py /tmp/ib-cloud.bin /tmp/ib-cloud.json \
        --res 1920x1080 3840x2160 --scaled 1920x1080 960x540
"""
import argparse
import array
import ctypes
import json
import os
import struct
import sys
import time

LIB = os.path.join(os.path.dirname(__file__), "..", "src", "native", "build",
                   "libhnswge_wave.so")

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


def parse(res):
    w, h = (int(v) for v in res.lower().split("x"))
    return w, h


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cloud")
    ap.add_argument("meta", nargs="?", help="JSON sidecar with the camera")
    ap.add_argument("--res", nargs="*", default=["480x270", "1920x1080", "3840x2160"],
                    help="in_w x in_h, washed and resolved at that size")
    ap.add_argument("--pair", nargs=2, action="append", default=[],
                    metavar=("IN", "OUT"),
                    help="wash at IN, reconstruct to OUT (repeatable)")
    ap.add_argument("--taps", type=int, default=10,
                    help="taps per point (<= 0 is 10); blob radius follows 0.85/sqrt(taps)")
    ap.add_argument("--energy", type=float, default=0.8,
                    help="per-point wave amplitude (<= 0 is 0.8)")
    ap.add_argument("--absorb", type=float, default=-1.0,
                    help="per-tap absorption (< 0 keeps the scene default)")
    ap.add_argument("--repeat", type=int, default=3)
    ap.add_argument("--lib", default=LIB)
    args = ap.parse_args()

    n, xyz, rgb, rad = load_cloud(args.cloud)
    if args.meta:
        meta = json.load(open(args.meta))
        cam_pos = meta["cam_pos"]
        cam_target = meta["cam_target"]
        fov = meta["fov_deg"]
    else:
        span = max(xyz[1::3]) - min(xyz[1::3])
        fov = 36.0
        cam_pos = [1.6 * span, (max(xyz[1::3]) + min(xyz[1::3])) / 2, 0.0]
        cam_target = [0.0, cam_pos[1], 0.0]

    lib = ctypes.CDLL(args.lib)
    cam_fn = lib.hnswge_wash_points_cam
    cam_fn.restype = I
    cam_fn.argtypes = [ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I,
                       ctypes.POINTER(F), ctypes.POINTER(F), F,
                       I, F, F,
                       I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L),
                       ctypes.POINTER(D)]

    cf = (F * len(xyz))(*xyz)
    cr = (F * len(rgb))(*rgb)
    crad = (F * len(rad))(*rad)
    cp = (F * 3)(*cam_pos)
    ct = (F * 3)(*cam_target)

    cases = [(r, r) for r in args.res if r]
    cases.extend(tuple(p) for p in args.pair)

    print("lib: %s" % args.lib)
    print("cloud: %d points, fov %.0f, taps %d, energy %.2f, absorb %s, camera %s -> %s" % (
        n, fov, args.taps, args.energy,
        "scene" if args.absorb < 0 else "%.2f" % args.absorb,
        [round(v, 3) for v in cam_pos], [round(v, 3) for v in cam_target]))
    print("%-22s %10s %10s %10s %8s %10s %10s" %
          ("wash -> output", "render ms", "recon ms", "wall ms", "fps", "splats",
           "lit px"))
    for case in cases:
        w, h = parse(case[0])
        ow, oh = parse(case[1])
        label = "%s -> %s" % (case[0], case[1])
        out = (U * (ow * oh * 3))()
        st = (L * 6)()
        ms = (D * 2)()
        walls, renders, recons = [], [], []
        rc = 0
        for _ in range(args.repeat):
            t = time.perf_counter()
            rc = cam_fn(cf, cr, crad, n, cp, ct, fov,
                        args.taps, args.energy, args.absorb,
                        w, h, ow, oh, out, st, ms)
            walls.append((time.perf_counter() - t) * 1000.0)
            renders.append(ms[0])
            recons.append(ms[1])
        if rc != 0:
            print("%-22s  rc=%d" % (label, rc))
            continue
        print("%-22s %10.1f %10.1f %10.1f %8.2f %10d %10d" % (
            label, min(renders), min(recons), min(walls),
            1000.0 / min(walls), st[2], st[3]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
