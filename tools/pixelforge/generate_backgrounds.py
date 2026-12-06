#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# PixelForge - generates the built-in background art (original pixel art) as transparent PNGs.
# Pure standard library: no image libraries required.
#
# Usage: python tools/pixelforge/generate_backgrounds.py launcher/resources/backgrounds

import math
import struct
import sys
import zlib
from pathlib import Path

PALETTE = {
    "w": (0xF5, 0xF3, 0xFF),
    "a": (0xC4, 0xB5, 0xFD),
    "b": (0xA7, 0x8B, 0xFA),
    "c": (0x8B, 0x5C, 0xF6),
    "d": (0x6D, 0x28, 0xD9),
    "e": (0x4C, 0x1D, 0x95),
    "g": (0x26, 0x21, 0x3A),
    "h": (0x36, 0x2F, 0x4E),
    "s": (0xFB, 0xBF, 0x24),
    "o": (0xF9, 0x73, 0x16),
}

ANVIL = """
..................w.....
.............s.....a....
..............o.........
.......w..s.............
........................
..aaaaaaaaaaaaaaaaaaaa..
.abbbbbbbbbbbbbbbbbbbbb.
abbbbbbbbbbbbbbbbbbbbbc.
.cccccccbbbbbbbbbbbbbcc.
.......ccccccccccccc....
.........cccccccccc.....
..........dccccccd......
..........dddccddd......
..........dddddddd......
........dddddddddddd....
......eeeeeeeeeeeeeeee..
.....eeeeeeeeeeeeeeeeee.
.....ggggggggggggggggggg
"""

AMETHYST = """
..........w.........
.........wa.........
.........aab........
....b....abb........
...ab....abbc.......
...abc...abbc...b...
...abc..aabbc..ab...
..aabcc.abbcc..abc..
..abbcc.abbccd.abc..
..abbccdabbccdaabcc.
..abbccdabbccdabbcc.
..abbccdabbccdabbcd.
.gabbccdabbccdabbcdg
ghhbbccdabbccdabbcdg
ghhhhccdabbccdabcchg
gghhhhhhhhhhhhhhhhgg
.gggghhhhhhhhhhhgggg
...gggggggggggggggg.
"""

SIZE = 512
CELL = 18


def render(art):
    rows = [r for r in art.strip("\n").split("\n")]
    width = max(len(r) for r in rows) * CELL
    height = len(rows) * CELL
    ox = (SIZE - width) // 2
    oy = (SIZE - height) // 2 + 30
    pixels = bytearray(SIZE * SIZE * 4)

    # soft violet glow behind the art
    cx, cy, radius = SIZE / 2, SIZE / 2 + 20, SIZE * 0.46
    for y in range(SIZE):
        for x in range(SIZE):
            d = math.hypot(x - cx, y - cy) / radius
            if d < 1.0:
                a = int(70 * (1.0 - d) ** 2)
                i = (y * SIZE + x) * 4
                pixels[i:i + 4] = bytes((0x8B, 0x5C, 0xF6, a))

    for ry, row in enumerate(rows):
        for rx, ch in enumerate(row):
            if ch not in PALETTE:
                continue
            r, g, b = PALETTE[ch]
            for y in range(oy + ry * CELL, oy + (ry + 1) * CELL):
                for x in range(ox + rx * CELL, ox + (rx + 1) * CELL):
                    i = (y * SIZE + x) * 4
                    pixels[i:i + 4] = bytes((r, g, b, 255))
    return pixels


def png(pixels):
    raw = b"".join(b"\x00" + bytes(pixels[y * SIZE * 4:(y + 1) * SIZE * 4]) for y in range(SIZE))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for name, art in (("pf-anvil", ANVIL), ("pf-amethyst", AMETHYST)):
        (out / f"{name}.png").write_bytes(png(render(art)))
        print("wrote", out / f"{name}.png")


if __name__ == "__main__":
    main()
