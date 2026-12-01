#!/usr/bin/env python3
"""Play into a combat defeat and verify the result after a cartridge restart."""
from pathlib import Path
from functools import lru_cache
import re
import shutil
import sys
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


@lru_cache(maxsize=1)
def terminal_data():
    header=(Path(__file__).resolve().parents[1]/"src/hub_landscape_tiles.h").read_text()
    def data(name):
        body=re.search(r"(?:static )?const uint8_t "+name+r"\[.*?\]=\{(.*?)\};",header,re.S).group(1)
        return tuple(map(int,re.findall(r"\d+",body)))
    signs=data("terminal_signs")
    return (data("terminal_map"),data("terminal_attrs"),
            tuple(tuple(signs[i:i+3]) for i in range(0,len(signs),3)),
            data("terminal_selected"),data("terminal_patterns"))

def terminal_label(p,item):
    m,attrs,signs,selected,_=terminal_data()
    x,y,w=signs[item]
    start=20*y+x
    off=0x9800+32*(y+3)+x
    actual=tuple(p.memory[0,off:off+w])
    ink=tuple(p.memory[1,off:off+w])
    base=m[start:start+w]
    if actual==base and ink==(15,)*w:return False
    if item<6 and actual==(selected[item],)+base[1:] and ink==(14,)*w:return True
    return None

EMPHASIS_BASE=128
EMPHASIS_CHARS="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz:"

@lru_cache(maxsize=1)
def font_preview_data():
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    def read(name,size):
        match=re.search(r"static const uint8_t "+name+r"\["+str(size)+r"u\]=\{(.*?)\};",source,re.S)
        return bytes(map(int,match.group(1).replace(","," ").split()))
    return read("ui_font_tiles",1520),read("ui_heading_tiles",848)

def glyph_address(p,tile):
    return 0x8000+16*tile if p.memory[0xff40]&0x10 else 0x9000+16*(tile if tile<128 else tile-256)

def preview_font_active(p):
    body,_=font_preview_data()
    off=glyph_address(p,ord("A")-32)
    return bytes(p.memory[0,off:off+16])==body[(ord("A")-32)*16:(ord("A")-31)*16]

def read_console_span(p,row,x=0,width=20,preview=None):
    off=0x9800+32*row+x
    tiles=p.memory[0,off:off+width]
    if preview is None:preview=preview_font_active(p)
    if not preview:return "".join(chr(tile+32) for tile in tiles)
    attrs=p.memory[1,off:off+width]
    _,heading=font_preview_data()
    result=[]
    for tile,at in zip(tiles,attrs):
        i=tile-EMPHASIS_BASE
        if not at&8 and 0<=i<len(EMPHASIS_CHARS):
            addr=glyph_address(p,tile)
            if bytes(p.memory[0,addr:addr+16])==heading[i*16:(i+1)*16]:
                result.append(EMPHASIS_CHARS[i]);continue
        result.append(chr(tile+32))
    return "".join(result)

@lru_cache(maxsize=1)
def dock_nameplate_data():
    root=Path(__file__).resolve().parents[1]
    source=(root/"src/dock_nameplate_tiles.h").read_text()
    variants={}
    for name,body in re.findall(r"\{ /\* ([^*]+) \*/(.*?)\},",source,re.S):
        variants[name]=bytes(map(int,re.findall(r"\d+",body)))
    catalog=(root/"src/ship_catalog.c").read_text()
    names=re.findall(r'\{\s*"([^"]+)",\s*\d+,[^\n]*\},',catalog)[:10]
    assert list(variants)==names and len(set(variants.values()))==10
    assert all(len(v)==9*16 for v in variants.values())
    return variants

def terminal_ship_name(p):
    off=0x9800+32*15+7
    if tuple(p.memory[0,off:off+9])!=tuple(range(242,251)):return None
    if bytes(p.memory[1,off:off+9])!=bytes([15])*9:return None
    addr=glyph_address(p,242)
    raw=bytes(p.memory[1,addr:addr+9*16])
    return next((name for name,tiles in dock_nameplate_data().items() if tiles==raw),None)

