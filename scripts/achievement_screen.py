"""Decode the actual achievement tile map; graphical cells are not text."""
from emulator_defeat_test import read_console_span, preview_font_active


def tile_row(p, row):
    off = 0x9800 + row * 32
    return list(p.memory[0, off:off+20])


def achievement_rows(p):
    assert preview_font_active(p), 'native achievement font is missing'
    assert tile_row(p, 0)[0] == 96, 'achievement trophy tile is missing'
    result = []
    for row in range(18):
        cells = tile_row(p, row)
        glyphs = read_console_span(p, row, preview=True)
        text = ''.join('>' if t == 104 else 'A' if t == 107 else 'B' if t == 108
                       else ' ' if 96 <= t < 123 or 181 <= t < 190 else c
                       for t, c in zip(cells, glyphs))
        result.append(' '.join(text.split()))
    return result


def achievement_active(p):
    if tile_row(p, 0)[0] != 96 or not preview_font_active(p):
        return False
    return achievement_rows(p)[0] in ('ACHIEVEMENTS', 'ACHIEVEMENT')
