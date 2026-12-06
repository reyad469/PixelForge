#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# PixelForge - generates the built-in "PixelForge" icon theme: original 24px line icons drawn for PixelForge.
# Pure standard library.
#
# Usage: python tools/pixelforge/generate_icon_theme.py launcher/resources/pixelforge_icons

import sys
from pathlib import Path

INK = "#E9E5F7"      # line colour on dark surfaces
ACCENT = "#A78BFA"   # secondary detail
GREEN = "#4ADE80"
RED = "#F87171"
AMBER = "#FBBF24"
VIOLET = "#8B5CF6"


def line(d, colour=INK, width=1.8):
    return f'<path d="{d}" fill="none" stroke="{colour}" stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"/>'


def circle(cx, cy, r, colour=INK, fill="none", width=1.8):
    stroke = f' stroke="{colour}" stroke-width="{width}"' if colour else ""
    return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{fill}"{stroke}/>'


def rect(x, y, w, h, rx, colour=INK, fill="none"):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{colour}" stroke-width="1.8"/>'


FOLDER = "M3 7.5a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"
GEAR_RAYS = "M12 2.8v2.6M12 18.6v2.6M5.5 5.5l1.8 1.8M16.7 16.7l1.8 1.8M2.8 12h2.6M18.6 12h2.6M5.5 18.5l1.8-1.8M16.7 7.3l1.8-1.8"
CAMERA = [line("M4 8.5h3l1.8-2.8h6.4L17 8.5h3v10.5H4z"), circle(12, 13.5, 3.4)]
PALETTE = [line("M12 3.2a8.8 8.8 0 1 0 0 17.6c1 0 1.6-.7 1.6-1.5 0-.5-.2-.9-.5-1.2-.3-.3-.5-.7-.5-1.2 0-.9.7-1.5 1.6-1.5h1.9a4.8 4.8 0 0 0 4.8-4.8c0-4.1-4-7.4-8.9-7.4z"),
           circle(7.6, 11.2, 1.1, None, ACCENT), circle(9.6, 7.4, 1.1, None, ACCENT), circle(14.4, 7.4, 1.1, None, ACCENT)]

