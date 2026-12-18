#!/usr/bin/env python3
# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
"""Smoke test for the native wave wash C ABI and its ctypes binding.

Stdlib only (ctypes, array, importlib) -- no pytest, no numpy, no cygemm -- and it
loads `src/rendering/wave_wash_native.py` BY PATH, so it exercises the binding
without dragging in `src.rendering/__init__` and its Cython shims.

    python3 src/native/wash_bridge_smoke.py
    make -f src/native/Makefile bridge-test     # builds the library first

Why it exists: the Python wiring shipped without ever being run, and when it was
run the peak came back as 0.0 every frame (wash_bridge.c cast a float in 0..1 to
a `long`). These checks pin the buffer size, the stats keys and a non-zero peak,
so a silent truncation -- or a stats-slot change -- fails here instead. They also
pin that nothing is dropped on the way in: the primitive list used to stop dead
at 64 with no record of the loss.

Exit status: 0 all checks pass, 1 a check failed, 2 the library is not built
(run `make -f src/native/Makefile`).
"""
from __future__ import annotations

import array
import ctypes
import importlib.util
import math
import os
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BINDING = ROOT / "src" / "rendering" / "wave_wash_native.py"

# The bridge ABI whose stats layout this test knows (see HNSWGE_WAVE_ABI in
# src/native/wash_bridge.c).
EXPECTED_ABI = 4
STRINGS = 12

_failures = []
_run = 0


def check(name, ok, detail=""):
    global _run
    _run += 1
    print(("  [PASS] " if ok else "  [FAIL] ") + name + ((" -- " + detail) if detail and not ok else ""))
    if not ok:
        _failures.append(name)
    return ok


