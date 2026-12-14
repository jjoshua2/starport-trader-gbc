"""Decode the actual achievement tile map; graphical cells are not text."""
from emulator_defeat_test import (
    read_console_span, preview_font_active, font_preview_data, glyph_address,
    trade_panel_data,
)
from emulator_trade_panel_review import luminance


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


def check_achievement_footer(p, action):
    """Exact shared keycap pixels, thin labels, edge alignment and contrast."""
    p.tick(1, render=True)
    expected = bytearray(20)
    if action:
        expected[0] = 107
        expected[2:2 + len(action)] = bytes(ord(c) - 32 for c in action)
    expected[14] = 108
    expected[16:20] = bytes(ord(c) - 32 for c in "Back")
    assert bytes(tile_row(p, 17)) == expected, (action, tile_row(p, 17))
    assert bytes(p.memory[1,0x9a20:0x9a34]) == bytes([1]) * 20
    assert achievement_rows(p)[17] == (f"A {action} B Back" if action else "B Back")
    body, _ = font_preview_data()
    _, caps = trade_panel_data()
    image = p.screen.image.convert("RGB")
    colors = image.crop((0,136,160,144)).getcolors()
    assert len(colors) == 2, colors
    dark, light = sorted((rgb for _,rgb in colors), key=luminance)
    # Preserve the existing achievement palette's measured 6.07:1 contrast.
    assert (luminance(light) + .05) / (luminance(dark) + .05) >= 6.0, colors
    for col, tile in enumerate(expected):
        pattern = caps[(tile - 107) * 16:(tile - 106) * 16] if tile in (107,108) else body[tile * 16:(tile + 1) * 16]
        at = glyph_address(p, tile)
        assert bytes(p.memory[0,at:at + 16]) == pattern, (col,tile)
        for y in range(8):
            for x in range(8):
                ink = light if pattern[2 * y] & (128 >> x) else dark
                assert image.getpixel((8 * col + x,136 + y)) == ink, (col,tile,x,y)
