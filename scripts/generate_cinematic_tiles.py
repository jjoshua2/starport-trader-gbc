#!/usr/bin/env python3
"""Generate original Starport Trader murals and ships as CGB 2bpp tiles."""
# SPDX-License-Identifier: GPL-2.0-or-later

import argparse
import random
from pathlib import Path

from PIL import Image, ImageDraw

TILE = 8
COLUMNS = 20
SPACE = (2, 4, 10)
PALETTES = (
    (SPACE, (5, 10, 20), (13, 20, 28), (26, 28, 31)),  # Starfield
    (SPACE, (13, 10, 22), (25, 18, 10), (31, 28, 18)),  # Lettering
    (SPACE, (3, 10, 16), (5, 20, 23), (16, 29, 28)),    # Planet
    (SPACE, (9, 7, 19), (17, 12, 26), (29, 20, 30)),   # Orbit
    (SPACE, (7, 10, 18), (13, 16, 24), (25, 23, 19)),   # Spaceport
    (SPACE, (6, 9, 18), (11, 18, 24), (28, 22, 13)),    # Instruments
)
GLYPHS = {
    "A": ("01110", "11011", "11011", "11111", "11011", "11011", "11011"),
    "D": ("11110", "11011", "11011", "11011", "11011", "11011", "11110"),
    "E": ("11111", "11000", "11000", "11110", "11000", "11000", "11111"),
    "O": ("01110", "11011", "11011", "11011", "11011", "11011", "01110"),
    "P": ("11110", "11011", "11011", "11110", "11000", "11000", "11000"),
    "R": ("11110", "11011", "11011", "11110", "11100", "11010", "11011"),
    "S": ("01111", "11000", "11000", "01110", "00011", "00011", "11110"),
    "T": ("11111", "00100", "00100", "00100", "00100", "00100", "00100"),
}


def field(height, seed):
    image = Image.new("L", (COLUMNS * TILE, height))
    draw = ImageDraw.Draw(image)
    rng = random.Random(seed)
    for _ in range(94):
        x, y = rng.randrange(1, 159), rng.randrange(1, height - 2)
        draw.point((x, y), rng.choice((1, 1, 1, 2, 2, 3)))
    for x, y in ((9, 50), (43, 70), (132, 12), (146, 30), (67, 53)):
        draw.line((x - 2, y, x + 2, y), 1)
        draw.line((x, y - 2, x, y + 2), 2)
        draw.point((x, y), 3)
    return image