def load_binding():
    spec = importlib.util.spec_from_file_location("wave_wash_native_smoke", BINDING)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def uniform_frame(rgb):
    """True when every pixel is the same colour -- a sky-only frame.

    A wash that draws nothing is NOT a black buffer: the framebuffer resolves to
    the scene's sky colour first, so the check is uniformity, not zeroes.
    """
    return len(rgb) >= 3 and rgb == bytes(rgb[:3]) * (len(rgb) // 3)


def near_uniform(rgb, tol=1):
    """True when every CHANNEL is within `tol` of every other sample.

    With dither on, a frame with nothing drawn is still a sky frame -- but each
    byte alternates by one step, which is the point of the dither. Uniform to one
    8-bit step per channel is the honest form of "the wash drew nothing"; the
    channels themselves are the sky colour and differ from each other.
    """
    if len(rgb) < 3:
        return False
    return all((max(rgb[c::3]) - min(rgb[c::3])) <= tol for c in range(3))


def probe_field(n_nodes, seed=7):
    rng = random.Random(seed)
    vals = array.array("f")
    for _ in range(n_nodes):
        for _ in range(STRINGS):
            vals.append(rng.uniform(-1.0, 1.0))
    return vals


def wash_points_checks(bind):
    """hnswge_wash_points -- the other export the peak fix touched.

    The binding has no wrapper for this one (the engine renders fields, not point
    clouds), so the test calls the C symbol directly. It resolves RGB8 through the
    same fb_resolve_rgba, i.e. w*h*3 bytes, and reports the same five stats.
    """
    lib = bind._load()
    lib.hnswge_wash_points.restype = ctypes.c_int
    lib.hnswge_wash_points.argtypes = [
        ctypes.POINTER(ctypes.c_float),   # xyz
        ctypes.POINTER(ctypes.c_float),   # rgb
        ctypes.c_float,                   # radius
        ctypes.c_int,                     # n_points
        ctypes.c_int,                     # width
        ctypes.c_int,                     # height
        ctypes.POINTER(ctypes.c_ubyte),   # rgb out
        ctypes.POINTER(ctypes.c_long),    # stats out (6 longs; [4] = peak, [5] = dropped)
    ]

    w, h, n_points = 128, 72, 12
    xyz = (ctypes.c_float * (n_points * 3))()
    rgb_in = (ctypes.c_float * (n_points * 3))()
    for i in range(n_points):
        a = 2.0 * math.pi * i / n_points
        xyz[i * 3 + 0] = 0.9 * math.cos(a)
        xyz[i * 3 + 1] = 0.9 * math.sin(a)
        xyz[i * 3 + 2] = 0.25 * math.sin(3.0 * a)
        rgb_in[i * 3 + 0] = 0.5 + 0.5 * math.cos(a)
        rgb_in[i * 3 + 1] = 0.5 + 0.5 * math.sin(a)
        rgb_in[i * 3 + 2] = 0.5 + 0.25 * math.cos(2.0 * a)

    def call(points, colours, n, width=w, height=h):
        out = (ctypes.c_ubyte * (width * height * 3))()
        stats = (ctypes.c_long * 6)()
        rc = lib.hnswge_wash_points(points, colours, 2.0, n, width, height, out, stats)
        return rc, bytes(out), stats

    rc, frame, stats = call(xyz, rgb_in, n_points)
    if not check("wash_points returns 0", rc == 0, "rc=%d" % rc):
        return

    check("wash_points rgb buffer is w*h*3 bytes", len(frame) == w * h * 3,
          "got %d, want %d" % (len(frame), w * h * 3))
    check("wash_points drew something", not uniform_frame(frame))

    pts = {
        "prims": int(stats[0]),
        "taps": int(stats[1]),
        "splats": int(stats[2]),
        "pixels": int(stats[3]),
        "peak": int(stats[4]) / 1000000.0,
        "dropped": int(stats[5]),
    }
    check("wash_points every point became a primitive", pts["prims"] == n_points,
          "got %r" % (pts["prims"],))
    check("wash_points drops nothing", pts["dropped"] == 0, "got %r" % (pts["dropped"],))
    check("wash_points taps issued", pts["taps"] > 0, "got %r" % (pts["taps"],))
    check("wash_points splats issued", pts["splats"] > 0, "got %r" % (pts["splats"],))
    check("wash_points pixels drawn", 0 < pts["pixels"] <= w * h,
          "got %r" % (pts["pixels"],))
    # The same truncation the voxels path had: a small float peak in a long slot.
    # No upper bound here -- a point cloud's energy sums, so this peak passed
    # 1.0 (measured 1.12 for twelve overlapping points), unlike a field wash.
    check("wash_points peak is a positive finite float",
          math.isfinite(pts["peak"]) and pts["peak"] > 0.0,
          "got %r" % (pts["peak"],))

    rc2, frame2, stats2 = call(xyz, rgb_in, n_points)
    check("wash_points same input, same frame", rc2 == 0 and frame2 == frame)
    check("wash_points same input, same stats",
          rc2 == 0 and list(stats2) == list(stats))

    rc_bad, _, _ = call(None, rgb_in, n_points)
    check("wash_points refuses NULL points", rc_bad != 0, "rc=%d" % rc_bad)
    rc_bad, _, _ = call(xyz, rgb_in, 0)
    check("wash_points refuses n_points = 0", rc_bad != 0, "rc=%d" % rc_bad)


def wash_points_scaling(bind):
    """No primitive ceiling, and no silence about the geometry that is missing.

    The scene's primitive list used to be a fixed `wash_prim prims[64]`, so 256
    and 1024 points both came back as prims = 64 with nothing anywhere recording
    the 192 or 960 points that vanished. 200 is the smallest count that provably
    leaves the old ceiling behind; 1000 that it keeps growing past it.
    """
    lib = bind._load()
    lib.hnswge_wash_points.restype = ctypes.c_int
    lib.hnswge_wash_points.argtypes = [
        ctypes.POINTER(ctypes.c_float),
        ctypes.POINTER(ctypes.c_float),
        ctypes.c_float,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.POINTER(ctypes.c_ubyte),
        ctypes.POINTER(ctypes.c_long),
    ]

    for n_points, w, h in ((200, 96, 54), (1000, 64, 36)):
        xyz = (ctypes.c_float * (n_points * 3))()
        rgb_in = (ctypes.c_float * (n_points * 3))()
        for i in range(n_points):
            a = 2.0 * math.pi * i / n_points
            r = 0.25 + 0.75 * ((i * 37) % 100) / 100.0
            xyz[i * 3 + 0] = r * math.cos(a)
            xyz[i * 3 + 1] = r * math.sin(a)
            xyz[i * 3 + 2] = math.sin(3.0 * a)
            rgb_in[i * 3 + 0] = 0.5 + 0.5 * math.cos(a)
            rgb_in[i * 3 + 1] = 0.5 + 0.5 * math.sin(a)
            rgb_in[i * 3 + 2] = 0.5 + 0.5 * math.cos(2.0 * a)

        out = (ctypes.c_ubyte * (w * h * 3))()
        stats = (ctypes.c_long * 6)()
        rc = lib.hnswge_wash_points(xyz, rgb_in, 2.0, n_points, w, h, out, stats)
        if not check("%d points: returns 0" % n_points, rc == 0, "rc=%d" % rc):
            continue
        check("%d points: every point kept" % n_points, int(stats[0]) == n_points,
              "got %d of %d" % (int(stats[0]), n_points))
        check("%d points: nothing dropped" % n_points, int(stats[5]) == 0,
              "dropped %d" % int(stats[5]))
        check("%d points: a frame was drawn" % n_points, int(stats[3]) > 0,
              "pixels %d" % int(stats[3]))


def wash_points_scaled(bind):
    """The bandwidth-matched path: wash at the field's bandwidth, reconstruct out.

    This is the 16K story in code. The tap kernels have finite support, so the
    frame has a bandwidth of its own; rendering at an output resolution far
    above it is work spent on detail the basis does not carry. Render small,
    reconstruct once -- and the output buffer is the size the caller asked for.
    """
    lib = bind._load()
    lib.hnswge_wash_points_scaled.restype = ctypes.c_int
    lib.hnswge_wash_points_scaled.argtypes = [
        ctypes.POINTER(ctypes.c_float),   # xyz
        ctypes.POINTER(ctypes.c_float),   # rgb
        ctypes.c_float,                   # radius
        ctypes.c_int,                     # n_points
        ctypes.c_int,                     # internal w
        ctypes.c_int,                     # internal h
        ctypes.c_int,                     # out w
        ctypes.c_int,                     # out h
        ctypes.POINTER(ctypes.c_ubyte),   # rgb out
        ctypes.POINTER(ctypes.c_long),    # stats
    ]

    n_points, iw, ih, ow, oh = 12, 96, 54, 384, 216  # exact 4x in both axes
    xyz = (ctypes.c_float * (n_points * 3))()
    rgb_in = (ctypes.c_float * (n_points * 3))()
    for i in range(n_points):
        a = 2.0 * math.pi * i / n_points
        xyz[i * 3 + 0] = 0.9 * math.cos(a)
        xyz[i * 3 + 1] = 0.9 * math.sin(a)
        xyz[i * 3 + 2] = 0.25 * math.sin(3.0 * a)
        rgb_in[i * 3 + 0] = 0.5 + 0.5 * math.cos(a)
        rgb_in[i * 3 + 1] = 0.5 + 0.5 * math.sin(a)
        rgb_in[i * 3 + 2] = 0.6

    out = (ctypes.c_ubyte * (ow * oh * 3))()
    stats = (ctypes.c_long * 6)()
    rc = lib.hnswge_wash_points_scaled(xyz, rgb_in, 2.0, n_points, iw, ih, ow, oh, out, stats)
    if not check("scaled wash returns 0", rc == 0, "rc=%d" % rc):
        return
    frame = bytes(out)
    check("scaled output is out_w*out_h*3 bytes", len(frame) == ow * oh * 3,
          "got %d, want %d" % (len(frame), ow * oh * 3))
    check("scaled wash drew something", not uniform_frame(frame))
    check("scaled wash kept every primitive", int(stats[0]) == n_points,
          "got %d" % int(stats[0]))
    # An exact 4x reconstruction repeats each source pixel: the frame must be
    # a scaled image, not noise from a broken resample.
    same = 0
    for y in range(0, oh - 1, 7):
        for x in range(0, ow - 1, 7):
            i0 = (y * ow + x) * 3
            if frame[i0:i0 + 3] == frame[i0 + 3:i0 + 6]:
                same += 1
    check("scaled wash repeats pixels horizontally", same > 0, "repeats=%d" % same)

    # The reconstruction is now an integer run-fill, so every output pixel must
    # be EXACTLY the source pixel it repeats -- no blend, no drift. Compare
    # against the same scene washed at the internal size.
    lib.hnswge_wash_points.restype = ctypes.c_int
    lib.hnswge_wash_points.argtypes = [
        ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float,
        ctypes.c_int, ctypes.c_int, ctypes.c_int,
        ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long),
    ]
    base = (ctypes.c_ubyte * (iw * ih * 3))()
    base_stats = (ctypes.c_long * 6)()
    rc = lib.hnswge_wash_points(xyz, rgb_in, 2.0, n_points, iw, ih, base, base_stats)
    check("scaled: base render returns 0", rc == 0, "rc=%d" % rc)
    sx, sy = ow // iw, oh // ih
    base_b, out_b = bytes(base), frame
    exact = True
    for y in range(ih):
        for x in range(iw):
            want = base_b[(y * iw + x) * 3:(y * iw + x) * 3 + 3]
            for dy in range(sy):
                row = ((y * sy + dy) * ow + x * sx) * 3
                for dx in range(sx):
                    if out_b[row + dx * 3:row + dx * 3 + 3] != want:
                        exact = False
                        break
                if not exact:
                    break
            if not exact:
                break
        if not exact:
            break
    check("scaled run-fill is exact nearest", exact,
          "output pixel does not equal its source pixel")



