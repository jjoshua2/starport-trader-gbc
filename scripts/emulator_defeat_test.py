#!/usr/bin/env python3
"""Play into a combat defeat and verify the result after a cartridge restart."""
from pathlib import Path
import shutil
import sys
import os
import re
from functools import lru_cache
from tempfile import TemporaryDirectory

from pyboy import PyBoy
from emulator_ending_art_test import check_ending_art


def boot(rom):
    emulator = PyBoy(str(rom), window="null", sound_emulated=False, fast_mode=True)
    emulator.set_emulation_speed(0)
    emulator.tick(420)
    return emulator


def press(emulator, button, settle=240):
    emulator.button_press(button)
    emulator.tick(2)
    emulator.button_release(button)
    emulator.tick(settle)


# Match only the declared page-local art. Do not hide unexpected text,
# half-drawn rows, incorrect bank attributes or a damaged frame.
STORY_RAIL = bytes([244,242,242,243,242,242,242,242,242,243,243,242,242,242,242,242,243,242,242,244])
STORY_RAIL_ATTR = bytes([8])*19+bytes([40])

def story_frame_matches(p, first, last, rail):
    for y in range(first,last+1):
        offset=0x9800+32*y
        tile=241 if y==first else 244 if y==last else 240
        if (p.memory[0,offset],p.memory[0,offset+19])!=(tile,tile):
            return False
        if (p.memory[1,offset],p.memory[1,offset+19])!=(8,40):
            return False
    offset=0x9800+32*rail
    return (bytes(p.memory[0,offset:offset+20])==STORY_RAIL and
            bytes(p.memory[1,offset:offset+20])==STORY_RAIL_ATTR)

def check_story_frame(p, first, last, rail):
    assert story_frame_matches(p,first,last,rail), "Missing native story frame"
    # Actual native pixels, rather than non-text tile IDs alone.
    image=p.screen.image.convert("RGB")
    assert len(image.crop((0,rail*8,160,(rail+1)*8)).getcolors())>=3
    assert len(image.crop((0,first*8,8,(last+1)*8)).getcolors())>=3

def story_font_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match, name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def story_tile_bytes(p,bank,tile,count):
    # The GBDK background tile addressing follows LCDC bit 4.
    return b"".join(bytes(p.memory[bank,addr:addr+16])
                    for i in range(tile,tile+count)
                    for addr in [0x8000+16*i if p.memory[0xff40]&0x10
                                 else 0x9000+16*(i if i<128 else i-256)])

def check_story_heading(p,row,title):
    preview=os.environ.get("STORY_FONT_REVIEW")=="1"
    offset=0x9800+32*row
    expected_tiles=bytes(200+ord(c)-65 if preview and "A"<=c<="Z" else ord(c)-32
                         for c in title.ljust(20))
    expected_attrs=bytes(9 if preview and "A"<=c<="Z" else 1 for c in title.ljust(20))
    assert bytes(p.memory[0,offset:offset+20])==expected_tiles,title
    assert bytes(p.memory[1,offset:offset+20])==expected_attrs,title
    if preview:
        assert story_tile_bytes(p,0,0,95)==story_font_data("ui_font_tiles")
        assert story_tile_bytes(p,1,200,26)==story_font_data("ui_heading_tiles")[:26*16]

def moon_offer_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/moon_offer_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match,name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def wide_moon_matches(p):
    for y in range(2,10):
        off=0x9800+32*y
        if bytes(p.memory[1,off:off+20])!=bytes([14 if y<7 else 15])*20:
            return False
    return True

def check_wide_moon(p):
    assert wide_moon_matches(p)
    tiles=moon_offer_data("moon_offer_tiles")
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    assert bytes(v for y in range(2,10) for v in p.memory[0,0x9800+32*y:0x9800+32*y+20])==moon_offer_data("moon_offer_map")
    assert bytes(v for y in range(2,10) for v in p.memory[1,0x9800+32*y:0x9800+32*y+20])==moon_offer_data("moon_offer_attrs")
    image=p.screen.image.convert("RGB")
    assert len(image.crop((0,16,160,56)).getcolors())==4
    assert len(image.crop((0,56,160,80)).getcolors())==4
    return image.crop((0,16,160,80)).tobytes()

