#!/usr/bin/env python3
"""Controller-driven, native 160x144 buy/sell captures for all ten goods.

Only the initial cartridge fixture is synthesized by the host planner.
All subsequent state changes are ordinary controller input to the ROM.
"""
import argparse
from pathlib import Path
from emulator_resource_track import check_track
import shutil
import subprocess
from tempfile import TemporaryDirectory

from emulator_defeat_test import (
    boot, open_hub_option, press, screen_lines, trade_panel_data, glyph_address,
    read_console_span,
)
from emulator_interrupted_save import cartridge

GOODS = ("Water", "Furs", "Food", "Ore", "Games", "Blasters", "Medicine",
         "Machines", "Alien Crystals", "Robots")


def luminance(rgb):
    def linear(x):
        v = x / 255
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
    return sum(w * linear(v) for w, v in zip((.2126, .7152, .0722), rgb))


def check_panel(p, good, mode, price):
    rows = screen_lines(p)
    assert rows[17] == f"A: {mode} B: Cancel", rows
    assert rows[5] == f"Price: {price}", rows
    assert rows[10].startswith("Quantity: 1 / "), rows
    assert rows[11] == f"Total: {price}", rows
    patterns, caps = trade_panel_data()
    for y in range(5, 9):
        off = 0x9800 + 32 * y
        assert bytes(p.memory[0, off:off+4]) == bytes(range(192+4*(y-5), 196+4*(y-5)))
        assert bytes(p.memory[1, off:off+4]) == bytes([3])*4
        assert p.memory[0, off+4] == 209 and p.memory[1,off+4]==2, "Portrait divider missing"
        assert 16 <= p.memory[0, off+19] <= 25, "Rightmost digit missing"
    # Verify exact tile ownership and the split card's labels/attributes.
    divider = glyph_address(p,209)
    assert bytes(p.memory[0,divider:divider+16])==bytes((0,16))*8
    for y in (10,11):
        off=0x9800+32*y
        assert p.memory[0,off+10]==209
        assert bytes(p.memory[1,off:off+20])==bytes([1])*10+bytes([2])+bytes([6])*9
    assert read_console_span(p,10,0,10).strip()=="Quantity"
    assert read_console_span(p,10,11,9).strip()=="Total"
    assert bytes(p.memory[1,0x9800+32*3:0x9800+32*3+20])==bytes([5])*20
    hold = read_console_span(p,16,0,15).strip()
    assert hold.startswith("Hold "), hold
    used, after, cap = map(int, hold[5:].replace(">", "/").split("/"))
    assert used + int(rows[8].split()[-1]) == cap
    assert after == used + (1 if mode == "Buy" else -1)
    check_track(p,15,16,210,0,used,after,cap)
    at = glyph_address(p, 192)
    assert bytes(p.memory[0, at:at+256]) == patterns[good*256:(good+1)*256]
    off = 0x9800 + 32*17
    footer = bytes(p.memory[0, off:off+20])
    assert footer[0] == 95 and footer[12] == 96
    assert footer[1] == footer[13] == 0
    assert footer[2:2+len(mode)] == bytes(ord(c)-32 for c in mode)
    assert footer[14:20] == bytes(ord(c)-32 for c in "Cancel")
    assert bytes(p.memory[1, off:off+20]) == bytes([4])*20
    for tile in (95, 96):
        at = glyph_address(p, tile)
        assert bytes(p.memory[0, at:at+16]) == caps[(tile-95)*16:(tile-94)*16]
    image = p.screen.image.convert("RGB")
    assert image.size == (160,144)
    colors = set(image.crop((0,136,160,144)).getdata())
    assert len(colors) == 2, colors
    dark, light = sorted(luminance(c) for c in colors)
    assert (light+.05)/(dark+.05) >= 7, colors
    assert len(set(image.crop((0,40,32,72)).getdata())) >= 3
    # A genuinely light title/total panel, not just a palette ID.
    for box in ((0,24,160,32),(88,80,160,96)):
        colors=image.crop(box).getcolors()
        background=max(colors)[1]
        assert luminance(background)>.55,(box,colors)
        assert max((luminance(background)+.05)/(luminance(c)+.05) for _,c in colors)>=7,(box,colors)
    return image


def capture(rom, planner, output, baseline):
    output.mkdir(parents=True, exist_ok=True)
    patterns, caps = trade_panel_data()
    assert len(patterns) == 2560 and len(caps) == 32
    assert len({patterns[i:i+256] for i in range(0,2560,256)}) == 10
    art = set()
    for mode in ("Buy", "Sell"):
        with TemporaryDirectory() as tmp:
            local = Path(tmp)/"review.gbc"
            shutil.copyfile(rom, local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()), "--trade-panel-review"]))
            p = boot(local)
            try:
                press(p, "a", settle=1200)
                open_hub_option(p, "MARKET")
                if mode == "Sell":
                    press(p, "right")
                for good, name in enumerate(GOODS):
                    market = screen_lines(p)
                    assert market[4+good].startswith(">"), market
                    price = int(market[4+good].split()[-2])
                    saved = cartridge(p)
                    press(p, "a")
                    rows = screen_lines(p)
                    assert rows[3] == f"{mode}: {name}", rows
                    if baseline:
                        # The legacy dialog places one commodity icon at
                        # column 19, row 5. Validate its map/attribute
                        # ownership and decode only the other 19 cells.
                        pos = 0x9800 + 32*5 + 19
                        assert p.memory[0,pos] == 226, rows
                        assert p.memory[1,pos] == (2,3,3,3,2,4,5,4,6,4)[good], rows
                        legacy_price = read_console_span(p,5,0,19).strip()
                        assert legacy_price == f"Price: {price}", (legacy_price,rows)
                        image = p.screen.image.convert("RGB")
                    else:
                        image = check_panel(p, good, mode, price)
                        if mode == "Buy":
                            art.add(image.crop((0,40,32,72)).tobytes())
                            limit = int(rows[10].split()[-1])
                            if limit >= 2:
                                press(p, "up")
                                updated = screen_lines(p)
                                assert updated[10] == f"Quantity: 2 / {limit}", updated
                                assert updated[11] == f"Total: {price*2}", updated
                                used, cap = map(int,market[0].split("HOLD ")[1].split("/"))
                                assert read_console_span(p,16,0,15).strip() == f"Hold {used}>{used+2}/{cap}"
                                check_track(p,15,16,210,0,used,used+2,cap)
                                current = p.screen.image.convert("RGB")
                                for box in ((0,24,160,32),(0,40,40,72),(0,80,160,88),(0,112,160,128),(0,136,160,144)):
                                    assert current.crop(box).tobytes() == image.crop(box).tobytes()
                    assert image.size == (160,144)
                    image.save(output/f"trade-panel-{mode.lower()}-{good:02d}.png")
                    press(p, "b")
                    assert screen_lines(p) == market, "Cancel changed market data or cursor"
                    assert cartridge(p) == saved, "Cancel wrote cartridge state"
                    if good < 9:
                        press(p, "down")
            finally:
                p.stop(save=False)
    if not baseline:
        assert len(art) == 10
    print("PASS: all ten buy and sell panels captured at 160x144; Cancel leaves state unchanged")


if __name__ == "__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("rom",type=Path)
    cli.add_argument("planner",type=Path)
    cli.add_argument("output",type=Path)
    cli.add_argument("--baseline",action="store_true")
    args=cli.parse_args()
    capture(args.rom,args.planner,args.output,args.baseline)