def output_stage_checks(bind):
    """Exposure, film curve, bloom and dither -- the display stage.

    These are the knobs between linear radiance and 8-bit colour, so the checks
    are about the properties that make them worth having: exposure moves the
    frame one way only, bloom puts light where there was none, dither removes
    banding instead of adding it.
    """
    lib = bind._load()
    lib.hnswge_wash_points.restype = ctypes.c_int
    lib.hnswge_wash_points.argtypes = [
        ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float,
        ctypes.c_int, ctypes.c_int, ctypes.c_int,
        ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long),
    ]
    lib.hnswge_wash_set_output.restype = None
    lib.hnswge_wash_set_output.argtypes = [ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int]
    lib.hnswge_wash_get_output.restype = None
    lib.hnswge_wash_get_output.argtypes = [ctypes.POINTER(ctypes.c_float)]

    cfg = (ctypes.c_float * 4)()
    lib.hnswge_wash_get_output(cfg)
    defaults = tuple(cfg)
    check("output defaults are filmic", abs(defaults[0] - 1.0) < 1e-6 and defaults[3] > 0.5,
          "%r" % (defaults,))

    w, h, n_points = 96, 54, 5
    xyz = (ctypes.c_float * (n_points * 3))()
    rgb_in = (ctypes.c_float * (n_points * 3))()
    for i in range(n_points):
        a = 2.0 * math.pi * i / n_points
        xyz[i * 3 + 0] = 1.2 * math.cos(a)
        xyz[i * 3 + 1] = 0.5 * math.sin(2.0 * a)
        xyz[i * 3 + 2] = 0.0
        rgb_in[i * 3 + 0] = 0.9
        rgb_in[i * 3 + 1] = 0.7
        rgb_in[i * 3 + 2] = 0.3

    def render(exposure=1.0, threshold=0.5, amount=0.9, dither=1):
        lib.hnswge_wash_set_output(exposure, threshold, amount, dither)
        out = (ctypes.c_ubyte * (w * h * 3))()
        stats = (ctypes.c_long * 6)()
        lib.hnswge_wash_points(xyz, rgb_in, 3.0, n_points, w, h, out, stats)
        return bytes(out)

    def mean(frame):
        return sum(frame) / float(len(frame))

    dim = render(exposure=0.5)
    bright = render(exposure=2.0)
    check("exposure brightens the frame", mean(bright) > mean(dim) + 5.0,
          "mean %.1f vs %.1f" % (mean(bright), mean(dim)))

    flat = render(amount=0.0)
    halo = render(amount=0.9)
    check("bloom adds light", sum(halo) > sum(flat) + 200,
          "mean %.2f -> %.2f" % (mean(flat), mean(halo)))
    check("bloom keeps the bright core", max(halo) >= max(flat) - 1,
          "max %d vs %d" % (max(halo), max(flat)))

    # A smooth sky is the case dither exists for: without it a 8x8 block of a
    # gentle gradient quantises to a few flat steps.
    smooth_flat = render(amount=0.0, threshold=0.0, dither=0)
    smooth_dither = render(amount=0.0, threshold=0.0, dither=1)
    check("dither keeps the frame size", len(smooth_flat) == len(smooth_dither))
    check("dither is a sub-step perturbation",
          max(abs(a - b) for a, b in zip(smooth_flat, smooth_dither)) <= 1,
          "dither moved a byte by more than one step")

    lib.hnswge_wash_set_output(defaults[0], defaults[1], defaults[2], int(defaults[3]))
    lib.hnswge_wash_get_output(cfg)
    check("output settings restore", tuple(cfg) == defaults, "%r" % (tuple(cfg),))