ICONS = {
    "about": [circle(12, 12, 8.8), line("M12 11v5.2"), line("M12 7.8h.01", width=2.4)],
    "accounts": [circle(12, 8.2, 3.6), line("M5 20c.4-3.6 3.3-5.8 7-5.8s6.6 2.2 7 5.8")],
    "appearance": PALETTE,
    "cat": PALETTE,
    "bug": [line("M8 10.5a4 4 0 0 1 8 0v3.5a4 4 0 0 1-8 0z"), line("M10 6.8 8.6 5.2M14 6.8l1.4-1.6"),
            line("M4 12.5h4M16 12.5h4M5 18l3-1.6M19 18l-3-1.6M5 7.4l3 1.6M19 7.4l-3 1.6"), line("M12 10.5v7.5", ACCENT)],
    "centralmods": [line(FOLDER), line("M12 10.2l3 1.5v3L12 16.2l-3-1.5v-3z", ACCENT)],
    "viewfolder": [line(FOLDER), line("M3 10h18", ACCENT)],
    "checkupdate": [line("M19.8 12a7.8 7.8 0 0 1-13.9 4.9M4.2 12a7.8 7.8 0 0 1 13.9-4.9"), line("M18.4 3.6v3.8h-3.8M5.6 20.4v-3.8h3.8", ACCENT)],
    "refresh": [line("M19.8 12.6a7.8 7.8 0 1 1-2.4-6.3"), line("M19.6 4.4v4.4h-4.4", ACCENT)],
    "copy": [rect(8.5, 8.5, 11.5, 11.5, 2.2), line("M15.5 8.5V6a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v7.5a2 2 0 0 0 2 2h2.5")],
    "coremods": [line("M12 3.2l7.8 4.4v8.8L12 20.8l-7.8-4.4V7.6z"), line("M4.2 7.6 12 12l7.8-4.4M12 12v8.8", ACCENT)],
    "minecraft": [rect(4, 4, 16, 16, 2.6), line("M4 9.5h16", ACCENT), line("M8.5 9.5v2.2M13 9.5v3.4M16.5 9.5v1.6", ACCENT)],
    "custom-commands": [rect(3.2, 5, 17.6, 14, 2.4), line("M7.4 10l2.8 2-2.8 2", ACCENT), line("M12.6 15h4")],
    "datapacks": [line("M12 3.6 3.6 8.2 12 12.8l8.4-4.6z"), line("M3.6 12.2 12 16.8l8.4-4.6", ACCENT), line("M3.6 16 12 20.6l8.4-4.6", ACCENT)],
    "delete": [line("M4.5 7h15M10 11v6M14 11v6"), line("M6.5 7l.9 12.2a1.8 1.8 0 0 0 1.8 1.6h5.6a1.8 1.8 0 0 0 1.8-1.6L17.5 7"), line("M9.5 7V4.6h5V7")],
    "export": [line("M12 14.5V3.6M8 7.4l4-3.8 4 3.8", ACCENT), line("M5 12.5v5.8A1.8 1.8 0 0 0 6.8 20h10.4a1.8 1.8 0 0 0 1.8-1.8v-5.8")],
    "externaltools": [line("M14.6 6.1a4 4 0 0 0-5.2 5.2L3.8 16.9a1.6 1.6 0 0 0 2.3 2.3l5.6-5.6a4 4 0 0 0 5.2-5.2l-2.5 2.5-2.3-.4-.4-2.3z")],
    "help": [circle(12, 12, 8.8), line("M9.6 9.6a2.5 2.5 0 1 1 3.4 2.3c-.6.3-1 .9-1 1.6v.5"), line("M12 17h.01", width=2.4)],
    "instance-settings": [line("M4 7.5h9M17.5 7.5H20M4 16.5h3.5M12 16.5h8"), circle(15.2, 7.5, 2.2, ACCENT), circle(9.8, 16.5, 2.2, ACCENT)],
    "settings": [circle(12, 12, 3), circle(12, 12, 6.4), line(GEAR_RAYS)],
    "java": [line("M5 10.5h12v4.2a5.2 5.2 0 0 1-5.2 5.2H10.2A5.2 5.2 0 0 1 5 14.7z"), line("M17 11.5h1.4a2.4 2.4 0 0 1 0 4.8H17"),
             line("M9.2 3.4c-1 1.4 1 2.4 0 3.8M13 3.4c-1 1.4 1 2.4 0 3.8", ACCENT)],
    "language": [circle(12, 12, 8.8), line("M3.2 12h17.6", ACCENT), line("M12 3.2c2.4 2.6 3.6 5.5 3.6 8.8s-1.2 6.2-3.6 8.8c-2.4-2.6-3.6-5.5-3.6-8.8S9.6 5.8 12 3.2z")],
    "launch": [f'<path d="M8 5.4v13.2L18.8 12z" fill="{INK}" stroke="{INK}" stroke-width="1.8" stroke-linejoin="round"/>'],
    "loadermods": [line("M9 3.4v4.4M15 3.4v4.4", ACCENT), line("M6 7.8h12v3a6 6 0 0 1-12 0z"), line("M12 16.8v3.8")],
    "log": [line("M6.5 3.5h8.5l3.5 3.5v13.5h-12z"), line("M15 3.5V7h3.5"), line("M9.2 11.5h6.4M9.2 15h6.4M9.2 8h2.6", ACCENT)],
    "notes": [line("M5.5 4h9l4 4v12h-13z"), line("M8.8 10.5h6.4M8.8 14h4.4", ACCENT)],
    "new": [rect(4, 4, 16, 16, 4.2), line("M12 8.2v7.6M8.2 12h7.6", ACCENT)],
    "news": [line("M5 5.2h10.8v14H7.2A2.2 2.2 0 0 1 5 17z"), line("M15.8 9h3.2v8a2.2 2.2 0 0 1-2.2 2.2"), line("M8 9h4.8M8 12.6h4.8M8 16h3", ACCENT)],
    "proxy": [circle(12, 5.2, 2.2), circle(5.2, 18.8, 2.2), circle(18.8, 18.8, 2.2), line("M12 7.4v4.2l-5.4 5.4M12 11.6l5.4 5.4", ACCENT)],
    "rename": [line("M4.5 19.5h4L19 9l-4-4L4.5 15.5z"), line("M13.2 6.8l4 4", ACCENT)],
    "resourcepacks": [rect(3.2, 5, 17.6, 14, 2.4), circle(8.6, 10, 1.6, ACCENT), line("M20.8 15.2l-5-5-8.6 8.8")],
    "screenshots": CAMERA,
    "screenshot-placeholder": CAMERA,
    "server": [rect(4, 4, 16, 7, 2), rect(4, 13, 16, 7, 2), line("M8 7.5h.01M8 16.5h.01", ACCENT, 2.4)],
    "shaderpacks": [line("M11.5 3.6l1.8 5.1 5.1 1.8-5.1 1.8-1.8 5.1-1.8-5.1-5.1-1.8 5.1-1.8z"), line("M18 14.8l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8z", ACCENT)],
    "shortcut": [line("M14 4h6v6M20 4l-8.5 8.5", ACCENT), line("M18 14.2v4A1.8 1.8 0 0 1 16.2 20H5.8A1.8 1.8 0 0 1 4 18.2V7.8A1.8 1.8 0 0 1 5.8 6h4")],
    "star": [line("M12 3.6l2.6 5.2 5.8.9-4.2 4.1 1 5.8-5.2-2.8-5.2 2.8 1-5.8-4.2-4.1 5.8-.9z")],
    "tag": [line("M3.6 11.6V4.4a.8.8 0 0 1 .8-.8h7.2l8.8 8.8-8 8z"), circle(8, 8, 1.5, ACCENT)],
    "worlds": [line("M3.6 6.4l5.6-2 5.6 2 5.6-2v13.2l-5.6 2-5.6-2-5.6 2z"), line("M9.2 4.4v13.2M14.8 6.4v13.2", ACCENT)],
    "status-good": [circle(12, 12, 9, None, GREEN), line("M8 12.2l2.7 2.7L16 9.6", "#0B0A12", 2.2)],
    "status-bad": [circle(12, 12, 9, None, RED), line("M9 9l6 6M15 9l-6 6", "#0B0A12", 2.2)],
    "status-yellow": [circle(12, 12, 9, None, AMBER), line("M12 7.5v5.5", "#0B0A12", 2.2), line("M12 16.4h.01", "#0B0A12", 2.8)],
    "status-running": [circle(12, 12, 9, None, GREEN), f'<path d="M10 8.2v7.6l6-3.8z" fill="#0B0A12"/>'],
    "status-linked": [circle(12, 12, 9, None, VIOLET), line("M10.4 13.6l3.2-3.2M9.3 11.4l-1 1a2.1 2.1 0 0 0 3 3l1-1M14.7 12.6l1-1a2.1 2.1 0 0 0-3-3l-1 1", "#FFFFFF", 1.6)],
    "status-locked": [circle(12, 12, 9, None, VIOLET), rect(8.6, 11, 6.8, 5.4, 1.2, "#FFFFFF"), line("M10 11V9.6a2 2 0 0 1 4 0V11", "#FFFFFF", 1.6)],
}


def main():
    out = Path(sys.argv[1])
    (out / "scalable").mkdir(parents=True, exist_ok=True)
    names = sorted(ICONS)
    for name in names:
        body = "".join(ICONS[name])
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24">{body}</svg>\n'
        (out / "scalable" / f"{name}.svg").write_text(svg, encoding="utf-8", newline="\n")
    (out / "index.theme").write_text(
        "[Icon Theme]\nName=PixelForge\nComment=Line icons drawn for PixelForge\nInherits=multimc\nDirectories=scalable\n\n"
        "[scalable]\nSize=48\nType=Scalable\nMinSize=16\nMaxSize=256\n", encoding="utf-8", newline="\n")
    files = "".join(f"        <file>scalable/{n}.svg</file>\n" for n in names)
    (out / "pixelforge_icons.qrc").write_text(
        '<!DOCTYPE RCC>\n<RCC version="1.0">\n    <qresource prefix="/icons/pixelforge">\n        <file>index.theme</file>\n'
        + files + "    </qresource>\n</RCC>\n", encoding="utf-8", newline="\n")
    print(len(names), "icons written to", out)


if __name__ == "__main__":
    main()
