#!/usr/bin/env python3
"""Original GBC pixel panoramas. Emit five scenes per switchable ROM bank."""
# SPDX-License-Identifier: GPL-2.0-or-later
from functools import lru_cache
from math import isqrt
from pathlib import Path
from random import Random
import argparse

# Shared navy shadows and warm highlights tie adjoining 8x8 cells together.
# Each tile chooses one four-colour ramp. Index 0 is always the same sky.
RAMPS = (
    "080f27 1c3f61 52a6b5 ffeabc",  # instruments
    "080f27 222758 5758ac bfafff",  # twilight
    "080f27 1c4773 279eb1 8bffff",  # ion trails
    "080f27 58204e d54f59 ffc468",  # red alert
    "080f27 753553 ef8f4a ffffaa",  # sunlight
    "080f27 364561 88a6ba fff3d3",  # alloy
    "080f27 2b315b 577fa6 93eaff",  # deep ice
)
COLORS = [tuple(bytes.fromhex(c)) for ramp in RAMPS for c in ramp.split()]
SKY, BLUE, TEAL, PAPER = range(4)
VIOLET, MAUVE, LILAC = 5, 6, 7
OCEAN, AQUA, ICE = 9, 10, 11
WINE, RED, GOLD = 13, 14, 15
RUST, ORANGE, SUN = 17, 18, 19
STEEL, SILVER, WHITE = 21, 22, 23
INDIGO, SLATE, CYAN = 25, 26, 27


