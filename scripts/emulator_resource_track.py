"""Inspect the native four-line track, including both bitplanes of each tile."""
from emulator_defeat_test import glyph_address


def check_track(p, x, y, base, palette, now, after, cap):
    off = 0x9800 + 32*y + x
    assert bytes(p.memory[0, off:off+5]) == bytes(range(base, base+5))
    assert bytes(p.memory[1, off:off+5]) == bytes([palette])*5
    lo, hi = sorted(min(40, v*40//cap) for v in (now, after))
    if now != after and lo == hi < 40:
        hi += 1
    for col in range(40):
        addr = glyph_address(p, base+col//8)
        bit = 7-col%8
        inks = [(p.memory[0, addr+2*r] >> bit & 1) + 2*(p.memory[0, addr+2*r+1] >> bit & 1)
                for r in range(2, 6)]
        if lo <= col < hi:
            expected = [2]*4 if after > now else [2, 2*(col%2), 2*(1-col%2), 2]
        else:
            expected = [1, 3, 3, 1] if col < lo else [1, 0, 0, 1]
        assert inks == expected, (x, y, col, inks, expected, now, after, cap)
