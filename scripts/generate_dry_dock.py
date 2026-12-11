#!/usr/bin/env python3
"""Shipyard B. Compose the 64x96 bay and native 2bpp UI strips."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import random
import re

from PIL import Image, ImageDraw
from generate_hangar_tiles import HULLS, draw_hull, tile_rows

SRC = Path(__file__).resolve().parents[1] / "src"

def hull(w, h, n=1):
    s = HULLS[n]
    px = Image.new('L', (w, h))
    d = ImageDraw.Draw(px)
    x, y = zip(*s.outline)
    sc = min((w - 1) / (max(x) - min(x)), (h - 1) / (max(y) - min(y)))

    def at(p):
        return (round((w - 1) / 2 + (p[0] - (min(x) + max(x)) / 2) * sc), round((h - 1) / 2 + (p[1] - (min(y) + max(y)) / 2) * sc))
    draw_hull(d, s, at)
    return px

def bay(n):
    w, h = (64, 96)
    v = Image.new('L', (w, h))
    d = ImageDraw.Draw(v)
    rng = random.Random(179)
    pa = [[2] * 8 for _ in range(12)]

    def band(x, y, a, b, p):
        for row in pa[y // 8:b // 8]:
            row[x // 8:a // 8] = [p] * ((a - x) // 8)

    def box(x, y, a, b, c=1):
        d.rectangle((x, y, a, b), c)

    def bar(x, y, a, c=1):
        d.line((x, y, a, y), c)

    def wire(x, y, b, c=1):
        d.line((x, y, x, b), c)

    def line(x, y, a, b, c=1):
        d.line((x, y, a, b), c)

    def stripe(x, y, b):
        for xx in range(x, b - 3, 5):
            line(xx, y + 2, xx + 2, y, 3)
            line(xx + 1, y + 2, xx + 3, y, 2)

    def crate(x, y, z):
        box(x, y, x + z, y + z, 0)
        d.rectangle((x + 1, y + 1, x + z - 1, y + z - 1), 1, 2)
        bar(x + 1, y + 1, x + z - 1, 3)
        line(x + 2, y + z - 2, x + z - 2, y + 2, 2)

    def planet(x, y, r):
        d.ellipse((x - r, y - r, x + r, y + r), fill=1, outline=2)
        for dy in range(-r, r):
            dist = int((r * r - dy * dy) ** 0.5)
            for dx in range(-dist, dist + 1):
                m = dy + dx // 3
                if dx < -dist // 4 + int(dy * 0.3) or dy < -r * 0.65:
                    d.point((x + dx, y + dy), 3 if m in [-r, -r + 1, -r // 2, 0, 1] or dx < -dist + 2 else 2)
        line(x - r - 6, y + r // 2 + 2, x + r + 6, y - r // 2 - 2, 3)

    def place(x, y, w, h):
        t = hull(w, h, n)
        mask = t.point(lambda v: 255 if v else 0)
        for a, b in [(0, 1), (1, 0), (-1, 0), (0, -1)]:
            v.paste(0, (x + a, y + b, x + w + a, y + h + b), mask)
        v.paste(t, (x, y), mask)

    def stars(z):
        for i in range(w * z // 68):
            d.point((rng.randrange(w), rng.randrange(z)), rng.choice((1, 1, 2, 3)))

    def deck(y):
        box(0, y, w - 1, h - 1)
        bar(0, y, w - 1, 2)
        bar(0, y + 1, w - 1, 0)
        for x in range(-8, w + 24, 12):
            line(x, y + 2, x + (x - w // 2) // 4, h - 1, 0)
        for x in range(3, w - 4, 16):
            bar(x, y + 2, x + 4, 3)
        d.ellipse((w // 2 - w // 4, y + 1, w // 2 + w // 4, y + 4), fill=0)

    def truss(x, y, l):
        box(x, y, x + 6, y + l, 0)
        wire(x, y, y + l, 2)
        wire(x + 6, y, y + l, 2)
        for r in range(y, y + l - 5, 8):
            line(x + 1, r, x + 5, r + 4, 1)
            line(x + 5, r + 4, x + 2, r + 7, 1)
            bar(x + 1, r, x + 5, 2)
            d.point((x + 2, r), 3)

    def crane(x, y, L):
        box(x, y, x + 10, y + 3, 1)
        bar(x, y, x + 10, 2)
        bar(x + 2, y + 2, x + 6, 3)
        wire(x + 3, y + 4, y + L)
        wire(x + 7, y + 4, y + L)
        box(x + 2, y + L, x + 8, y + L + 3, 2)
        bar(x + 3, y + L + 1, x + 6, 3)
        wire(x + 5, y + L + 4, y + L + 6, 2)
        bar(x + 5, y + L + 7, x + 7, 2)
        d.point((x + 8, y + L + 6), 3)
    # Orbital skyline behind the two brass towers.
    stars(54)
    band(8, 8, w - 8, 40, 4)
    planet(w // 2 + 6, 22, 12)
    band(0, 0, 8, h, 3)
    band(w - 8, 0, w, h, 3)
    for x in [1, w - 8]:
        truss(x, 0, h - 18)
    for x in range(9, w - 10, 4):
        y = rng.randint(30, 45)
        box(x, y, x + 3, 54, 1)
        bar(x, y, x + 2, 2)
        wire(x + 1, y - 3, y)
        d.point((x + 1, y - 3), 3)
        for t in range(y + 2, 52, 3):
            bar(x + 1, t, x + 2, rng.choice([1, 2, 3]))
    deck(h - 18)
    bar(0, 1, w, 2)
    bar(0, 2, w, 1)
    crane(10, 1, 12)
    crane(w - 18, 1, 23)
    for x in [w // 2 - 8, w // 2 + 7]:
        wire(x, 1, 7, 1)
        bar(x - 2, 8, x + 2, 3)
    # Only these six by four tiles vary with the owned hull.
    band(8, 48, w - 8, h - 16, 5)
    for x in [12, w - 15]:
        wire(x, 43, h - 19)
        wire(x + 1, 47, h - 19, 2)
        bar(x - 3, 43, x + 3, 2)
        bar(x - 2, 44, x + 2, 3)
    for y in range(54, h - 17, 6):
        bar(8, y, 12, 2)
        bar(w - 14, y, w - 10, 2)
    bar(11, 54, w - 10, 2)
    bar(18, 55, 27, 3)
    place(11, h - 45, w - 22, 24)
    band(0, h - 16, 16, h, 3)
    band(w - 16, h - 16, w, h, 3)
    crate(0, h - 16, 10)
    crate(w - 10, h - 18, 9)
    crate(w - 18, h - 12, 8)
    box(0, h - 5, w, h, 0)
    stripe(0, h - 4, 16)
    stripe(w - 16, h - 4, w)
    bar(16, h - 5, w - 17, 2)
    bar(25, h - 3, w - 26, 1)
    return (v, pa)

def strips(font):
    def label(width, text, offset=3, step=6, ink=3, image=None):
        image = image or Image.new("L", (width, 8))
        assert offset + len(text) * step <= width
        for i, char in enumerate(text):
            start = (ord(char) - 32) * 8
            for y, mask in enumerate(font[start:start + 8]):
                for x in range(6):
                    if mask & (128 >> x):
                        image.putpixel((offset + i * step + x, y), ink)
        return image

    for text in ("Fill fuel", "Repair hull", "Buy ship", "Buy equipment", "Sell equipment", "Crew"):
        yield label(96, text, 9)
    arrow = Image.new("L", (8, 8))
    for i in range(4):
        ImageDraw.Draw(arrow).line((2 + i, i, 2 + i, 6 - i), 2)
    yield arrow
    shortcuts = label(160, "R: Service", 0, 7, 2)
    yield label(160, "SEL: Gear", 97, 7, 2, shortcuts)
    title = label(88, "SHIPYARD", step=8)
    for i in (72, 77, 82):
        for x in (i, i + 1):
            ImageDraw.Draw(title).line((x, 6, x + 5, 1), 1)
    yield title
    for text in ("Cargo", "Fuel", "Hull"):
        yield label(40, text, ink=2)
    # Left cap, repeatable center, right cap. One-pixel fill increments.
    for start, width in ((4, 4), (0, 8), (0, 2)):
        for count in range(width + 1):
            meter = Image.new("L", (8, 8))
            for x in range(start, start + width):
                for y in (2, 5):
                    meter.putpixel((x, y), 1)
                if x < start + count:
                    meter.putpixel((x, 3), 3)
                    meter.putpixel((x, 4), 2)
            yield meter
    rule = Image.new("L", (8, 8))
    ImageDraw.Draw(rule).line((0, 0, 7, 0), 1)
    yield rule

def array(name, rows, ctype="uint8_t"):
    lines = [f"static const {ctype} {name}={{"]
    lines.extend("    " + ",".join(map(str, row)) + "," for row in rows)
    return "\n".join(lines + ["};\n"])

def generate():
    source = (SRC / "ui_font_tiles.h").read_text()
    raw = bytes(map(int, re.findall(r"\d+", source.split("ui_font_tiles[1520u]={")[1].split("};")[0])))
    font = raw[::2]
    assert len(font) == 760 and raw[1::2] == font and all(v & 3 == 0 for v in font)
    scenes = [bay(i) for i in range(len(HULLS))]
    shared, patch, colors = [], [], []
    for i, (image, attrs) in enumerate(scenes):
        assert attrs == scenes[0][1]
        tiles = list(tile_rows(image))
        common = [t for j, t in enumerate(tiles) if attrs[j // 8][j % 8] != 5]
        if i:
            assert common == shared
        shared = common
        patch.extend(t for j, t in enumerate(tiles) if attrs[j // 8][j % 8] == 5)
        colors.append(["RGB(1,4,9)"] + [f"RGB({r},{g},{b})" for r, g, b in HULLS[i].colors])
    assert len(shared) == 72 and len(patch) == 10 * 24
    common_ids, ship_ids = iter(range(72)), iter(range(72, 96))
    ids = [[next(ship_ids if a == 5 else common_ids) for a in row] for row in attrs]
    art = [t for strip in strips(font) for t in tile_rows(strip)]
    assert len(art) == 137
    header = "/* Generated by scripts/generate_dry_dock.py. GPL-2.0-or-later. */\n"
    header += array("bay_shared[]", shared) + array("bay_hulls[]", patch)
    header += array("bay_colors[]", colors, "palette_color_t")
    header += array("bay_map[]", ids)
    header += array("bay_attrs[]", [[8 | a for a in row] for row in attrs])
    header += array("bay_controls[]", art)
    (SRC / "dry_dock_tiles.h").write_text(header)
    (SRC / "dry_dock_font.h").write_text(
        "/* Generated by scripts/generate_dry_dock.py. GPL-2.0-or-later. */\n" +
        array("yard_font[]", [font[i:i+8] for i in range(0, len(font), 8)]))

if __name__ == "__main__":
    generate()
