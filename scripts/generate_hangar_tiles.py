#!/usr/bin/env python3
"""Draw the original ship catalog and pack it as Game Boy Color tiles."""
# SPDX-License-Identifier: GPL-2.0-or-later

import argparse
from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageDraw

from generate_cinematic_tiles import TILE, pack_tile


WIDTH, HEIGHT = 64, 56
FLIGHT_WIDTH, FLIGHT_HEIGHT = 24, 16
DARK = (1, 4, 9)


@dataclass(frozen=True)
class Hull:
    name: str
    colors: tuple
    outline: tuple
    panels: tuple
    glass: tuple
    drives: tuple


# Catalog order follows st_shiptypes. The hulls share a scale grid and face
# right. The outlines and panel artwork are drawn for these native tiles.
HULLS = (
    Hull("Flea", ((5, 12, 16), (11, 21, 22), (24, 31, 27)),
         ((14, 21), (24, 17), (45, 19), (53, 26), (52, 33), (40, 38), (19, 37), (12, 31)),
         (((15, 25), (23, 22), (24, 31), (20, 34), (15, 30)),
          ((28, 32), (47, 30), (40, 35), (28, 36))),
         ((35, 21), (44, 22), (49, 27), (37, 27)), ((13, 29),)),
    Hull("Gnat", ((6, 13, 19), (11, 21, 28), (22, 30, 31)),
         ((8, 14), (19, 14), (29, 22), (48, 22), (57, 27), (52, 32),
          (31, 34), (22, 42), (9, 42), (14, 30), (14, 23)),
         (((11, 16), (18, 16), (27, 23), (22, 25), (15, 22)),
          ((15, 34), (25, 32), (29, 34), (21, 39), (12, 39))),
         ((34, 25), (48, 24), (53, 27), (43, 28)), ((15, 26),)),
    Hull("Firefly", ((15, 9, 8), (25, 17, 10), (31, 29, 16)),
         ((10, 11), (17, 12), (30, 20), (34, 17), (48, 19), (57, 26), (56, 30),
          (45, 37), (33, 38), (28, 35), (16, 44), (8, 43), (17, 30), (16, 25)),
         (((14, 15), (28, 22), (22, 26), (19, 23)),
          ((19, 32), (26, 33), (16, 40), (12, 40)),
          ((28, 27), (42, 28), (38, 31), (29, 31))),
         ((40, 21), (48, 22), (53, 26), (44, 26)), ((18, 27),)),
    Hull("Mosquito", ((13, 8, 17), (23, 14, 24), (31, 25, 31)),
         ((7, 16), (22, 16), (30, 22), (44, 22), (61, 26), (61, 29),
          (43, 33), (30, 33), (23, 39), (7, 39), (14, 32), (14, 23)),
         (((13, 18), (21, 18), (27, 23), (18, 23)),
          ((18, 33), (27, 32), (22, 36), (13, 37)),
          ((24, 26), (40, 26), (39, 29), (24, 30))),
         ((43, 24), (48, 24), (55, 26), (45, 27)), ((14, 28),)),
    Hull("Bumblebee", ((14, 10, 6), (24, 17, 9), (31, 27, 17)),
         ((9, 17), (21, 13), (40, 14), (50, 20), (52, 24), (57, 27), (57, 31),
          (52, 34), (49, 38), (38, 42), (21, 41), (10, 36), (6, 29), (6, 24)),
         (((12, 19), (22, 16), (26, 18), (26, 36), (21, 38), (12, 34)),
          ((30, 16), (35, 17), (35, 39), (29, 38)),
          ((39, 17), (46, 21), (47, 23), (40, 24), (39, 34), (46, 35), (40, 39))),
         ((45, 26), (51, 25), (55, 28), (51, 30), (45, 29)), ((8, 24), (8, 31))),
    Hull("Beetle", ((6, 11, 17), (12, 19, 23), (20, 29, 28)),
         ((7, 16), (35, 16), (39, 20), (49, 20), (57, 25), (57, 31), (49, 36),
          (39, 36), (35, 40), (7, 40), (4, 37), (4, 19)),
         (((7, 20), (18, 20), (18, 36), (7, 36)),
          ((20, 20), (31, 20), (31, 36), (20, 36)),
          ((33, 23), (38, 24), (38, 32), (33, 33))),
         ((44, 24), (50, 24), (54, 27), (54, 29), (43, 29)), ((5, 23), (5, 33))),
    Hull("Hornet", ((15, 7, 9), (24, 13, 13), (31, 24, 21)),
         ((7, 8), (15, 10), (35, 21), (43, 20), (55, 24), (54, 26), (62, 27), (62, 29),
          (54, 30), (55, 33), (38, 34), (15, 45), (7, 47), (13, 38), (13, 17)),
         (((14, 12), (32, 22), (25, 24), (17, 20)),
          ((17, 35), (26, 31), (32, 33), (13, 43)),
          ((20, 25), (35, 25), (35, 30), (20, 31))),
         ((39, 23), (46, 23), (52, 26), (41, 27)), ((13, 22), (13, 33))),
    Hull("Grasshopper", ((6, 13, 9), (13, 21, 12), (23, 30, 19)),
         ((7, 8), (21, 8), (26, 13), (24, 18), (30, 23), (44, 21), (56, 25),
          (59, 28), (56, 32), (46, 35), (30, 34), (24, 39), (25, 44), (20, 48),
          (7, 48), (4, 44), (4, 38), (10, 34), (16, 34), (21, 29), (16, 21),
          (9, 21), (4, 17), (4, 12)),
         (((8, 11), (20, 11), (23, 14), (19, 17), (9, 16), (7, 15)),
          ((8, 40), (18, 38), (22, 41), (18, 44), (7, 44)),
          ((23, 25), (34, 26), (36, 30), (25, 31))),
         ((43, 24), (50, 25), (55, 28), (46, 29)), ((5, 14), (5, 42))),
    Hull("Termite", ((12, 9, 14), (19, 15, 21), (27, 23, 30)),
         ((5, 12), (35, 12), (40, 17), (50, 17), (59, 22), (59, 34), (53, 39),
          (41, 39), (35, 44), (5, 44), (3, 41), (3, 15)),
         (((7, 16), (16, 16), (16, 26), (7, 26)),
          ((18, 16), (29, 16), (29, 26), (18, 26)),
          ((7, 29), (16, 29), (16, 40), (7, 40)),
          ((18, 29), (29, 29), (29, 40), (18, 40)),
          ((31, 16), (36, 18), (36, 37), (31, 40))),
         ((47, 21), (52, 22), (55, 25), (55, 29), (44, 29), (44, 24)),
         ((4, 21), (4, 35))),
    Hull("Wasp", ((13, 10, 5), (23, 18, 8), (31, 30, 21)),
         ((6, 7), (14, 8), (26, 15), (35, 20), (46, 18), (55, 21), (53, 25),
          (61, 27), (61, 29), (53, 31), (55, 35), (46, 38), (35, 36), (26, 41),
          (14, 48), (6, 49), (14, 37), (13, 33), (7, 31), (7, 24), (13, 22), (14, 18)),
         (((13, 10), (31, 21), (24, 22), (17, 18)),
          ((17, 37), (24, 34), (31, 35), (13, 45)),
          ((17, 23), (33, 24), (37, 29), (32, 33), (17, 32))),
         ((40, 21), (47, 22), (52, 25), (45, 28), (40, 27)), ((8, 27),)),
)