def orbit_planet(image, cx, cy, radius):
    """Shaded banded planet, dithered terminator and an interrupted ring."""
    draw = ImageDraw.Draw(image)
    orbit = (cx - radius - 20, cy - 13, cx + radius + 23, cy + 15)
    draw.arc(orbit, 169, 342, 1)
    draw.arc((orbit[0], orbit[1] - 2, orbit[2], orbit[3] + 1), 194, 314, 2)
    for y in range(cy - radius, cy + radius + 1):
        for x in range(cx - radius, cx + radius + 1):
            dx, dy = x - cx, y - cy
            dist = dx * dx + dy * dy
            if dist > radius * radius or not (0 <= x < image.width):
                continue
            band = (y + dx // 5 + ((x + y) % 7 == 0)) % 17
            light = -dx - dy * 2 // 3
            color = 1 + (light > -2) + (light > 13 and band > 3)
            if light < -11 and (x + y) % 2 == 0:
                color = 0 if light < -25 else 1
            if dist >= (radius - 1) ** 2 and light > 6:
                color = 3
            image.putpixel((x, y), color)
    draw.arc(orbit, 7, 166, 2)
    draw.arc((orbit[0] - 2, orbit[1] - 3, orbit[2] + 1, orbit[3] + 2), 22, 150, 1)
    draw.arc(orbit, 25, 102, 3)


def spaceport(image, row):
    """Foreground hangar and dock arm on a low orbital silhouette."""
    draw = ImageDraw.Draw(image)
    y = row
    draw.polygon(((0, y - 4), (14, y - 10), (32, y - 10), (38, y - 4),
                  (52, y - 4), (62, y), (159, y), (159, y + 5),
                  (0, y + 5)), 1)
    draw.line((0, y - 4, 14, y - 10, 32, y - 10, 38, y - 4, 52, y - 4,
               62, y, 159, y), 2)
    draw.line((17, y - 10, 17, y - 20, 18, y - 25), 2)
    draw.point((18, y - 25), 3)
    draw.line((22, y - 10, 22, y - 18), 1)
    draw.rectangle((7, y - 5, 34, y - 2), 0)
    for x in (8, 13, 18, 23, 28, 33, 43, 49, 65, 76, 94, 115, 138, 153):
        lamp_y = y - 4 if x < 35 else y + 2
        draw.line((x, lamp_y, x + 1, lamp_y), 3)
    draw.line((0, y + 7, 38, y + 7, 45, y + 5, 159, y + 5), 2)


def word(draw, text, x, y):
    for offset, glyph in enumerate(text):
        for row, bits in enumerate(GLYPHS[glyph]):
            for col, bit in enumerate(bits):
                if bit == "0":
                    continue
                left, top = x + offset * 12 + col * 2, y + row * 2
                draw.rectangle((left + 1, top + 2, left + 3, top + 3), 1)
                draw.rectangle((left, top, left + 1, top + 1), 3 if row < 5 else 2)


def title_scene():
    image = field(96, seed=21)
    orbit_planet(image, 123, 60, 29)
    spaceport(image, 86)
    draw = ImageDraw.Draw(image)
    draw.polygon(((4, 8), (99, 8), (110, 19), (110, 30), (97, 47),
                  (4, 47)), 0)
    draw.line((4, 6, 98, 6, 111, 19), 1)
    draw.line((6, 47, 99, 47, 109, 37), 2)
    draw.line((6, 49, 74, 49), 1)
    word(draw, "STARPORT", 8, 10)
    word(draw, "TRADER", 8, 29)

    def palette(x, y):
        if y >= 80 or (x < 32 and y >= 56):
            return 5
        if (x < 112 and 8 <= y < 32) or (x < 80 and y < 48):
            return 2
        if x >= 88 and y >= 32:
            return 3
        if x >= 72 and y >= 48:
            return 4
        return 1

    return image, palette


def arrival_scene():
    image = field(112, seed=17)
    orbit_planet(image, 117, 47, 33)
    spaceport(image, 102)
    draw = ImageDraw.Draw(image)
    draw.line((9, 26, 9, 10, 31, 10), 2)
    draw.line((130, 10, 150, 10, 150, 25), 2)
    draw.line((9, 71, 9, 91, 30, 91), 2)
    draw.line((132, 91, 150, 91, 150, 76), 2)
    for x, y, length in ((27, 40, 15), (18, 67, 14), (42, 78, 8), (50, 51, 16)):
        draw.line((x, y, x + length, y - 3), 1)
        draw.point((x + length, y - 3), 3)

    def palette(x, y):
        if y >= 96 or (x < 32 and y >= 80):
            return 5
        if x in (8, 144) or y == 8:
            return 6
        if x >= 80 and 16 <= y < 80:
            return 3
        if y in (48, 56):
            return 4
        return 1

    return image, palette


def make_object(shape):
    image = Image.new("L", (24, 16))
    draw = ImageDraw.Draw(image)
    if shape == "freighter":
        draw.polygon(((1, 5), (6, 5), (6, 2), (13, 2), (16, 5), (20, 5),
                      (23, 8), (20, 10), (16, 10), (13, 13), (6, 13),
                      (6, 10), (1, 10)), 1)
        draw.polygon(((4, 6), (10, 6), (10, 3), (13, 3), (16, 6), (20, 6),
                      (22, 8), (17, 9), (14, 11), (10, 11), (10, 9), (4, 9)), 2)
        draw.line((10, 5, 13, 5, 16, 7, 21, 7), 3)
        draw.line((4, 7, 9, 7), 3)
        draw.line((4, 9, 8, 9), 1)
        draw.point((14, 9), 3)
    elif shape == "raider":
        draw.polygon(((0, 1), (9, 4), (15, 5), (23, 8), (15, 10), (9, 11),
                      (0, 14), (3, 10), (1, 8), (3, 6)), 1)
        draw.polygon(((2, 3), (11, 6), (19, 7), (22, 8), (12, 9), (3, 11),
                      (5, 8)), 2)
        draw.line((6, 5, 11, 7, 18, 7), 3)
        draw.point((13, 8), 3)
    elif shape == "patrol":
        draw.polygon(((2, 5), (7, 5), (9, 1), (14, 1), (17, 5), (21, 6),
                      (23, 8), (20, 10), (17, 10), (14, 14), (9, 14),
                      (7, 10), (2, 10)), 1)
        draw.polygon(((3, 6), (10, 6), (11, 2), (14, 2), (16, 6), (21, 7),
                      (22, 8), (17, 9), (14, 12), (11, 12), (10, 9), (3, 9)), 2)
        draw.line((10, 7, 15, 7, 17, 8, 21, 8), 3)
        draw.point((12, 11), 3)
    else:
        draw.polygon(((1, 4), (8, 4), (8, 2), (16, 2), (18, 5), (22, 6),
                      (23, 8), (22, 10), (18, 11), (16, 13), (8, 13),
                      (8, 11), (1, 11)), 1)
        draw.rectangle((6, 5, 17, 10), 2)
        draw.rectangle((10, 4, 15, 5), 2)
        draw.line((8, 6, 16, 6, 20, 7, 22, 7), 3)
        draw.line((3, 6, 5, 6), 3)
        draw.line((11, 9, 16, 9), 1)
    return image


def exhaust(length):
    image = Image.new("L", (8, 8))
    draw = ImageDraw.Draw(image)
    draw.line((7 - length, 3, 7, 3), 1)
    draw.line((8 - length, 4, 7, 4), 2)
    draw.line((6, 3, 7, 3), 3)
    return image


def beam():
    image = Image.new("L", (16, 8))
    draw = ImageDraw.Draw(image)
    draw.line((1, 4, 14, 4), 2)
    draw.line((7, 3, 14, 3), 3)
    draw.line((12, 2, 14, 1), 1)
    draw.point((14, 6), 1)
    return image


def courier_wreck():
    image = Image.new("L", (24, 16))
    draw = ImageDraw.Draw(image)
    # Twin cargo pods, a detached nose panel, and a buckled drive housing.
    draw.polygon(((1, 5), (5, 4), (8, 1), (12, 1), (12, 3), (16, 3),
                  (17, 6), (20, 6), (19, 8), (21, 9), (16, 12),
                  (11, 12), (9, 14), (6, 13), (5, 10), (1, 10)), 1)
    draw.polygon(((3, 6), (7, 5), (9, 2), (11, 2), (11, 4), (15, 4),
                  (16, 7), (18, 7), (17, 9), (15, 10), (11, 10),
                  (8, 12), (6, 11), (6, 9), (3, 9)), 2)
    draw.line((3, 7, 8, 7, 11, 5, 14, 5), 3)
    draw.line((6, 11, 8, 12, 11, 10), 3)
    draw.line((14, 10, 14, 8, 12, 8, 13, 6), 0)
    draw.line((3, 4, 3, 2), 2)
    draw.point((3, 2), 3)
    draw.point((22, 5), 1)
    draw.line((22, 11, 23, 12), 2)
    return image


def corsair_flagship():
    image = Image.new("L", (24, 16))
    draw = ImageDraw.Draw(image)
    # Wide swept armor with two forward outriggers and a recessed bridge.
    draw.polygon(((0, 6), (4, 4), (7, 5), (12, 0), (21, 1), (17, 4),
                  (23, 7), (23, 8), (17, 11), (21, 14), (12, 15),
                  (7, 10), (4, 11), (0, 9)), 1)
    draw.polygon(((2, 6), (7, 6), (13, 2), (18, 2), (15, 5),
                  (22, 7), (22, 8), (14, 10), (17, 13), (13, 13),
                  (8, 9), (2, 9)), 2)
    draw.line((4, 7, 11, 7, 15, 6, 19, 7), 3)
    draw.line((11, 7, 13, 8, 18, 8), 3)
    draw.point((19, 2), 3)
    draw.point((19, 13), 3)
    draw.line((1, 7, 2, 7), 3)
    draw.line((1, 9, 2, 9), 2)
    return image


def transponder(extended):
    image = Image.new("L", (8, 8))
    draw = ImageDraw.Draw(image)
    draw.line((3, 2, 3, 4), 2)
    draw.line((2, 3, 4, 3), 2)
    draw.point((3, 3), 3)
    if extended:
        draw.point(((0, 3), (3, 0), (6, 3), (3, 6)), 2)
        draw.point(((1, 1), (5, 1), (1, 5), (5, 5)), 1)
    return image


def sprite_images():
    return [make_object(shape) for shape in ("freighter", "raider", "patrol", "hauler")] + [
        exhaust(4), exhaust(7), beam()
    ]


def pack_tile(tile):
    result = []
    for row in range(TILE):
        low = high = 0
        for col in range(TILE):
            pixel = tile.getpixel((col, row))
            low = low * 2 + (pixel & 1)
            high = high * 2 + (pixel >> 1)
        result.extend((low, high))
    return tuple(result)


def pack_sprites(images):
    packed = []
    for image in images:
        for y in range(0, image.height, TILE):
            for x in range(0, image.width, TILE):
                packed.extend(pack_tile(image.crop((x, y, x + TILE, y + TILE))))
    return packed


def pack_scene(image, palette):
    data, tiles, attrs = {}, [], []
    for y in range(0, image.height, TILE):
        for x in range(0, image.width, TILE):
            bits = pack_tile(image.crop((x, y, x + TILE, y + TILE)))
            tiles.append(data.setdefault(bits, len(data)))
            attrs.append(8 | palette(x, y))  # Use CGB VRAM bank 1.
    assert len(data) < 224  # Room for sprite patterns in the signed tile overlap.
    return [byte for tile in data for byte in tile], tiles, attrs


def c_array(name, values):
    lines = [
        "    " + ", ".join(f"0x{value:02x}" for value in values[i:i + 16]) + ","
        for i in range(0, len(values), 16)
    ]
    return f"static const uint8_t {name}[{len(values)}] = {{\n" + "\n".join(lines) + "\n};\n"


def preview(image, palette, path):
    rgb = Image.new("RGB", image.size)
    for y in range(image.height):
        for x in range(image.width):
            colors = PALETTES[palette(x // TILE * TILE, y // TILE * TILE) - 1]
            rgb.putpixel((x, y), tuple(value * 255 // 31 for value in colors[image.getpixel((x, y))]))
    rgb.resize((image.width * 3, image.height * 3), Image.Resampling.NEAREST).save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-dir", type=Path, help="optional PNG output directory")
    args = parser.parse_args()
    output = ["/* Generated by scripts/generate_cinematic_tiles.py. GPL-2.0-or-later. */\n"]
    if args.preview_dir:
        args.preview_dir.mkdir(parents=True, exist_ok=True)
    for name, scene in (("title", title_scene), ("arrival", arrival_scene)):
        image, palette = scene()
        data, tiles, attrs = pack_scene(image, palette)
        output.extend(c_array(f"{name}_{key}", value) for key, value in (
            ("patterns", data), ("tiles", tiles), ("attrs", attrs)
        ))
        if args.preview_dir:
            preview(image, palette, args.preview_dir / f"{name}.png")
    output.append(c_array("object_patterns", pack_sprites(sprite_images())))
    output.append(c_array("courier_patterns", pack_sprites([courier_wreck()])))
    output.append(c_array("corsair_patterns", pack_sprites([corsair_flagship()])))
    output.append(c_array("transponder_patterns", pack_sprites([transponder(False), transponder(True)])))
    (Path(__file__).resolve().parents[1] / "src/cinematic_tiles.h").write_text("\n".join(output))


if __name__ == "__main__":
    main()