def splat_budget_checks(bind):
    """One million points must not become a multi-gigabyte splat list.

    Each point queues up to WASH_MAX_TAPS + 1 splats, so an uncapped frame of a
    million-point cloud asks for hundreds of megabytes to gigabytes depending on
    taps. The budget stops the queue and REPORTS the shortfall in stats.dropped;
    the frame still renders, and nothing silently disappears.
    """
    lib = bind._load()
    lib.hnswge_wash_points.restype = ctypes.c_int
    lib.hnswge_wash_points.argtypes = [
        ctypes.POINTER(ctypes.c_float),   # xyz
        ctypes.POINTER(ctypes.c_float),   # rgb
        ctypes.c_float,                   # radius
        ctypes.c_int,                     # n_points
        ctypes.c_int,                     # width
        ctypes.c_int,                     # height
        ctypes.POINTER(ctypes.c_ubyte),   # rgb out
        ctypes.POINTER(ctypes.c_long),    # stats (6 longs)
    ]

    n_points, w, h = 1000000, 64, 36
    xyz = (ctypes.c_float * (n_points * 3))()
    rgb_in = (ctypes.c_float * (n_points * 3))()
    for i in range(n_points):
        z = 1.0 - 2.0 * (i + 0.5) / n_points
        r = math.sqrt(max(0.0, 1.0 - z * z))
        a = 2.0 * math.pi * i * 0.6180339887498949
        xyz[i * 3 + 0] = 1.2 * r * math.cos(a)
        xyz[i * 3 + 1] = 1.2 * z
        xyz[i * 3 + 2] = 1.2 * r * math.sin(a)
        rgb_in[i * 3 + 0] = 0.5 + 0.5 * math.cos(a)
        rgb_in[i * 3 + 1] = 0.5 + 0.5 * math.sin(a)
        rgb_in[i * 3 + 2] = 0.5 + 0.5 * z

    out = (ctypes.c_ubyte * (w * h * 3))()
    stats = (ctypes.c_long * 6)()
    prev = os.environ.get("HNSWGE_MAX_SPLATS")
    budget = 20000
    os.environ["HNSWGE_MAX_SPLATS"] = str(budget)
    try:
        rc = lib.hnswge_wash_points(xyz, rgb_in, 2.0, n_points, w, h, out, stats)
    finally:
        if prev is None:
            os.environ.pop("HNSWGE_MAX_SPLATS", None)
        else:
            os.environ["HNSWGE_MAX_SPLATS"] = prev

    frame = bytes(out)
    check("million points: capped wash still returns 0", rc == 0, "rc=%d" % rc)
    check("million points: every point is counted", int(stats[0]) == n_points,
          "prims=%d" % int(stats[0]))
    check("million points: splats stay inside the budget",
          0 < int(stats[2]) <= budget + 257, "splats=%d" % int(stats[2]))
    check("million points: the shortfall is reported",
          0 < int(stats[5]) <= n_points, "dropped=%d" % int(stats[5]))
    check("million points: capped frame still draws", not uniform_frame(frame))

    # Uncapped, the same cloud must report nothing dropped -- the budget is a
    # guard, not a behaviour change for ordinary scenes.
    prev = os.environ.get("HNSWGE_MAX_SPLATS")
    os.environ["HNSWGE_MAX_SPLATS"] = "100000000"
    try:
        rc = lib.hnswge_wash_points(xyz, rgb_in, 2.0, n_points, w, h, out, stats)
    finally:
        if prev is None:
            os.environ.pop("HNSWGE_MAX_SPLATS", None)
        else:
            os.environ["HNSWGE_MAX_SPLATS"] = prev
    check("million points: a large budget drops nothing", int(stats[5]) == 0,
          "dropped=%d" % int(stats[5]))