def terminal_hud(p):
    # Read the actual physical telemetry cells; logical compatibility
    # rows below are reconstructed from these, never from game memory.
    def text(x,y,n):
        return read_console_span(p,y,x,n).strip()
    name=text(0,0,11)
    day=text(11,0,9)
    credits=text(1,1,8)
    cargo=text(9,1,11)
    if p.memory[0,0x9820]!=213 or text(0,2,4)!="FUEL" or text(10,2,4)!="HULL":return None
    ship=terminal_ship_name(p)
    if not (name and re.fullmatch(r"Day \d{1,5}",day)
            and re.fullmatch(r"\d{1,8}",credits)
            and re.fullmatch(r"Cargo \d{1,2}/\d{1,2}",cargo) and ship):
        return None
    return name,day[4:],credits,cargo[6:],ship

def screen_lines(emulator):
    # GBDK's console map stores ASCII glyphs starting at tile 0 for space.
    preview=preview_font_active(emulator)
    rows=[read_console_span(emulator,row,preview=preview).strip() for row in range(18)]
    # Only mask actual published bank-1 dock tiles, not text or partial
    # screen data. Hub has a larger 8x9 viewport; service keeps 5x6.
    # Recover logical labels only from the actual native glyph tile
    # sequence and selection attributes, not from the expected row alone.
    if rows[17]=="SELECT: PORT INFO" and emulator.memory[1,0x9800+14*32]&8:
        hud=terminal_hud(emulator)
        for row in range(3,17):
            off=0x9800+32*row
            cells=emulator.memory[0,off:off+20]
            attrs=emulator.memory[1,off:off+20]
            rows[row]="".join(" " if at&8 else chr(v+0x20)
                              for v,at in zip(cells,attrs)).strip()
        labels=("MARKET","GALAXY MAP","SHIPYARD","SERVICE","BANK","CAREER","L:MKT R:MAP","A: OPEN B:TITLE")
        for item,(_,y,_) in enumerate(terminal_data()[2]):
            state=terminal_label(emulator,item)
            if state is not None:
                # Preserve semantic menu positions for controller tests.
                row=(8 if item==6 else 16 if item==7 else y+3)
                rows[row]=("> " if state else "")+labels[item]
        if hud:
            name,day,credits,cargo,ship=hud
            rows[1]=name
            rows[3]="Credits: "+credits
            rows[4]="Day "+day
            rows[5]=ship+" "+cargo+" bays"
            rows[14]=""
        return rows
    viewport = (12,7,8,9,166) if rows[17]=="START:SAVE SEL:INFO" else (15,5,5,6,123) if rows[3]=="SERVICE SHIP" else None
    if viewport is not None:
        x,y,w,h,last=viewport
        for row in range(y,y+h):
            offset=0x9800+32*row+x
            art=bytes(emulator.memory[0,offset:offset+w])
            attr=bytes(emulator.memory[1,offset:offset+w])
            if attr==bytes([15])*w and all(91<=v<=96 or 100<=v<=last for v in art):
                rows[row]="".join(chr(v+0x20) for v in emulator.memory[0,offset-x:offset]).strip()
    return rows


HUB_FOOTERS=("START:SAVE SEL:INFO","SELECT: PORT INFO")

def read_hub_fuel(p):
    """Exact fuel stays on Service, not a manufactured numeric hub row."""
    rows=screen_lines(p)
    m=re.search(r"Fuel (\d+/\d+)$",rows[4])
    if m:return m.group(1)
    assert rows[17]=="SELECT: PORT INFO",rows
    focus=next(row[2:] for row in rows if row.startswith("> "))
    open_hub_option(p,"SERVICE SHIP")
    fuel=screen_lines(p)[5]
    assert re.fullmatch(r"Fuel: \d+/\d+",fuel),fuel
    press(p,"b")
    for _ in range(6):
        if "> "+focus in screen_lines(p):return fuel[6:]
        press(p,"down",settle=80)
    raise AssertionError("Fuel inspection could not restore the original hub cursor")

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
