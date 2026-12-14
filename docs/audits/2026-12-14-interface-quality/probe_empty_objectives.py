#!/usr/bin/env python3
"""Record the current empty Quest Log -> empty tracker path using real input."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, shutil, subprocess, sys
from PIL import Image, ImageDraw
from emulator_defeat_test import boot, press, screen_lines
from emulator_quest_offers_review import configure
from emulator_interrupted_save import cartridge

configure(10, True)
rom, planner, out = (Path(s).resolve() for s in sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)
with TemporaryDirectory(prefix='starport-empty-objectives-') as tmp:
    local = Path(tmp) / 'empty.gbc'
    shutil.copyfile(rom, local)
    local.with_suffix('.gbc.ram').write_bytes(subprocess.check_output([str(planner), '--dock-tech-7']))
    p = boot(local)
    try:
        press(p, 'a', 1200)
        before = cartridge(p)
        for key in ('select', 'right'):
            press(p, key)
        q = screen_lines(p)
        assert 'No open quests' in q, q
        p.tick(1, render=True)
        p.screen.image.save(out / 'quest-log-empty.png')
        for key in ('down', 'up'):
            press(p, key)
            assert screen_lines(p) == q, (key, screen_lines(p))
        press(p, 'select')
        t = screen_lines(p)
        assert 'No revealed targets' in t and 'Select: Clear' in t, t
        p.tick(1, render=True)
        p.screen.image.save(out / 'tracker-empty.png')
        press(p, 'a')
        assert screen_lines(p) == t, screen_lines(p)
        press(p, 'select')
        assert screen_lines(p) == q, screen_lines(p)
        p.tick(1, render=True)
        p.screen.image.save(out / 'clear-returns-empty-log.png')
        assert cartridge(p) == before, 'Browsing/clearing an already-empty tracker changed SRAM'
        result = {'main': '0cf671be0039e02a9bec41dffc7ac3752ef7e2e0',
                  'rom_sha256': hashlib.sha256(rom.read_bytes()).hexdigest(),
                  'fixture': 'dock-tech-7',
                  'steps': ['Resume', 'Select Port Report', 'Right Quest Log',
                            'Up/Down do not move', 'Select opens no-target tracker',
                            'A has no action and no prompt', 'Select Clear returns to same empty log'],
                  'quest_log': q, 'tracker': t, 'four_bank_sram_unchanged': True,
                  'start_note': 'Start on map: local is advice for another page. Tap Start here follows the existing global save-and-return-to-port action; excluded from passive checks.'}
        (out / 'report.json').write_text(json.dumps(result, indent=2) + '\n')
    finally:
        p.stop(save=False)
items = [('Empty Quest Log', 'quest-log-empty.png'),
         ('Select opens empty tracker', 'tracker-empty.png'),
         ('Clear returns to empty log', 'clear-returns-empty-log.png')]
sheet = Image.new('RGB', (984, 490), '#151e2d')
draw = ImageDraw.Draw(sheet)
for i, (title, filename) in enumerate(items):
    x = i * 328
    draw.text((x + 4, 5), title, fill='white')
    im = Image.open(out / filename)
    assert im.size == (160, 144)
    sheet.paste(im, (x + 84, 26))
    sheet.paste(im.resize((320, 288), Image.Resampling.NEAREST), (x + 4, 190))
sheet.save(out / 'empty-objectives-comparison.png')
print(json.dumps({'four_bank_sram_unchanged': True, 'report': str(out / 'report.json')}))