def draw_hull(draw, hull, project):
    def polygon(points, fill, outline=None):
        draw.polygon(tuple(map(project, points)), fill=fill, outline=outline)

    polygon(hull.outline, 2, 3)
    for panel in hull.panels:
        polygon(panel, 1)
    polygon(hull.glass, 1, 3)
    for drive in hull.drives:
        x, y = project(drive)
        draw.line((x, y - 1, x, y + 1), 3)
        draw.point((x + 1, y), 1)


def flight_sprite(hull):
    image = Image.new("L", (FLIGHT_WIDTH, FLIGHT_HEIGHT))

    def project(point):
        x, y = point
        return round(x * (FLIGHT_WIDTH - 1) / (WIDTH - 1)), round(y * (FLIGHT_HEIGHT - 1) / (HEIGHT - 1))

    draw_hull(ImageDraw.Draw(image), hull, project)
    return image


def portrait(hull):
    image = Image.new("L", (WIDTH, HEIGHT))
    draw = ImageDraw.Draw(image)
    for x in range(8, WIDTH - 3, 8):
        for y in range(8, HEIGHT - 3, 8):
            draw.point((x, y), 1)
    for x in (2, WIDTH - 3):
        for y in (2, HEIGHT - 3):
            draw.line((x, y, x + (8 if x < WIDTH // 2 else -8), y), 2)
            draw.line((x, y, x, y + (8 if y < HEIGHT // 2 else -8)), 2)
    draw.line((18, HEIGHT - 3, 45, HEIGHT - 3), 1)
    for x in range(18, 46, 7):
        draw.point((x, HEIGHT - 4), 2)

    draw_hull(draw, hull, lambda point: point)
    return image


def tile_rows(image):
    for y in range(0, image.height, TILE):
        for x in range(0, image.width, TILE):
            yield pack_tile(image.crop((x, y, x + TILE, y + TILE)))


def write_patterns(lines, symbol, tile_count, images):
    lines.append(f"static const uint8_t {symbol}[HANGAR_HULLS][{tile_count} * 16u] = {{")
    for hull, image in zip(HULLS, images):
        lines.append(f"    {{ /* {hull.name} */")
        for tile in tile_rows(image):
            lines.append("        " + ", ".join(f"0x{byte:02x}" for byte in tile) + ",")
        lines.append("    },")
    lines.extend(("};", ""))


def write_header(images, path):
    lines = [
        "/* Generated by scripts/generate_hangar_tiles.py. GPL-2.0-or-later. */",
        f"#define HANGAR_HULLS {len(HULLS)}u",
        f"#define HANGAR_WIDTH {WIDTH // TILE}u",
        f"#define HANGAR_HEIGHT {HEIGHT // TILE}u",
        "#define HANGAR_TILES (HANGAR_WIDTH * HANGAR_HEIGHT)",
        f"#define HANGAR_FLIGHT_TILES {(FLIGHT_WIDTH // TILE) * (FLIGHT_HEIGHT // TILE)}u",
        "static const palette_color_t hangar_palettes[HANGAR_HULLS][4] = {",
    ]
    for hull in HULLS:
        colors = ", ".join(f"RGB({r}, {g}, {b})" for r, g, b in (DARK,) + hull.colors)
        lines.append(f"    {{{colors}}}, /* {hull.name} */")
    lines.extend(("};", ""))
    write_patterns(lines, "hangar_patterns", "HANGAR_TILES", images)
    write_patterns(lines, "hangar_flight_patterns", "HANGAR_FLIGHT_TILES", map(flight_sprite, HULLS))
    path.write_text("\n".join(lines))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-dir", type=Path)
    args = parser.parse_args()
    images = [portrait(hull) for hull in HULLS]
    write_header(images, Path(__file__).resolve().parents[1] / "src/hangar_tiles.h")
    if args.preview_dir is not None:
        args.preview_dir.mkdir(parents=True, exist_ok=True)
        for hull, image in zip(HULLS, images):
            palette = [value * 255 // 31 for color in (DARK,) + hull.colors for value in color]
            image.putpalette(palette)
            image.resize((WIDTH * 3, HEIGHT * 3), Image.Resampling.NEAREST).save(
                args.preview_dir / f"{hull.name.lower()}.png"
            )


if __name__ == "__main__":
    main()