@lru_cache(maxsize=None)
def jarek_offer_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/jarek_offer_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match,name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def wide_jarek_matches(p):
    return bytes(p.memory[1,0x9800:0x9800+384])==jarek_offer_data("jarek_offer_attrs")[:384]

def jarek_divider_matches(p):
    offset=0x9800+16*32
    return (bytes(p.memory[0,offset:offset+20])==jarek_offer_data("jarek_offer_map")[16*32:16*32+20]
            and bytes(p.memory[1,offset:offset+20])==jarek_offer_data("jarek_offer_attrs")[16*32:16*32+20])

def check_wide_jarek(p):
    assert wide_jarek_matches(p)
    tiles=jarek_offer_data("jarek_offer_tiles")
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    assert bytes(p.memory[0,0x9800+12:0x9800+16*32])==jarek_offer_data("jarek_offer_map")[12:16*32]
    assert bytes(p.memory[0,0x9800+17*32:0x9800+18*32])==jarek_offer_data("jarek_offer_map")[17*32:]
    image=p.screen.image.convert("RGB")
    offset=0x9800+16*32
    if jarek_divider_matches(p):
        assert len(image.crop((0,128,160,136)).getcolors())>=3
    else:
        warning=bytes(p.memory[0,offset:offset+20])
        assert warning in tuple(bytes(ord(c)-32 for c in text.ljust(20)) for text in ("No free berth","Unavailable")),warning
        assert bytes(p.memory[1,offset:offset+20])==bytes([5])*20
    assert len(image.crop((96,24,136,64)).getcolors())==4
    assert len(image.crop((0,16,80,64)).getcolors())==4
    return image.crop((0,0,160,96)).tobytes()

def screen_lines(emulator):
    # GBDK's console map stores ASCII glyphs starting at tile 0 for space.
    rows = []
    for row in range(18):
        first_tile = 0x9800 + row * 32
        tiles = emulator.memory[first_tile : first_tile + 20]
        rows.append("".join(chr(tile + 0x20) for tile in tiles).strip())
    # Only mask actual published bank-1 dock tiles, not text or partial
    # screen data. Hub has a larger 8x9 viewport; service keeps 5x6.
    viewport = (12,7,8,9,166) if rows[17]=="START:SAVE SEL:INFO" else (15,5,5,6,123) if rows[3]=="SERVICE SHIP" else None
    if viewport is not None:
        x,y,w,h,last=viewport
        for row in range(y,y+h):
            offset=0x9800+32*row+x
            art=bytes(emulator.memory[0,offset:offset+w])
            attr=bytes(emulator.memory[1,offset:offset+w])
            if attr==bytes([15])*w and all(91<=v<=96 or 100<=v<=last for v in art):
                rows[row]="".join(chr(v+0x20) for v in emulator.memory[0,offset-x:offset]).strip()
    story=(4,15,16) if rows[0].startswith("FLIGHT ACADEMY ") else (2,5,14) if rows[0]=="SPECIAL EVENT" else None
    if story and story_frame_matches(emulator,*story):
        first,last,rail=story
        for y in range(first,last+1):
            offset=0x9800+32*y
            rows[y]="".join(chr(v+0x20) for v in emulator.memory[0,offset+1:offset+19]).strip()
        rows[rail]=""
        # Decode only the declared medium heading cells, never arbitrary
        # art or an incorrect palette. The exact tile/attribute/pattern
        # checks above independently verify the real candidate font.
        heading_row=2 if first==4 else 6
        offset=0x9800+32*heading_row
        rows[heading_row]="".join(
            chr(v-200+65) if a==9 and 200<=v<=225 else chr(v+32)
            for v,a in zip(emulator.memory[0,offset:offset+20],
                           emulator.memory[1,offset:offset+20])).strip()
    if rows[0]=="SPECIAL EVENT" and wide_moon_matches(emulator):
        for y in range(2,10):
            rows[y]=""
        offset=0x9800+32*10
        rows[10]="".join(
            chr(v-200+65) if a==9 and 200<=v<=225 else chr(v+32)
            for v,a in zip(emulator.memory[0,offset:offset+20],
                           emulator.memory[1,offset:offset+20])).strip()
    if os.environ.get("STORY_JAREK_REVIEW")=="1" and wide_jarek_matches(emulator):
        rows[0]="".join(chr(v+32) for v in emulator.memory[0,0x9800:0x9800+12]).strip()
        for y in range(1,12):rows[y]=""
        if jarek_divider_matches(emulator):rows[16]=""
        offset=0x9800+32*12
        rows[12]="".join(chr(v-200+65) if a==9 and 200<=v<=225 else chr(v+32)
            for v,a in zip(emulator.memory[0,offset:offset+20],
                           emulator.memory[1,offset:offset+20])).strip()
    return rows


