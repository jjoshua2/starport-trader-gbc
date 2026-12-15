"""Original 160-pixel GBC plates for career selection and charter records.
SPDX-License-Identifier: GPL-2.0-or-later
"""
import math
import random


def gallery_scene(kind):
    # Each plate uses two inks. Attribute boundaries are on whole tiles.
    h = (48, 48, 32, 32, 32, 32, 40, 40)[kind]
    rng = random.Random(558 + kind)
    pixels = [[0] * 160 for _ in range(h)]
    attrs = [[14] * 20 for _ in range(h // 8)]

    def dot(x, y, c):
        if 0 <= x < 160 and 0 <= y < h:
            pixels[y][x] = c

    def rect(x, y, w, height, c):
        for j in range(y, y + height):
            for i in range(x, x + w):
                dot(i, j, c)

    def line(x, y, u, v, c):
        n = max(abs(u-x), abs(v-y), 1)
        for i in range(n+1):
            dot(x + round(i*(u-x)/n), y + round(i*(v-y)/n), c)

    def planet(x, y, radius):
        for j in range(-radius, radius+1):
            for i in range(-radius, radius+1):
                d = i*i + j*j
                if d > radius*radius:
                    continue
                light = -i - j + int(math.sin((i + j*3) / 5) * 2)
                band = (j - i//3 + int(math.sin(i/6)*2)) % 9
                c = 1 if light < 0 else 2
                if band in (0, 1, 4) and light > 1:
                    c = 3 if light > radius//2 else 1
                if d > (radius-1)**2:
                    c = 3 if light > 0 else 2
                dot(x+i, y+j, c)

    def hull(x, y, size, rescue=False):
        # Lit spine, split nacelles, glass and a forked ion trail.
        for sign in (-1, 1):
            for j in range(size+1):
                w = 3*size - 2*j
                rect(x-j, y+sign*j, w, 1, 2 if sign < 0 else 1)
                dot(x-j+w-1, y+sign*j, 3)
            k = y+sign*(size-2)
            rect(x-size-2, k-1, 2*size, 3, 1)
            rect(x-size-2, k-1, 2*size-2, 1, 3)
            line(x-size-3, k, x-size*3, k, 2)
            rect(x-size-6, k, 4, 1, 3)
        rect(x, y, 3*size-2, 1, 3)
        rect(x+size, y-2, size, 2, 0)
        rect(x+size, y-2, size-1, 1, 2)
        if rescue:
            rect(x-1, y-3, 7, 7, 0)
            rect(x, y, 5, 1, 3)
            rect(x+2, y-2, 1, 5, 3)

    def skyline(y):
        for x in range(0, 160, 4):
            height = rng.randrange(1, 10)
            rect(x, y-height, 4, height, 1)
            line(x, y-height, x+2, y-height, 2)
        for x in range(1, 160, 7):
            height = rng.randrange(3, 16)
            rect(x, y-height, 6, height+1, 0)
            line(x, y-height, x, y, 2)
            line(x, y-height, x+5, y-height, 3)
            for j in range(y-height+2, y, 3):
                for i in (1, 3):
                    rect(x+i, j, 1, 1, rng.choice((1, 2, 3)))
        line(0, y+1, 159, y+1, 3)

    for _ in range(h*4):
        dot(rng.randrange(160), rng.randrange(h), rng.choice((1, 1, 2, 3)))
    if kind in (0, 6):  # Classic harbor and Dawn after the accord
        planet(43 if kind == 0 else 112, h-19, 18)
        for y in range(h-22, h-6, 3):
            for x in range(0, 160, 10):
                if rng.randrange(3):
                    line(x, y, x+7, y, 1)
        skyline(h-8)
        hull(100 if kind == 0 else 32, 11, 6)
        for y in range(h-6, h):
            for _ in range(19):
                rect(rng.randrange(160), y, rng.randrange(1, 8), 1, rng.randrange(3))
        for row in attrs:
            row[3:8] = [8]*5 if kind == 0 else [14]*5
            if kind == 6:
                row[11:17] = [8]*6
    elif kind in (1, 7):  # Open relay or shattered ring
        planet(12, h+7, 29)
        for j in range(h):
            for i in range(68, 152):
                dx, dy = i-110, (j-h//2)*1.65
                r, a = math.hypot(dx, dy), math.atan2(dy, dx)
                if kind == 7 and (abs(a) < .62 or abs(a+1.8) < .23):
                    continue
                if 28 < r < 32:
                    dot(i, j, 3 if r > 31 or r < 29 else 1 + int(a*9)%2)
                elif r < 25 and kind == 1:
                    dot(i, j, 3 if r < 4 else int(r*.38 + a*1.6 + 6) % 3)
        for x in (78, 140):
            rect(x, h//2-7, 5, 15, 1)
            rect(x+1, h//2-6, 3, 12, 2)
            rect(x+1, h//2-5, 3, 3, 3)
        if kind == 1:
            hull(49, 20, 9)
        else:
            for _ in range(32):
                rect(rng.randrange(32, 135), rng.randrange(h), rng.randrange(1, 5), 1, 2)
        for row in attrs:
            row[:5] = [8]*5
    else:
        planet(30, 26, 18)
        for row in attrs:
            row[:6] = [8]*6
        if kind == 2:  # Pathfinder survey dish and telemetry
            for i in range(33):
                y = 22 - (i-16)**2//20
                line(93+i, y, 93+i, y+2, 2)
                dot(93+i, y, 3)
            for x in (95, 123):
                line(x, 12, 109, 8, 3)
                line(x, 31, 109, 24, 1)
            line(109, 9, 109, 5, 3)
            rect(106, 22, 7, 9, 2)
            for x in range(53, 87, 4):
                line(x, 15, x, 15-int(7*math.sin(x)), 2)
        elif kind == 3:  # Lifeline evacuation shuttle
            hull(91, 15, 11, True)
            hull(58, 24, 4, True)
        elif kind == 4:  # Silent Cargo freighter and crystal containers
            hull(117, 15, 6)
            rect(68, 10, 52, 13, 1)
            for x in (69, 81, 93, 105):
                rect(x, 9, 10, 14, 2)
                rect(x+1, 10, 8, 12, 0)
                for j in range(-4, 5):
                    w = 3-abs(j)*2//3
                    rect(x+5-w, 16+j, w, 1, 3)
                    rect(x+5, 16+j, w, 1, 1)
        else:  # Frontier Shield escort wing
            hull(87, 16, 8)
            hull(64, 6, 4)
            hull(64, 25, 4)
            for y in range(32):
                x = 126-(y-16)**2//24
                rect(x, y, 2, 1, 3)
                dot(x+3, y, 2)
    return pixels, attrs


def gallery_header(tiles, write_array):
    data, colors, offsets = [], [], []
    for kind in range(8):
        p, attrs = gallery_scene(kind)
        offsets.append(len(colors))
        data.extend(tiles(p))
        colors.extend(c for row in attrs for c in row)
    assert len(data) == 16 * len(colors) == 12160
    return (write_array('art', data) + write_array('attributes', colors)
            + 'static const uint16_t offset[]={' + ','.join(map(str, offsets+[len(colors)])) + '};\n')