def wash_points_cam(bind):
    """Explicit camera, per-point radius, wash knobs, and the timing split.

    A game hands a renderer a camera and geometry it does not own; the old
    points entry fixed the camera from a single scalar and gave every point the
    same size. This checks that the radii actually reach the splats (a bigger
    radius must light more pixels), that taps/energy/absorb reach the frame,
    that the sentinel defaults behave, and that the engine reports its own
    timing.
    """
    lib = bind._load()
    lib.hnswge_wash_points_cam.restype = ctypes.c_int
    lib.hnswge_wash_points_cam.argtypes = [
        ctypes.POINTER(ctypes.c_float),   # xyz
        ctypes.POINTER(ctypes.c_float),   # rgb
        ctypes.POINTER(ctypes.c_float),   # radii (may be NULL)
        ctypes.c_int,                     # n_points
        ctypes.POINTER(ctypes.c_float),   # camera position
        ctypes.POINTER(ctypes.c_float),   # camera target
        ctypes.c_float,                   # fov
        ctypes.c_int,                     # taps per point (<= 0 is 10)
        ctypes.c_float,                   # energy (<= 0 is 0.8)
        ctypes.c_float,                   # absorb (< 0 keeps the scene default)
        ctypes.c_int, ctypes.c_int,       # internal w, h
        ctypes.c_int, ctypes.c_int,       # output w, h
        ctypes.POINTER(ctypes.c_ubyte),   # rgb out
        ctypes.POINTER(ctypes.c_long),    # stats
        ctypes.POINTER(ctypes.c_double),  # {render ms, reconstruct ms}
    ]

    n = 24
    xyz = (ctypes.c_float * (n * 3))()
    rgb_in = (ctypes.c_float * (n * 3))()
    for i in range(n):
        a = 2.0 * math.pi * i / n
        xyz[i * 3 + 0] = 0.8 * math.cos(a)
        xyz[i * 3 + 1] = 0.8 * math.sin(a)
        xyz[i * 3 + 2] = 0.3 * math.sin(2.0 * a)
        rgb_in[i * 3 + 0] = 0.6
        rgb_in[i * 3 + 1] = 0.7
        rgb_in[i * 3 + 2] = 0.9
    cam = (ctypes.c_float * 3)(0.2, 0.4, 4.0)
    tgt = (ctypes.c_float * 3)(0.0, 0.0, 0.0)

    def shoot(radius, taps=10, energy=0.8, absorb=-1.0):
        radii = (ctypes.c_float * n)(*[radius] * n)
        out = (ctypes.c_ubyte * (128 * 72 * 3))()
        stats = (ctypes.c_long * 6)()
        ms = (ctypes.c_double * 2)()
        rc = lib.hnswge_wash_points_cam(xyz, rgb_in, radii, n, cam, tgt, 46.0,
                                        taps, energy, absorb,
                                        64, 36, 128, 72, out, stats, ms)
        return rc, bytes(out), stats, ms

    rc, frame, stats, ms = shoot(0.06)
    if not check("camera wash returns 0", rc == 0, "rc=%d" % rc):
        return
    check("camera wash output is out_w*out_h*3", len(frame) == 128 * 72 * 3,
          "got %d" % len(frame))
    check("camera wash drew something", not uniform_frame(frame))
    check("camera wash kept every point", int(stats[0]) == n, "got %d" % int(stats[0]))
    check("camera wash reports render time", ms[0] > 0.0, "render ms %r" % ms[0])
    check("camera wash reports reconstruct time", ms[1] >= 0.0, "reconstruct ms %r" % ms[1])

    rc_small, _, small, _ = shoot(0.02)
    rc_big, _, big, _ = shoot(0.20)
    check("per-point radius reaches the splats",
          rc_small == 0 and rc_big == 0 and int(big[3]) > int(small[3]),
          "pixels %d at r=0.02 vs %d at r=0.20" % (int(small[3]), int(big[3])))

    # The three knobs the cloud ABI lost when it was folded into this one: a
    # frame must be able to ask for its own tap count, amplitude and absorption,
    # and the sentinels must mean "the default" rather than "zero geometry".
    rc4, f4, st4, _ = shoot(0.06, taps=4)
    rc10, f10, st10, _ = shoot(0.06, taps=10)
    want4 = 4 * n + n     # taps + the body splat, per point
    want10 = 10 * n + n
    check("tap count reaches the splats",
          rc4 == 0 and rc10 == 0 and int(st4[1]) == 4 * n and int(st10[1]) == 10 * n
          and int(st4[2]) == want4 and int(st10[2]) == want10,
          "4 taps: %d taps / %d splats (want %d); 10 taps: %d / %d (want %d)"
          % (int(st4[1]), int(st4[2]), want4, int(st10[1]), int(st10[2]), want10))
    # Bigger blobs, fewer splats: the tap count has to change the picture, not
    # just the bookkeeping.
    check("tap count changes the frame", f4 != f10)
    _, f_lo, _, _ = shoot(0.06, energy=0.2)
    _, f_hi, _, _ = shoot(0.06, energy=1.0)
    check("energy reaches the frame", f_lo != f_hi)
    _, f_thin, _, _ = shoot(0.06, absorb=0.2)
    _, f_thick, _, _ = shoot(0.06, absorb=0.99)
    check("absorb reaches the frame", f_thin != f_thick)
    rc_d, f_d, st_d, _ = shoot(0.06, taps=0, energy=-1.0, absorb=-1.0)
    _, f_def, st_def, _ = shoot(0.06, taps=10, energy=0.8, absorb=-1.0)
    check("knob sentinels: taps<=0 -> 10, energy<=0 -> 0.8, absorb<0 -> scene",
          rc_d == 0 and int(st_d[1]) == 10 * n and f_d == f_def,
          "taps %d vs %d, frame %s"
          % (int(st_d[1]), int(st_def[1]), "same" if f_d == f_def else "differs"))