def open_hub_option(emulator, label):
    # The hub's short SERVICE label opens the same full SERVICE SHIP page.
    displayed="SERVICE" if label=="SERVICE SHIP" else label
    for _ in range(6):
        if f"> {displayed}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down", settle=80)
    raise AssertionError(f"Spaceport menu selection {label!r} missing: {screen_lines(emulator)}")


def fight_until_defeat(emulator):
    press(emulator, "select")
    press(emulator, "up")
    press(emulator, "right")
    press(emulator, "right")
    assert "IMPOSSIBLE" in "".join(screen_lines(emulator)), "Failed to choose Impossible"
    press(emulator, "a", settle=6000)

    for voyage in range(1, 21):
        open_hub_option(emulator, "SHIPYARD")
        press(emulator, "a")  # Refill fuel. Leave damage from previous fights.
        while screen_lines(emulator)[3]=="FLIGHT TIP":press(emulator,"b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        press(emulator, "a")
        press(emulator, "a", settle=900)
        for _ in range(100):
            rows = screen_lines(emulator)
            if "SHIP DESTROYED" in rows:
                return voyage
            if "SPACE ENCOUNTER" not in rows:
                break
            if rows[12].endswith("B CANCEL"):
                press(emulator, "a")
            else:
                press(emulator, "b" if "A OK B PASS ST SAVE" in rows else "select")
        else:
            raise AssertionError(f"Encounter never resolved on voyage {voyage}: {rows}")
    raise AssertionError("Fighting through twenty voyages never destroyed the ship")


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-defeat-") as temp:
        rom = Path(temp) / "defeat.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        voyage = fight_until_defeat(emulator)
        ending = screen_lines(emulator)
        assert ending[11].startswith("Worth: ") and ending[14]=="Level: IMPOSSIBLE",ending
        art=check_ending_art(emulator,"defeat")
        emulator.screen.image.save(out / "defeat-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. SHIP LOST" in rankings and "2. EMPTY" in rankings, rankings
        emulator.screen.image.save(out / "defeat-rankings.png")
        emulator.stop()
        ram = Path(f"{rom}.ram")
        saved_result = ram.read_bytes()

        emulator = boot(rom)
        assert "A: LAST RESULT" in screen_lines(emulator)
        assert "A: CONTINUE" not in screen_lines(emulator)
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == ending, "Last Result did not restore the exact defeat result"
        assert check_ending_art(emulator,"defeat")==art
        press(emulator, "start")
        assert "START A NEW CAREER" in screen_lines(emulator)
        press(emulator, "b")
        assert screen_lines(emulator) == ending, "Canceling a new career did not restore the result"
        press(emulator, "a")
        assert screen_lines(emulator) == rankings, "Continuing changed the recorded defeat rankings"
        emulator.stop()
        assert ram.read_bytes() == saved_result, "Viewing a saved defeat changed the cartridge save"
    print(f"PASS: controller defeat on voyage {voyage}, exact result and single ranking after restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
