# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
"""ctypes binding for the native HNSW-GE wave wash engine (src/native).

The renderer itself is C: tap_gemm.c, wavector.c, tapsor.c, wave_wash.c and
native_fb.c compiled into libhnswge_wave.so. This module only hands the packed
12-string field across the ABI boundary; it does no math and holds no pixels.

Build the library first:

    make -f src/native/Makefile
"""
from __future__ import annotations

import ctypes
import os
from array import array
from pathlib import Path
from typing import Any, Dict, Optional, Tuple

_ROOT = Path(__file__).resolve().parents[2]

_LIB_NAMES = (
    "libhnswge_wave.so",
    "libhnswge_wave.dylib",
    "hnswge_wave.dll",
)

_lib: Optional[ctypes.CDLL] = None
_load_attempted = False

# The ABI's stats slot is a long and the peak is a small float, so it arrives in
# millionths (see HNSWGE_PEAK_SCALE in src/native/wash_bridge.c).
_PEAK_SCALE = 1000000.0

# Slot count of the stats array the bridge writes: prims, taps, splats, pixels,
# peak (millionths), dropped.
_STATS_SLOTS = 6


def _candidate_paths() -> list:
    paths = []
    env = os.environ.get("HNSWGE_WAVE_LIB")
    if env:
        paths.append(Path(env))
    for name in _LIB_NAMES:
        paths.append(_ROOT / "src" / "native" / "build" / name)
    return paths


def _load() -> Optional[ctypes.CDLL]:
    global _lib, _load_attempted
    if _load_attempted:
        return _lib
    _load_attempted = True
    for path in _candidate_paths():
        if not path.exists():
            continue
        try:
            lib = ctypes.CDLL(str(path))
        except OSError:
            continue
        lib.hnswge_wave_abi.restype = ctypes.c_int
        lib.hnswge_wave_strings.restype = ctypes.c_int
        lib.hnswge_wash_voxels.restype = ctypes.c_int
        lib.hnswge_wash_voxels.argtypes = [
            ctypes.POINTER(ctypes.c_float),  # field
            ctypes.c_int,                    # n_nodes
            ctypes.c_float,                  # threshold
            ctypes.c_int,                    # width
            ctypes.c_int,                    # height
            ctypes.POINTER(ctypes.c_ubyte),  # rgb out
            ctypes.POINTER(ctypes.c_long),   # stats out (6 longs; [4] = peak, millionths)
        ]
        _lib = lib
        return _lib
    return None


def available() -> bool:
    """True when the native wave wash library has been built and loaded."""
    return _load() is not None


def abi_version() -> int:
    lib = _load()
    return int(lib.hnswge_wave_abi()) if lib else 0


def strings_per_node() -> int:
    lib = _load()
    return int(lib.hnswge_wave_strings()) if lib else 12


def wash_field(
    field,
    n_nodes: int,
    width: int = 480,
    height: int = 270,
    threshold: float = 0.05,
) -> Optional[Tuple[bytes, Dict[str, Any]]]:
    """Wash a packed field (n_nodes * 12 floats) into RGB8 bytes.

    Returns (rgb_bytes, stats) or None when the native library is unavailable.
    stats keys: prims, taps, splats, pixels, peak (a float, the frame's peak
    energy -- 0..1 for a field wash, larger when energies sum) and dropped
    (primitives the allocator refused: there is no fixed primitive ceiling).
    """
    lib = _load()
    if lib is None or n_nodes <= 0 or width <= 0 or height <= 0:
        return None

    n_strings = int(lib.hnswge_wave_strings())
    want = n_nodes * n_strings
    if isinstance(field, array) and field.typecode == "f":
        floats = field
    else:
        floats = array("f", field)
    if len(floats) >= want:
        floats = floats[:want]
    else:
        floats = array("f", list(floats) + [0.0] * (want - len(floats)))

    cfield = (ctypes.c_float * want)(*floats)
    out = (ctypes.c_ubyte * (width * height * 3))()
    stats = (ctypes.c_long * _STATS_SLOTS)()

    rc = lib.hnswge_wash_voxels(cfield, n_nodes, float(threshold),
                                width, height, out, stats)
    if rc != 0:
        return None

    return bytes(out), {
        "prims": int(stats[0]),
        "taps": int(stats[1]),
        "splats": int(stats[2]),
        "pixels": int(stats[3]),
        "peak": int(stats[4]) / _PEAK_SCALE,
        "dropped": int(stats[5]),
    }