def main():
    print("=== native wave wash bridge smoke test ===")
    bind = load_binding()

    if not bind.available():
        print("  [SKIP] libhnswge_wave.so is not built -- run `make -f src/native/Makefile`")
        return 2

    check("abi version is %d" % EXPECTED_ABI, bind.abi_version() == EXPECTED_ABI,
          "got %r" % (bind.abi_version(),))
    check("12 strings per node", bind.strings_per_node() == STRINGS,
          "got %r" % (bind.strings_per_node(),))

    width, height = 160, 90
    n_nodes = 16
    field = probe_field(n_nodes)

    first = bind.wash_field(field, n_nodes, width, height, 0.05)
    if not check("wash_field returns a result", first is not None):
        return 1
    rgb, stats = first

    # --- buffer -------------------------------------------------------------
    check("rgb buffer is w*h*3 bytes", len(rgb) == width * height * 3,
          "got %d, want %d" % (len(rgb), width * height * 3))
    check("the wash drew something", not uniform_frame(rgb) and stats.get("pixels", 0) > 0)

    # --- stats --------------------------------------------------------------
    check("stats keys", set(stats) == {"prims", "taps", "splats", "pixels", "peak", "dropped"},
          "got %r" % (sorted(stats),))
    check("no primitives dropped", stats.get("dropped") == 0,
          "got %r" % (stats.get("dropped"),))
    check("every node became a primitive", stats.get("prims") == n_nodes,
          "got %r" % (stats.get("prims"),))
    check("taps issued", stats.get("taps", 0) > 0, "got %r" % (stats.get("taps"),))
    check("splats issued", stats.get("splats", 0) > 0, "got %r" % (stats.get("splats"),))
    check("pixels drawn", 0 < stats.get("pixels", 0) <= width * height,
          "got %r" % (stats.get("pixels"),))

    # The shipped bug: out_stats[4] = (long)st.peak_energy truncated a small
    # float to 0 on every frame, so `peak` was present and always zero.
    peak = stats.get("peak")
    check("peak is a positive finite float",
          isinstance(peak, float) and math.isfinite(peak) and peak > 0.0,
          "got %r" % (peak,))

    # --- determinism --------------------------------------------------------
    second = bind.wash_field(field, n_nodes, width, height, 0.05)
    check("same input, same frame", second is not None and second[0] == rgb)
    check("same input, same stats", second is not None and second[1] == stats)

    # --- threading ----------------------------------------------------------
    # fb_thread_count reads HNSWGE_THREADS on every call, so the same field can
    # be rendered on one core and on all of them and compared byte for byte.
    # Without the boundary fix in wash_raster_band this is where a band would
    # quietly lose the rows its neighbours rejected.
    prev = os.environ.get("HNSWGE_THREADS")
    try:
        os.environ["HNSWGE_THREADS"] = "1"
        single = bind.wash_field(field, n_nodes, width, height, 0.05)
        os.environ["HNSWGE_THREADS"] = "8"
        many = bind.wash_field(field, n_nodes, width, height, 0.05)
    finally:
        if prev is None:
            os.environ.pop("HNSWGE_THREADS", None)
        else:
            os.environ["HNSWGE_THREADS"] = prev
    check("threads do not change the frame",
          single is not None and many is not None and single[0] == many[0],
          "1 thread and 8 threads differ")
    check("threads do not change the stats",
          single is not None and many is not None and single[1] == many[1],
          "%r vs %r" % (single and single[1], many and many[1]))

    # --- edges --------------------------------------------------------------
    empty = bind.wash_field(array.array("f", [0.0] * (4 * STRINGS)), 4, 64, 48, 0.05)
    if check("all-zero field still returns a frame", empty is not None):
        check("all-zero field draws nothing",
              empty[1]["pixels"] == 0 and near_uniform(empty[0]))
        check("all-zero field stats are zero",
              empty[1]["prims"] == 0 and empty[1]["pixels"] == 0 and empty[1]["peak"] == 0.0
              and empty[1]["dropped"] == 0,
              "got %r" % (empty[1],))

    high = bind.wash_field(field, n_nodes, 64, 48, 1.0e9)
    if check("impossible threshold still returns a frame", high is not None):
        check("impossible threshold draws nothing",
              high[1]["prims"] == 0 and high[1]["pixels"] == 0 and near_uniform(high[0]),
              "got %r" % (high[1],))

    check("n_nodes = 0 is refused", bind.wash_field(field, 0) is None)
    check("width = 0 is refused", bind.wash_field(field, n_nodes, 0, 10) is None)
    check("short input is padded, not rejected",
          bind.wash_field(array.array("f", [0.5, -0.5, 0.25]), 1, 32, 32, 0.0) is not None)

    # --- hnswge_wash_points: the other export the peak fix touched -----------
    wash_points_checks(bind)
    wash_points_scaling(bind)
    wash_points_scaled(bind)
    splat_budget_checks(bind)
    output_stage_checks(bind)
    wash_points_cam(bind)

    if _failures:
        print("=== FAILED: %d check(s): %s" % (len(_failures), ", ".join(_failures)))
        return 1
    print("=== ALL PASS (%d checks) ===" % _run)
    return 0


if __name__ == "__main__":
    sys.exit(main())
