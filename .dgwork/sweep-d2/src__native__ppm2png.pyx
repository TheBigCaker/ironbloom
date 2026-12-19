#!/usr/bin/env python3
# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.
"""Convert a binary PPM (P6) written by src/native/studio to PNG.

Build-time helper only: the native engine writes PPM, this turns it into a PNG
so a browser or the chat can display it. Standard library only (zlib+struct),
so it adds no dependency to the engine.
"""
import struct
import sys
import zlib


def read_ppm(path):
    with open(path, "rb") as f:
        magic = f.readline().strip()
        if magic != b"P6":
            raise SystemExit(f"{path}: not a binary PPM (got {magic!r})")
        line = f.readline()
        while line.startswith(b"#"):
            line = f.readline()
        width, height = (int(v) for v in line.split())
        maxval = int(f.readline())
        if maxval != 255:
            raise SystemExit(f"{path}: unsupported maxval {maxval}")
        data = f.read(width * height * 3)
        if len(data) != width * height * 3:
            raise SystemExit(f"{path}: truncated pixel data")
    return width, height, data


def png_bytes(width, height, rgb):
    """Encode raw RGB8 pixels as PNG bytes."""
    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)  # filter type: none
        raw += rgb[y * stride:(y + 1) * stride]

    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload +
                struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
    png += chunk(b"IEND", b"")
    return png


def write_png(path, width, height, rgb):
    with open(path, "wb") as f:
        f.write(png_bytes(width, height, rgb))


def main(argv):
    if len(argv) < 3:
        raise SystemExit("usage: ppm2png.py <in.ppm> <out.png>")
    width, height, rgb = read_ppm(argv[1])
    write_png(argv[2], width, height, rgb)
    print(f"{argv[1]} -> {argv[2]} ({width}x{height})")


if __name__ == "__main__":
    main(sys.argv)
