#!/usr/bin/env python3
"""Current-shipping native body-font residency and read-only menu audit.

Run from repo root with PYTHONPATH=scripts and the shipping clock environment.
This records actual ROM output; it does not claim visual or hardware approval.
"""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
from collections import Counter
from tempfile import TemporaryDirectory
from emulator_defeat_test import boot, press, open_hub_option, open_title_menu, screen_lines, terminal_hud, font_preview_data
from emulator_quest_offers_review import configure
from emulator_service_test import ui_font_bytes
from emulator_font_review import expected_font
from emulator_interrupted_save import cartridge

rom, planner, out = (Path(s).resolve() for s in sys.argv[1:])
configure(10, True)
out.mkdir(parents=True, exist_ok=True)
font = expected_font()
captures = []

def text_contrast(p):
    body, medium = font_preview_data()
    image = p.screen.image.convert('RGB')
    found = []
    def luminance(rgb):
        srgb = [c / 255 for c in rgb]
        linear = [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in srgb]
        return .2126 * linear[0] + .7152 * linear[1] + .0722 * linear[2]
    for y in range(18):
        for x in range(20):
            tile = p.memory[0, 0x9800 + y * 32 + x]
            attr = p.memory[1, 0x9800 + y * 32 + x]
            if attr & 8:
                continue
            if tile < 95:
                glyph = body[tile*16:(tile+1)*16]
                char = chr(tile + 32)
            elif 128 <= tile < 181:
                n = tile - 128
                glyph = medium[n*16:(n+1)*16]
                char = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz:'[n]
            else:
                continue
            address = (0x8000 + tile*16) if p.memory[0xff40] & 0x10 else (0x9000 + (tile if tile < 128 else tile-256)*16)
            if bytes(p.memory[0, address:address+16]) != glyph:
                continue
            fg, bg = Counter(), Counter()
            for py in range(8):
                for px in range(8):
                    ink = (glyph[py*2] | glyph[py*2+1]) & (1 << (7-px))
                    (fg if ink else bg)[image.getpixel((x*8+px,y*8+py))] += 1
            if not fg or not bg:
                continue
            foreground = fg.most_common(1)[0][0]
            background = bg.most_common(1)[0][0]
            hi, lo = sorted((luminance(foreground), luminance(background)), reverse=True)
            found.append({'x': x, 'y': y, 'char': char, 'contrast': round((hi+.05)/(lo+.05), 3),
                          'fg': foreground, 'bg': background, 'mixed_pixels': len(fg) > 1 or len(bg) > 1})
    return sorted(found, key=lambda c: c['contrast'])

def capture(p, name, check_font=True):
    p.tick(1, render=True)
    assert p.screen.image.size == (160, 144)
    p.screen.image.save(out / (name + '.png'))
    same = ui_font_bytes(p) == font
    captures.append({'name': name, 'canonical_body_font': same, 'check_font': check_font,
                     'text_rows': screen_lines(p), 'canonical_text_contrast': text_contrast(p) if check_font else []})
    if check_font:
        assert same, (name, 'canonical body font overwritten')

with TemporaryDirectory(prefix='starport-quality-font-') as tmp:
    local = Path(tmp) / 'audit.gbc'
    shutil.copyfile(rom, local)
    local.with_suffix('.gbc.ram').write_bytes(subprocess.check_output([str(planner), '--dock-tech-7']))
    p = boot(local)
    try:
        before = cartridge(p)
        capture(p, 'splash', False)
        open_title_menu(p)
        capture(p, 'career-menu')
        press(p, 'right')
        capture(p, 'controls')
        press(p, 'b')
        press(p, 'a', settle=1200)
        assert terminal_hud(p), screen_lines(p)
        capture(p, 'port')
        for label, name in [('MARKET', 'market'), ('GALAXY MAP', 'galaxy'),
                            ('SHIPYARD', 'shipyard'), ('SERVICE SHIP', 'service'),
                            ('BANK', 'bank'), ('CAREER', 'career')]:
            open_hub_option(p, label)
            capture(p, name)
            if name == 'market':
                press(p, 'right'); capture(p, 'market-sell')
            if name == 'career':
                press(p, 'right'); capture(p, 'stats')
                press(p, 'right'); capture(p, 'lifetime')
                press(p, 'b'); press(p, 'b')
            press(p, 'b')
            assert terminal_hud(p), (name, screen_lines(p))
        press(p, 'select'); capture(p, 'port-report')
        press(p, 'up'); capture(p, 'flight-options')
        press(p, 'b'); press(p, 'right'); capture(p, 'quest-log')
        press(p, 'select'); capture(p, 'tracking')
        press(p, 'b'); press(p, 'b'); press(p, 'b')
        assert terminal_hud(p), screen_lines(p)
        assert cartridge(p) == before, 'Read-only audit changed four-bank SRAM'
    finally:
        p.stop(save=False)

report = {'audited_main': '0cf671be0039e02a9bec41dffc7ac3752ef7e2e0',
          'production_src_tree': 'd7841700e6f849b9621057c34027fbac819bcdb0',
          'rom_sha256': hashlib.sha256(rom.read_bytes()).hexdigest(),
          'clock': 'shipping double-speed', 'captures': captures,
          'read_only_four_bank_sram_unchanged': True}
(out / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
print(json.dumps({'screens': len(captures), 'canonical_body_font_checks': sum(c['check_font'] for c in captures),
                  'four_bank_sram_unchanged': True, 'report': str(out / 'report.json')}))
