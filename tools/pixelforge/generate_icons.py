#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# PixelForge - generates the PixelForge application icon (SVG, PNG and ICO) from one shape definition.
# Pure standard library: no image libraries required.
#
# Usage: python tools/pixelforge/generate_icons.py <program_info dir> <app id> <binary name>

import struct
import sys
import zlib
from pathlib import Path

GRID = 32  # design grid units across the icon

# Background: rounded square with a subtle vertical gradient
BG_TOP = (0x1E, 0x18, 0x32)
BG_BOTTOM = (0x0B, 0x0A, 0x12)
BORDER = (0x30, 0x2A, 0x40)
BG_RECT = (1.0, 1.0, 31.0, 31.0)
BG_RADIUS = 7.0

# The mark: a pixel-built anvil with sparks. (x0, y0, x1, y1, colour) in grid units.
BLOCKS = [
    (4, 13, 7, 15, (0xA7, 0x8B, 0xFA)),  # horn
    (7, 13, 27, 16, (0xA7, 0x8B, 0xFA)),  # top face
    (10, 16, 24, 18, (0x8B, 0x5C, 0xF6)),  # body
    (13, 18, 21, 22, (0x8B, 0x5C, 0xF6)),  # waist
    (10, 22, 24, 24, (0x7C, 0x3A, 0xED)),  # foot
    (8, 24, 26, 27, (0x6D, 0x28, 0xD9)),  # base
    (18, 8, 20, 10, (0xF5, 0xF3, 0xFF)),  # sparks
    (22, 5, 24, 7, (0xC4, 0xB5, 0xFD)),
    (25, 9, 26, 10, (0xA7, 0x8B, 0xFA)),
]


def hexc(c):
    return "#%02X%02X%02X" % c


def svg():
    x0, y0, x1, y1 = BG_RECT
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" width="256" height="256">',
        "  <title>PixelForge</title>",
        "  <defs>",
        '    <linearGradient id="bg" x1="0" y1="0" x2="0" y2="1">',
        f'      <stop offset="0" stop-color="{hexc(BG_TOP)}"/>',
        f'      <stop offset="1" stop-color="{hexc(BG_BOTTOM)}"/>',
        "    </linearGradient>",
        "  </defs>",
        f'  <rect x="{x0}" y="{y0}" width="{x1 - x0}" height="{y1 - y0}" rx="{BG_RADIUS}" fill="url(#bg)"'
        f' stroke="{hexc(BORDER)}" stroke-width="0.5"/>',
    ]
    for bx0, by0, bx1, by1, c in BLOCKS:
        parts.append(f'  <rect x="{bx0}" y="{by0}" width="{bx1 - bx0}" height="{by1 - by0}" fill="{hexc(c)}"/>')
    parts.append("</svg>")
    return "\n".join(parts) + "\n"


def inside_rounded(x, y):
    x0, y0, x1, y1 = BG_RECT
    r = BG_RADIUS
    if x < x0 or x > x1 or y < y0 or y > y1:
        return False
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def border_dist(x, y):
    """Distance from the rounded-rect outline (approximate, used for the 0.5 unit border)."""
    x0, y0, x1, y1 = BG_RECT
    r = BG_RADIUS
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return abs(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 - r)


def sample(x, y):
    """Colour (r, g, b, a) of the icon at grid coordinate (x, y)."""
    for bx0, by0, bx1, by1, c in BLOCKS:
        if bx0 <= x < bx1 and by0 <= y < by1:
            return (*c, 255)
    if not inside_rounded(x, y):
        return (0, 0, 0, 0)
    if border_dist(x, y) <= 0.25:
        return (*BORDER, 255)
    t = (y - BG_RECT[1]) / (BG_RECT[3] - BG_RECT[1])
    return tuple(round(a + (b - a) * t) for a, b in zip(BG_TOP, BG_BOTTOM)) + (255,)


def render(size, ss=4):
    rows = []
    scale = GRID / size
    for py in range(size):
        row = bytearray()
        for px in range(size):
            acc = [0, 0, 0, 0]
            for sy in range(ss):
                for sx in range(ss):
                    r, g, b, a = sample((px + (sx + 0.5) / ss) * scale, (py + (sy + 0.5) / ss) * scale)
                    acc[0] += r * a
                    acc[1] += g * a
                    acc[2] += b * a
                    acc[3] += a
            n = ss * ss
            alpha = acc[3] / n
            if acc[3]:
                row += bytes((round(acc[0] / acc[3]), round(acc[1] / acc[3]), round(acc[2] / acc[3]), round(alpha)))
            else:
                row += b"\0\0\0\0"
        rows.append(bytes(row))
    return rows


def png(size):
    rows = render(size)
    raw = b"".join(b"\0" + r for r in rows)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw, 9))
        + chunk(b"IEND", b"")
    )


def ico(sizes):
    images = [png(s) for s in sizes]
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    entries = b""
    for s, data in zip(sizes, images):
        dim = 0 if s >= 256 else s
        entries += struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    return header + entries + b"".join(images)


def main():
    out = Path(sys.argv[1])
    app_id = sys.argv[2]
    binary = sys.argv[3]
    (out / f"{app_id}.svg").write_text(svg(), encoding="utf-8")
    (out / f"{app_id}_256.png").write_bytes(png(256))
    (out / f"{binary}.ico").write_bytes(ico([16, 24, 32, 48, 64, 128, 256]))


if __name__ == "__main__":
    main()
