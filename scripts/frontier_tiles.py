"""Generate the native 2bpp chapter strips. No external art or fonts."""
import math
import random
from pathlib import Path

def scene(kind):
    rng=random.Random(496+kind)
    p=[[0]*160 for _ in range(24)]
    def dot(x,y,c):
        if 0<=x<160 and 0<=y<24:
            p[y][x]=c
    def box(x,y,w,h,c):
        for j in range(y,y+h):
            for i in range(x,x+w):
                dot(i,j,c)
    for _ in range(113):
        dot(rng.randrange(160),rng.randrange(24),rng.randrange(1,4))
    for y in range(24):
        for x in range(160):
            d=(x-29)**2+(y-34)**2
            if d<900:
                dot(x,y,3 if d>=855 else 2 if d>=765 else int(math.cos((x+2*y)/8)+rng.random()>.45))
    if kind in (0,1):
        for y in range(24):
            for x in range(76,139):
                t=math.atan2((y-11)*2,x-107)
                r=math.hypot(x-107,(y-11)*2)
                if 24<r<29 and (not kind or abs(t)>.6):
                    dot(x,y,3 if int(t*8)%5==1 else 1 if r>27 else 2)
                if r<22 and not kind:
                    dot(x,y,3 if r<4 else int((r*.42+t*2)%3))
        for x in [76,134]:
            box(x,7,5,9,1);box(x+1,7,3,7,2);box(x+1,8,3,2,3)
    if kind in (2,3,4):
        x=93
        for i in range(-10,11):
            a=abs(i)
            w=35-3*a if kind==2 else 10+a*2
            box(x-a,11+i,w,1,1)
            if a in (2,3,7,9):box(x-a,11+i,w,1,2)
            if a==2:box(x+5,11+i,21,1,3)
        for y in (4,15):
            box(69,y,35,4,1);box(70,y,30,1,3)
            box(67,y+1,5,2,2);box(65,y+1,5,1,3)
        box(81,9,49,5,1);box(84,9,43,1,3);box(109,10,9,2,2)
        if kind==2:
            for i in range(11):box(90+i,4+i,4,3,0)
            for _ in range(32):dot(rng.randrange(88,113),rng.randrange(23),rng.randrange(4))
        if kind==4:box(85,10,15,2,3)
    if kind>=5:
        for x in range(160):
            h=round(4+3*math.sin(x/12)+rng.random()*3)
            box(x,24-h,1,h,1)
        for x in range(72,155,6):
            h=rng.randrange(3,15)
            box(x,23-h,5,h,2);box(x+3,24-h,2,h,1)
            for y in range(24-h,21,3):dot(x+1,y,3)
        box(108,2,1,21,3);box(104,8,9,3,2);box(105,7,7,1,3)
    yield from tiles(p)


def tiles(p):
    for t in range(len(p)//8*20):
        for row in range(8):
            for plane in range(2):
                yield sum(((p[t//20*8+row][t%20*8+x]>>plane)&1)<<(7-x) for x in range(8))


def chart(known, closed):
    # Match the terminal's 20-column, four-row port positions.
    nodes = [(2,2), (6,1), (9,3), (12,1), (14,3), (17,1)]
    lanes = [(0,1), (0,2), (1,2), (1,3), (2,3), (2,4), (4,5)]
    p = [[0]*160 for _ in range(32)]
    rng = random.Random(504)
    for _ in range(46):
        p[rng.randrange(32)][rng.randrange(160)] = 1
    for a, b in lanes:
        if b >= known or (closed and 3 in (a,b)):
            continue
        x, y = nodes[a]
        dx, dy = nodes[b][0]-x, nodes[b][1]-y
        for i in range(dx*8+1):
            px, py = x*8 + 4 + i, y*8 + 4 + round(i*dy/dx)
            p[py][px] = 2 if i%4 else 3
    yield from tiles(p)


def write_array(name, data):
    rows = [','.join(map(str, data[i:i+24])) for i in range(0,len(data),24)]
    return 'static const uint8_t ' + name + '[]={\n' + ',\n'.join(rows) + '};\n'


if __name__ == '__main__':
    from frontier_gallery import gallery_header
    data = bytes(value for kind in range(6) for value in scene(kind))
    routes = bytes(value for count in (1,4,5,6)
                   for closed in range(1 if count == 1 else 2)
                   for value in chart(count, closed))
    Path('build/frontier_tiles.h').write_text(
        '#ifdef ST_FRONT_GALLERY\n' + gallery_header(tiles, write_array) +
        '#else\n' + write_array('strips', data) + write_array('routes', routes) + '#endif\n')
