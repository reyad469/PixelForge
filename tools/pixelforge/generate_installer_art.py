#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# PixelForge - Minecraft Launcher
# Copyright (C) 2026 PixelForge Contributors
"""Generate the Windows installer artwork (NSIS MUI2 welcome/finish and header bitmaps).

Writes 24-bit BMP files into program_info/ using only the standard library, so the art can be
regenerated anywhere:  python tools/pixelforge/generate_installer_art.py
"""
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "program_info")

BG_TOP = (0x24, 0x1B, 0x3D)
BG_BOTTOM = (0x0B, 0x0A, 0x12)
PRIMARY = (0x8B, 0x5C, 0xF6)
SECONDARY = (0xA7, 0x8B, 0xFA)


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def write_bmp(path, width, height, pixel):
    row_pad = (4 - (width * 3) % 4) % 4
    data = bytearray()
    for y in range(height - 1, -1, -1):  # BMP rows are stored bottom-up
        for x in range(width):
            r, g, b = pixel(x, y)
            data += bytes((b, g, r))
        data += b"\0" * row_pad
    header = struct.pack("<2sIHHI", b"BM", 54 + len(data), 0, 0, 54)
    info = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 24, 0, len(data), 2835, 2835, 0, 0)
    with open(path, "wb") as f:
        f.write(header + info + data)


def pixel_blocks(cells, cell):
    """A forge-spark motif: a diagonal cluster of pixel blocks, brighter toward its centre."""
    blocks = {}
    for (cx, cy, strength) in cells:
        blocks[(cx, cy)] = strength
    def colour_at(x, y, base):
        key = (x // cell, y // cell)
        if key in blocks and (x % cell) not in (0, cell - 1) and (y % cell) not in (0, cell - 1):
            s = blocks[key]
            return mix(base, mix(PRIMARY, SECONDARY, s), 0.35 + 0.55 * s)
        return base
    return colour_at


def welcome():
    w, h, cell = 164, 314, 12
    cells = []
    for i in range(9):
        for j in range(9):
            d = abs(i - 4) + abs(j - 4)
            if d <= 4 and (i + j) % 2 == 0:
                cells.append((2 + i, 7 + j, 1.0 - d / 5))
    colour_at = pixel_blocks(cells, cell)
    def px(x, y):
        base = mix(BG_TOP, BG_BOTTOM, y / (h - 1))
        if x >= w - 2:
            return mix(base, PRIMARY, 0.6)  # accent edge next to the page text
        return colour_at(x, y, base)
    write_bmp(os.path.join(OUT, "pixelforge-installer-welcome.bmp"), w, h, px)


def header():
    w, h, cell = 150, 57, 8
    cells = [(12 + i, 1 + j, 1.0 - (abs(i - 2) + abs(j - 2)) / 5) for i in range(5) for j in range(5)
             if abs(i - 2) + abs(j - 2) <= 2 and (i + j) % 2 == 0]
    colour_at = pixel_blocks(cells, cell)
    def px(x, y):
        base = mix(BG_BOTTOM, BG_TOP, x / (w - 1))
        return colour_at(x, y, base)
    write_bmp(os.path.join(OUT, "pixelforge-installer-header.bmp"), w, h, px)


if __name__ == "__main__":
    welcome()
    header()