class Mural:
    def __init__(self, scene):
        self.rows = [bytearray(160) for _ in range(48)]
        self.rng = Random(8020 + scene)
        for _ in range(125):
            x, y = self.rng.randrange(160), self.rng.randrange(47)
            self.dot(x, y, self.rng.choice([BLUE, VIOLET, SLATE, SILVER]))
        for x, y in ((12, 14), (67, 8), (101, 38), (150, 7), (49, 40)):
            self.box(x-1, y, x+1, y, SLATE)
            self.box(x, y-1, x, y+1, SLATE)
            self.dot(x, y, WHITE)

    def dot(self, x, y, color):
        if 0 <= x < 160 and 0 <= y < 48:
            self.rows[y][x] = color

    def box(self, x, y, u, v, color):
        for j in range(max(y, 0), min(v+1, 48)):
            for i in range(max(x, 0), min(u+1, 160)):
                self.rows[j][i] = color

    def line(self, x, y, u, v, color):
        n = max(abs(u-x), abs(v-y), 1)
        for i in range(n+1):
            self.dot(x+((u-x)*i+n//2)//n, y+((v-y)*i+n//2)//n, color)

    def planet(self, x, y, radius, ramp, rings=False):
        # Back-lit atmosphere, curved cloud bands, shadow on the lower right.
        a, b, c = ramp
        for j in range(-radius, radius+1):
            for i in range(-radius, radius+1):
                z2 = radius**2 - i*i - j*j
                if z2 < 0:
                    continue
                z = isqrt(z2)
                stripe = (j + (i*3-z*2)//9 + self.rng.randrange(2)) % 13
                light = -i*3-j*4+z
                tone = a if light < radius else b
                if light > radius*4 or (stripe in (2, 3, 9) and light > radius):
                    tone = c if light > 3*radius else b
                elif stripe in (6, 7) or light < -radius:
                    tone = SKY if light < -radius else a
                if z2 < 2*radius:
                    tone = c if light > 0 else b
                self.dot(x+i, y+j, tone)
        if rings:
            for i in range(-radius*2, radius*2+1):
                dy = isqrt((2*radius)**2-i*i)//5
                self.dot(x+i, y-i//4+dy, c)
                self.dot(x+i, y-i//4+dy+2, b)
                if abs(i) >= radius:
                    self.dot(x+i, y-i//4-dy, b)

    def city(self, x0, x1, base):
        for i in range(x0, x1, 4):
            y = base-self.rng.randrange(3, 13)
            self.box(i, y, i+3, base, BLUE)
            self.line(i, y, i+3, y, AQUA)
            self.line(i+1, y-3, i+1, y, TEAL)
            for j in range(y+2, base, 3):
                self.dot(i+1, j, ICE)
        self.box(x0, base, x1, base+2, SKY)
        self.line(x0, base+3, x1, base+3, ICE)

    def station(self, x, y):
        for i in (-5, 0, 4):
            self.line(x+i, y-19, x+i, y-8, SILVER)
            self.dot(x+i, y-20, ICE)
        self.box(x-6, y-11, x+6, y+20, STEEL)
        self.box(x-4, y-10, x-2, y+19, SILVER)
        for dy, w in ((-9, 9), (-3, 22), (9, 15), (17, 8)):
            self.box(x-w, y+dy, x+w, y+dy+5, SKY)
            for i in range(-w, w+1):
                edge = y+dy+abs(i)*3//w
                self.box(x+i, edge, x+i, edge+3, BLUE)
                self.dot(x+i, edge, WHITE if i < 0 else TEAL)
                if i % 3:
                    self.dot(x+i, edge+2, ICE)
        self.box(x-2, y+21, x+1, 47, STEEL)

    def sprite(self, x, y, art, palette, flip=False):
        for dy, row in enumerate(art):
            for dx, ch in enumerate(row):
                if ch != ' ':
                    self.dot(x-dx if flip else x+dx, y+dy, palette[int(ch)])

    def ship(self, x, y, kind='liner', flip=False):
        art, palette = SHIPS[kind]
        self.sprite(x, y, art, palette, flip)

    def flare(self, x, y, radius):
        for i in range(28):
            u = self.rng.randint(-radius, radius)
            v = self.rng.randint(-radius, radius)
            if i < 12:
                self.line(x, y, x+u, y+v, RED if i % 2 else GOLD)
            else:
                self.dot(x+u, y+v, GOLD)
        for i in range(-radius//2, radius//2+1):
            h = max(0, radius//2-abs(i)) + self.rng.randrange(3)
            self.box(x+i, y-h, x+i, y+h, RED)
            if h > 2:
                self.box(x+i, y-h+2, x+i, y+h-2, ORANGE)
            if h > 4:
                self.box(x+i, y-h+4, x+i, y+h-4, SUN)
        self.line(x, y-radius+2, x, y+radius-2, SUN)

    def portal(self, x, y):
        for j in range(-22, 23):
            for i in range(-42, 43):
                u, v = i, j*2+i//3
                r = isqrt(u*u+v*v)
                if r < 12:
                    self.dot(x+i, y+j, SKY)
                elif r < 42:
                    phi = ((u*u-v*v)*(2*u*v)//max(1, r**3) + r*3) % 21
                    col = (ICE if r < 14 else AQUA if r < 17 else
                           LILAC if phi < 3 else MAUVE if phi < 8 else VIOLET)
                    if r < 30 or self.rng.randrange(12) > r-30:
                        self.dot(x+i, y+j, col)

    def containers(self, x, y, robots):
        self.box(x, y, x+30, y+25, SKY)
        self.box(x+1, y+1, x+29, y+23, STEEL)
        self.box(x+2, y+2, x+28, y+21, SKY)
        for i in (4, 7, 23, 26):
            self.box(x+i, y+5, x+i, y+19, STEEL)
        self.line(x, y, x+30, y, SILVER)
        if robots:
            self.box(x+9, y+8, x+21, y+16, SILVER)
            self.box(x+10, y+10, x+20, y+13, SKY)
            self.line(x+15, y+5, x+15, y+8, SILVER)
            self.dot(x+15, y+5, CYAN)
            for i in (12, 17):
                self.box(x+i, y+11, x+i+1, y+12, CYAN)
            self.box(x+12, y+18, x+18, y+18, SILVER)
        else:
            for j in range(-7, 8):
                for i in range(-7, 8):
                    r = i*i+j*j
                    if 6 < r <= 30 or (r <= 50 and (abs(i)<2 or abs(j)<2 or abs(abs(i)-abs(j))<2)):
                        if r > 6:
                            self.dot(x+15+i, y+12+j, GOLD)
        self.line(x+2, y+23, x+28, y+23, SILVER)


# Hand-drawn silhouettes with integral engine exhaust and hull highlights.
SHIPS = {
    'liner': ([
        '          3331',
        '           23331           33333',
        '            233331       322222231',
        '       23333333333333333321000001231',
        '     122222223333333333333333333333331',
        '  54441221121222222222221111112222222231',
        '55544412222222111111111111111111111111110',
        '  5444111111111000000111111111111111100',
        '      01111222222333333333310000000',
        '        00002222222221110',
        '          22222221110',
        '        333331100',
        '       111100',
    ], (SKY, STEEL, SILVER, WHITE, ICE, AQUA)),
    'freighter': ([
        '          33                      333',
        '          22       3              221',
        '      3333333     31           33333333',
        '      12221220    10          32222122231',
        '      122212203333333333333333222210000231',
        '   4441222122044404440444044402222133333331',
        '  554412111210222022202220222022222222222221',
        '555444122222202220222022202220221111111111110',
        '  55441111111011101110111011101100000000000',
        '    441111111011101110111011101111112210',
        '      000111133333333333333333331111100',
        '          00000011111111111000000000',
        '                 1111111110',
    ], (SKY, STEEL, SILVER, WHITE, GOLD, ORANGE)),
    'raider': ([
        '   33',
        '    2331',
        '     222331',
        '  3311122222333',
        '  1223331111122331',
        '44411112223332222231',
        '  011122222222111000',
        '   0222333111000',
        '    2331000',
        '   310',
    ], (SKY, WINE, RED, GOLD, SUN)),
    'scout': ([
        '     23',
        '  333122233',
        '44111111122331',
        '  22222221110',
        '   2300',
    ], (SKY, BLUE, AQUA, ICE, WHITE)),
}


def draw(n):
    m = Mural(n)
    if n == 0:  # A quiet departure
        m.planet(146, 59, 47, (BLUE, AQUA, ICE))
        m.station(27, 22)
        m.ship(64, 17)
        m.line(48, 23, 65, 23, AQUA)
    elif n == 1:  # Clear skies
        m.planet(116, 27, 18, (OCEAN, AQUA, ICE), True)
        m.planet(30, 2, 9, (VIOLET, MAUVE, LILAC))
        m.ship(31, 21, 'freighter')
        m.ship(65, 10, 'scout')
    elif n == 2:  # Port traffic
        m.planet(7, 34, 28, (RUST, ORANGE, SUN))
        m.city(0, 160, 44)
        m.station(127, 24)
        m.ship(45, 12, 'freighter')
        m.ship(102, 7, 'scout', True)
        m.ship(84, 27, 'scout')
    elif n == 3:  # Pursuit
        m.planet(147, -22, 42, (WINE, RED, GOLD))
        m.ship(12, 6, 'raider')
        m.ship(32, 29, 'raider')
        m.line(36, 12, 89, 18, RED)
        m.line(56, 34, 93, 27, GOLD)
        m.ship(97, 19, 'freighter')
        m.flare(93, 22, 7)
    elif n == 4:  # Encircled
        m.planet(74, 79, 48, (VIOLET, MAUVE, LILAC))
        for x, y in ((5, 9), (21, 28), (154, 19), (129, 4), (133, 35)):
            m.ship(x, y, 'raider', x > 80)
        m.ship(59, 15)
        m.flare(57, 20, 8)
        m.line(133, 24, 106, 22, RED)
    elif n == 5:  # Warzone
        m.planet(31, 64, 36, (WINE, RED, GOLD))
        for x, y in ((8, 4), (27, 18), (48, 32)):
            m.ship(x, y, 'raider')
        m.ship(152, 27, 'liner', True)
        m.ship(129, 8, 'scout', True)
        m.line(87, 21, 122, 11, ICE)
        m.line(33, 11, 67, 22, RED)
        m.line(67, 37, 108, 30, GOLD)
        m.flare(77, 21, 15)
        m.flare(110, 30, 5)
    elif n == 6:  # Cargo restrictions
        m.planet(80, 65, 38, (RUST, ORANGE, SUN))
        m.containers(18, 11, True)
        m.containers(111, 11, False)
        for j in range(2, 45, 6):
            m.box(79, j, 80, j+2, RED)
        for x in (51, 86):
            m.box(x, 22, x+22, 24, WINE)
            for i in range(0, 22, 5):
                m.line(x+i, 24, x+i+2, 22, GOLD)
        m.ship(62, 7, 'raider')
        m.ship(98, 32, 'raider', True)
    elif n == 7:  # Inspection beacon
        m.planet(142, 51, 35, (OCEAN, AQUA, ICE))
        for i in range(5):
            m.line(60, 17, 81+i*4, 37, AQUA if i%2 else BLUE)
        m.ship(21, 9)
        m.ship(73, 29, 'freighter')
        m.ship(133, 10, 'scout', True)
        m.box(41, 9, 48, 11, SKY)
        m.box(41, 8, 44, 10, RED)
        m.line(42, 6, 39, 3, RED)
        m.line(46, 6, 49, 3, ICE)
        m.box(45, 8, 48, 10, ICE)
        for i in range(0, 160, 10):
            m.line(i, 46, i+4, 42, GOLD)
    elif n == 8:  # Two-way network
        m.portal(80, 24)
        m.ship(8, 8)
        m.ship(152, 30, 'liner', True)
        m.line(25, 34, 64, 28, ICE)
        m.line(135, 14, 96, 20, LILAC)
    else:  # Impossible+
        m.planet(80, 38, 30, (WINE, RED, GOLD))
        m.city(0, 51, 45)
        m.city(108, 159, 45)
        for x, y in ((4, 2), (29, 17), (154, 5), (131, 22)):
            m.ship(x, y, 'raider', x > 80)
        m.ship(61, 17, 'freighter')
        m.line(56, 22, 40, 12, GOLD)
        m.flare(61, 22, 7)
        m.flare(107, 28, 9)
    return m.rows


@lru_cache(None)
def match(color, palette):
    rgb = COLORS[color]
    return min((sum((a-b)**2 for a, b in zip(rgb, COLORS[4*palette+k])), k)
               for k in range(4))


def encode(scene):
    pixels = draw(scene)
    data, attrs = bytearray(), bytearray()
    for y in range(0, 48, 8):
        for x in range(0, 160, 8):
            tile = [c for row in pixels[y:y+8] for c in row[x:x+8]]
            pal = min(range(len(RAMPS)), key=lambda p: sum(match(c, p)[0] for c in tile))
            attrs.append(8 | pal)
            for j in range(0, 64, 8):
                row = [match(c, pal)[1] for c in tile[j:j+8]]
                for plane in (0, 1):
                    data.append(sum(((c >> plane) & 1) << (7-k) for k, c in enumerate(row)))
    assert len(data) == 1920 and len(attrs) == 120
    return data, attrs


def emit(kind):
    start = 0 if kind == "classic" else 5
    yield f"#pragma bank {91 if start == 0 else 92}"
    yield '#include <gb/gb.h>'
    yield '#include <gb/cgb.h>'
    yield 'static const uint8_t tiles[5][1920]={'
    scenes = [encode(i) for i in range(start, start+5)]
    for data, _ in scenes:
        yield '{'
        for i in range(0, len(data), 32):
            yield ','.join(map(str, data[i:i+32])) + ','
        yield '},'
    yield '};'
    yield 'static const uint8_t attrs[5][120]={'
    for _, attrs in scenes:
        yield '{' + ','.join(map(str, attrs)) + '},'
    yield '};'
    yield 'static const palette_color_t inks[]={'
    for r, g, b in COLORS:
        yield f'RGB({r>>3},{g>>3},{b>>3}),'
    yield '};'
    yield 'static const uint8_t index_map[]={' + ','.join(map(str, range(120))) + '};'
    yield f'void st_brief_{kind}(uint8_t id) __banked {{'
    yield """
    set_bkg_palette(0,7,inks);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0,120,tiles[id]);
    set_bkg_tiles(0,1,20,6,attrs[id]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0,1,20,6,index_map);
}"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=("classic", "challenge"))
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text("\n".join(emit(args.kind)) + "\n")
