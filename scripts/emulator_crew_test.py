#!/usr/bin/env python3
"""Verify ship sprites and dismissal of a contract loaded from a current-format save."""
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_clock_policy import assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, read_console_span
from generate_hangar_tiles import HULLS, flight_sprite, tile_rows
from emulator_interrupted_save import cartridge


def select_shipyard(emulator, action):
    for _ in range(6):
        if f">{action}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down")
    raise AssertionError(f"Shipyard action {action!r} missing: {screen_lines(emulator)}")


def browse_bumblebee(emulator):
    select_shipyard(emulator, "BUY SHIP")
    for _ in range(10):
        rows = screen_lines(emulator)
        if rows[1] == "Bumblebee":
            break
        press(emulator, "down")
    rows = screen_lines(emulator)
    assert rows[1] == "Bumblebee", rows
    press(emulator, "select")
    assert screen_lines(emulator)[11].split()[-2:] == ["Crew", "0>1"]
    press(emulator, "select")
    assert screen_lines(emulator) == rows
    return "NOT SOLD HERE" not in rows


def start_at_crew_shipyard(rom):
    for delay in range(0, 64, 2):
        emulator = boot(rom)
        emulator.tick(delay)
        press(emulator, "start", settle=2500)
        open_hub_option(emulator, "SHIPYARD")
        if browse_bumblebee(emulator):
            press(emulator, "b")
            return emulator
        emulator.stop(save=False)
    raise AssertionError("No tested starting galaxy had a Bumblebee for sale")


def fund_career(emulator):
    # Find the fresh balance followed by empty debt, cost basis and day count.
    # Change only fixture cash. The ROM writes SRAM through its usual save path.
    wram_base = 0xC000
    wram = bytes(emulator.memory[wram_base:0xD000])
    opening_balance = (1000).to_bytes(4, "little") + bytes(4 + 10 * 4 + 2)
    offset = wram.find(opening_balance)
    assert offset >= 0 and wram.find(opening_balance, offset + 1) == -1
    address = wram_base + offset
    emulator.memory[address:address + 4] = list((200000).to_bytes(4, "little"))
    press(emulator, "start", settle=450)


def assert_no_crew_menu(emulator):
    rows = screen_lines(emulator)
    assert rows[2].endswith("SHIPYARD"), rows
    assert not any(row.lstrip(">") == "CREW" for row in rows), rows


def verify_flight_sprite(emulator, out):
    hull = next(model for model in HULLS if model.name == "Bumblebee")
    expected = bytes(byte for tile in tile_rows(flight_sprite(hull)) for byte in tile)
    tile = 224
    start = 0x8000 + 16 * tile
    press(emulator, "b")
    open_hub_option(emulator, "GALAXY MAP")
    press(emulator, "a")
    press(emulator, "a", settle=1)
    for _ in range(125):
        emulator.tick(4)
        if (
            emulator.memory[0xFF40] & 2
            and emulator.memory[0xFE02] == tile
            and emulator.memory[0xFE03] & 8
            and bytes(emulator.memory[1, start : start + len(expected)]) == expected
            and "ARRIVING AT" in screen_lines(emulator)
        ):
            emulator.screen.image.save(out / "bumblebee-in-flight.png")
            return
    raise AssertionError("Purchased Bumblebee sprite did not appear in the arrival scene")


def open_roster(emulator):
    press(emulator, "select")
    press(emulator, "left")
    assert "PERSONNEL ROSTER" in screen_lines(emulator), screen_lines(emulator)


def assert_berth_icons(p,y,used,cap,palette):
    off=0x9800+32*y+18
    expected=bytes(55 if i>=cap else 54 if i<used else 53 for i in range(2))
    assert bytes(p.memory[0,off:off+2])==expected
    assert bytes(p.memory[1,off:off+2])==bytes([8|palette])*2


def assert_contract_panel(p,selected,skills,occupied):
    rows=screen_lines(p)
    assert rows[0]=="CREW CONTRACTS",rows
    for i,value in enumerate(skills):
        y=6+2*i
        off=0x9800+32*y
        role=9 if i==selected else 15
        for j in range(4):
            pos=off+32*(j//2)+1+j%2
            assert p.memory[0,pos]==60+4*i+j
            assert p.memory[1,pos]==role
        assert read_console_span(p,y,0,1)==(">" if i==selected else " ")
        assert read_console_span(p,y,3,8).strip()==("Pilot","Fighter","Trader","Engineer")[i]
        assert read_console_span(p,y,13,6)==("ABOARD" if i in occupied else "Vacant")
        assert int(read_console_span(p,y+1,8,2))==value
        meter=0x9800+32*(y+1)+10
        assert bytes(p.memory[0,meter:meter+10])==bytes(25+min(2,max(0,value-2*j)) for j in range(10))
        assert bytes(p.memory[1,meter:meter+10])==bytes([13 if i==selected else 11])*10
        assert p.memory[1,off]==(1 if i==selected else 0)
        assert p.memory[1,off+32+3]==(1 if i==selected else 0)
    assert p.memory[0xff4f]&1==0


def verify_personnel_panel(p, skills, before=None, after=None):
    """Actual background tiles, numeric meter values, and native pixels."""
    assert screen_lines(p)[0]=="PERSONNEL ROSTER"
    assert p.memory[1,0x9800+32*5+5]==3
    for i, raw in enumerate(skills):
        y=11+i
        assert read_console_span(p,y,0,6).strip()==("Pilot","Fight","Trade","Repair")[i]
        now,total=(before[i],after[i]) if after is not None else (raw,raw)
        if after is not None:
            assert screen_lines(p)[10]=="Ship skills Now>Hire"
            sep=">" if total>now else "="
            assert read_console_span(p,y,15,5)==f"{now:2d}{sep}{total:2d}"
            start=0x9800+32*y+18
            assert bytes(p.memory[1,start:start+2])==bytes([3 if total>now else 0])*2
        else:
            assert int(read_console_span(p,y,18,2))==raw
        start=0x9800+32*y+6
        # Check both halves independently, including mixed and odd boundaries.
        pips=[2]*now+[3]*(total-now)+[1]*(18-total)
        pairs={(1,1):77,(2,1):78,(2,2):79,(3,1):80,(2,3):81,(3,3):82}
        assert bytes(p.memory[0,start:start+9])==bytes(pairs[t] for t in zip(pips[::2],pips[1::2]))
        assert bytes(p.memory[1,start:start+9])==bytes([14])*9
    for y in range(5,10):
        start=0x9800+32*y
        assert bytes(p.memory[1,start:start+5]) == bytes([0x0f])*5
    assert len(p.screen.image.crop((0,40,40,80)).getcolors(maxcolors=1600)) >= 4
    assert p.memory[0xff4f]&1 == 0


def portrait_pixels(p):
    return p.screen.image.crop((0,40,40,80)).tobytes()


def panel_state(p):
    tiles = tuple(bytes(p.memory[0x9800+32*y:0x9800+32*y+20]) for y in range(18))
    attrs = tuple(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))
    # LCDC bit 4 selects unsigned 0x8000 or signed 0x9000 addressing.
    # GBDK set_bkg_data honors it; compare only referenced bank-1 patterns,
    # not inactive/unused tiles or the unrelated OBJ tile address space.
    unsigned = bool(p.memory[0xff40] & 0x10)
    used = sorted({tile for row, attributes in zip(tiles, attrs)
                   for tile, attr in zip(row, attributes) if attr & 8})
    patterns = []
    for tile in used:
        addr = 0x8000 + 16*tile if unsigned else 0x9000 + 16*(tile if tile < 128 else tile-256)
        patterns.append((tile, bytes(p.memory[1,addr:addr+16])))
    return tiles, attrs, tuple(patterns)


def measure_recruit_return(p, expected):
    # A full clear used to flash pale paper and expose the meter IDs as
    # letters. Keep the portrait page's header and meter bank throughout.
    heading = p.screen.image.crop((0, 0, 160, 32)).tobytes()
    p.button_press("up")
    try:
        for frame in range(1, 19):
            p.tick(1, render=True)
            assert p.screen.image.crop((0, 0, 160, 32)).tobytes() == heading
            for y in range(11, 15):
                off = 0x9800 + y * 32 + 6
                assert bytes(p.memory[1, off:off+9]) == bytes([14])*9
            if frame == 2:
                p.button_release("up")
            assert_speed(p)
            if panel_state(p)==expected:
                p.button_release("up")
                p.tick(3,render=True)
                assert panel_state(p)==expected
                return frame
    finally:
        p.button_release("up")
    raise AssertionError("Roster redraw exceeded 18 frames")


def verify_named_crew(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-named-crew-") as temp:
        rom = Path(temp) / "named-crew.gbc"
        shutil.copyfile(build_rom, rom)
        ram = subprocess.check_output([str(planner.resolve()), "--named-crew"])
        assert len(ram) == 32768
        rom.with_suffix(".gbc.ram").write_bytes(ram)
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        cash = screen_lines(emulator)[3]
        open_roster(emulator)
        rows = screen_lines(emulator)
        assert ">Hire Alyssa" in rows and "Berths: 0/1" in rows, rows
        skills = [7,5,3,10]
        wage = 3 * sum(skills)
        assert rows[8:10] == [f"+{wage} cr/warp", f"Total {wage} cr"], rows
        verify_personnel_panel(emulator, skills,[5,5,5,5],[7,5,5,10])
        assert_berth_icons(emulator,3,0,1,2)
        emulator.screen.image.save(out / "mercenary-hire.png")
        portrait=portrait_pixels(emulator)
        expected=panel_state(emulator)
        before=cartridge(emulator)
        press(emulator,"down")
        assert portrait_pixels(emulator)!=portrait, "Empty berth reused recruit portrait"
        emulator.screen.image.save(out / "mercenary-empty-berth.png")
        frames=measure_recruit_return(emulator,expected)
        print(f"Personnel portrait + complete UI return: {frames} frames",flush=True)
        assert portrait_pixels(emulator)==portrait, "Returning to recruit changed portrait"
        assert cartridge(emulator)==before, "Roster browsing wrote SRAM"
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert "Crew Alyssa" in rows and "Berths: 1/1" in rows, rows
        assert f"Wages: {wage} cr/warp" in rows, rows
        assert_berth_icons(emulator,3,1,1,2)
        press(emulator, "b")
        assert "PORT REPORT" in screen_lines(emulator)
        # Report owns its normal palettes; no portrait or gauge bank-1 attrs.
        assert all(not (v&8) for y in range(18) for v in emulator.memory[1,0x9800+32*y:0x9800+32*y+20])
        press(emulator, "b")
        assert screen_lines(emulator)[3] == cash, screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_roster(emulator)
        assert "Crew Alyssa" in screen_lines(emulator)
        press(emulator, "down")
        press(emulator, "a")
        assert "Confirm dismissal?" in screen_lines(emulator)
        assert portrait_pixels(emulator)==portrait, "Aboard portrait differs from hiring portrait"
        emulator.screen.image.save(out / "mercenary-dismiss.png")
        press(emulator, "b")
        assert ">Crew Alyssa" in screen_lines(emulator)
        press(emulator, "a")
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert "Hire Alyssa" in rows and "Berths: 0/1" in rows, rows
        assert "Wages: 0 cr/warp" in rows, rows
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_roster(emulator)
        assert ">Hire Alyssa" in screen_lines(emulator)
        assert "Berths: 0/1" in screen_lines(emulator)
        emulator.stop()


def verify_identity_overlay(build_rom,planner,out):
    # Check a real, maximum-size individual overlay, not just the six
    # unchanged base archetypes. The ordinary save codec supplies Sosumi's
    # actual home world and the controller opens his recruitment offer.
    root=Path(__file__).resolve().parents[1]
    identity=(root/"src/personnel_identities.h").read_text()
    base=(root/"src/personnel_tiles.h").read_text()
    def pattern(source,name):
        match=re.search(r"\b"+name+r"\[\]=\{([^}]+)\}",source)
        assert match,name
        return bytes(int(v,16) for v in re.findall(r"0x[0-9a-fA-F]+",match[1]))
    maps=re.search(r"personnel_identity_maps\[30\]\[25\]=\{([\s\S]*?)\};",identity)[1]
    expected_map=bytes(int(v) for v in re.findall(r"\d+",re.findall(r"\{([^}]+)\}",maps)[24]))
    overlay=pattern(identity,"identity_24")
    archetype=pattern(base,"personnel_0")
    assert len(overlay)==12*16 and len(archetype)==25*16
    with TemporaryDirectory(prefix="starport-personnel-identity-") as temp:
        rom=Path(temp)/"identity.gbc"
        shutil.copyfile(build_rom,rom)
        ram=subprocess.check_output([str(planner.resolve()),"--named-crew-sosumi"])
        assert len(ram)==32768
        rom.with_suffix(".gbc.ram").write_bytes(ram)
        p=boot(rom)
        press(p,"a",settle=1200)
        open_roster(p)
        assert ">Hire Sosumi" in screen_lines(p),screen_lines(p)
        actual_map=bytes(p.memory[0,0x9800+32*y+x]
                         for y in range(5,10) for x in range(0,5))
        assert actual_map==expected_map
        assert all(p.memory[1,0x9800+32*y+x]==0x0f
                   for y in range(5,10) for x in range(0,5))
        unsigned=bool(p.memory[0xff40]&0x10)
        for tile in set(expected_map):
            address=0x8000+16*tile if unsigned else 0x9000+16*(tile if tile<128 else tile-256)
            data,index=(overlay,tile-28) if tile>=28 else (archetype,tile)
            assert bytes(p.memory[1,address:address+16])==data[16*index:16*(index+1)]
        p.screen.image.save(out/"mercenary-sosumi-identity.png")
        expected=panel_state(p)
        before=cartridge(p)
        press(p,"down")
        frames=measure_recruit_return(p,expected)
        assert cartridge(p)==before
        print(f"Maximum-overlay recruit return: {frames} frames",flush=True)
        p.stop(save=False)


def gear_attrs(p):
    return tuple(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))

def assert_gear_counts(rows, counts):
    for row,label,count in zip((3,7,11),("LASERS","SHIELDS","GADGETS"),counts):
        assert rows[row]==label.ljust(17)+count, rows
    # Long names remain the full original 20-column text, not clipped.

def assert_loadout_diagrams(p, rows):
    for y in (3,7,11):
        used,cap=map(int,rows[y][-3:].split("/"))
        off=0x9800+32*y+12
        cells=bytes(p.memory[0,off:off+3])
        assert cells.count(222)==used and cells.count(221)==cap-used
        assert cells[cap:]==bytes([223])*(3-cap), (y,cells,rows)
        for slot in range(3):
            text=rows[y+1+slot]
            expected=223 if "(not available)" in text else 221 if "(empty)" in text else 222
            assert cells[slot]==expected,(y,slot,cells,text)
    for y in (15,16):
        value,cap=map(int,rows[y].split()[-1].split("/"))
        fill=min(40,value*40//cap) if cap else 0
        expected=bytes(225+max(0,min(8,fill-i*8)) for i in range(5))
        off=0x9800+32*y+15
        assert bytes(p.memory[0,off:off+5])==expected,(y,rows)
        role=2 if not cap else 5 if value<=cap//4 else 3 if value>=cap-cap//4 else 4
        assert bytes(p.memory[1,off:off+5])==bytes([role])*5

def check_equipment_overview(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-fitted-gear-") as temp:
        rom = Path(temp) / "equipment.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        press(emulator, "start", settle=6000)
        open_hub_option(emulator, "SHIPYARD")
        press(emulator, "select")
        rows = screen_lines(emulator)
        assert rows[0] == "INSTALLED EQUIPMENT", rows
        assert rows[4] == "1 Pulse laser" and rows[5] == "2 (not available)", rows
        assert rows[8] == "1 (not available)" and rows[12] == "1 (empty)", rows
        assert_gear_counts(rows,("1/1","0/0","0/1"))
        assert_loadout_diagrams(emulator,rows)
        attrs=gear_attrs(emulator)
        assert all(attrs[y]==bytes([1])*20 for y in (3,7,11)),attrs
        assert attrs[4]==bytes([2])*20 and attrs[5]==attrs[8]==bytes([6])*20
        assert attrs[12]==bytes(20), "Empty usable slot must differ from unavailable"
        emulator.screen.image.save(out / "installed-equipment-starting.png")
        press(emulator, "a")
        assert screen_lines(emulator) == rows, "Read-only overview accepted A"
        press(emulator, "b")
        select_shipyard(emulator, "BUY SHIP")
        assert "CURRENT SHIP" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "b")
        select_shipyard(emulator, "BUY EQUIPMENT")
        press(emulator, "right")
        press(emulator, "down")
        remembered = screen_lines(emulator)
        assert remembered[3] == "Catalog 2/2" and remembered[4] == "Reflective shield", remembered
        press(emulator, "b")
        select_shipyard(emulator, "SELL EQUIPMENT")
        press(emulator, "right")
        press(emulator, "right")
        press(emulator, "b")
        select_shipyard(emulator, "BUY EQUIPMENT")
        assert screen_lines(emulator) == remembered, "Sell browsing overwrote buy selection"
        emulator.stop(save=False)

        rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()), "--equipment-overview"]))
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_hub_option(emulator, "SHIPYARD")
        before = bytes(emulator.memory[0, 0xA000:0xBFFF]) + bytes([emulator.memory[0, 0xBFFF]])
        press(emulator, "select")
        rows = screen_lines(emulator)
        assert rows[4:7] == ["1 Morgan's laser", "2 Military laser", "3 (not available)"], rows
        assert rows[8:11] == ["1 Lightning 275/350", "2 Reflective 100/200", "3 (not available)"], rows
        assert rows[12:15] == ["1 5 extra cargo bays", "2 Auto-repair system", "3 Fuel compactor"], rows
        assert rows[16].endswith("/18"), rows
        assert_gear_counts(rows,("2/2","2/2","3/3"))
        assert_loadout_diagrams(emulator,rows)
        attrs=gear_attrs(emulator)
        assert attrs[4]==attrs[5]==attrs[12]==attrs[13]==attrs[14]==bytes([2])*20
        assert attrs[6]==attrs[10]==bytes([6])*20
        assert attrs[8]==bytes([3])*20 and attrs[9]==bytes([4])*20
        assert attrs[15]==attrs[16]==bytes([3])*20
        assert attrs[2]==bytes([2])*20 and attrs[17]==bytes([7])*20
        pixels=emulator.screen.image.convert("RGB").tobytes()
        emulator.screen.image.save(out / "installed-equipment.png")
        press(emulator,"b")
        press(emulator,"select")
        assert screen_lines(emulator)==rows and gear_attrs(emulator)==attrs
        assert emulator.screen.image.convert("RGB").tobytes()==pixels
        press(emulator, "b")
        after = bytes(emulator.memory[0, 0xA000:0xBFFF]) + bytes([emulator.memory[0, 0xBFFF]])
        assert before == after, "Viewing equipment wrote SRAM"
        select_shipyard(emulator, "BUY EQUIPMENT")
        full_lasers = screen_lines(emulator)
        assert "NO EQUIPMENT SLOTS" in full_lasers and full_lasers[17] == "A: Manage B: Back", full_lasers
        press(emulator, "a")
        managed = screen_lines(emulator)
        assert managed[0].endswith("SELL GEAR") and managed[3] == "Slot 1/3", managed
        assert managed[4] == "Morgan's laser" and managed[14] == "Review sale", managed
        press(emulator, "b")
        assert screen_lines(emulator) == full_lasers, "Manage return changed the buy selection"
        press(emulator, "right")
        assert "NO EQUIPMENT SLOTS" in screen_lines(emulator)
        press(emulator, "right")
        assert "NO EQUIPMENT SLOTS" in screen_lines(emulator)
        press(emulator, "down")
        duplicate = screen_lines(emulator)
        assert "ALREADY INSTALLED" in duplicate and "NO EQUIPMENT SLOTS" not in duplicate, duplicate
        press(emulator, "b")
        select_shipyard(emulator, "SELL EQUIPMENT")
        press(emulator, "down")
        press(emulator, "down")
        unavailable = screen_lines(emulator)
        assert "(not available)" in unavailable and unavailable[17] == "B: Back", unavailable
        press(emulator, "a")
        assert screen_lines(emulator) == unavailable
        after = bytes(emulator.memory[0, 0xA000:0xBFFF]) + bytes([emulator.memory[0, 0xBFFF]])
        assert before == after, "Browsing blocked equipment actions changed SRAM"
        emulator.stop(save=False)
    print("PASS: fitted gear, shield strength, special gear, unavailable slots, and catalog memory")


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-crew-") as temp:
        rom = Path(temp) / "crew.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = start_at_crew_shipyard(rom)
        assert_no_crew_menu(emulator)
        press(emulator, "b")
        fund_career(emulator)
        open_hub_option(emulator, "SHIPYARD")
        assert browse_bumblebee(emulator)
        press(emulator, "a")
        press(emulator, "a", settle=500)
        assert "Bumblebee SHIPYARD" in screen_lines(emulator)
        assert_no_crew_menu(emulator)
        verify_flight_sprite(emulator, out)
        emulator.stop()

        ram_file = rom.with_suffix(".gbc.ram")
        saved_contract = subprocess.check_output([str(planner.resolve()), "--preview-crew"])
        assert len(saved_contract) == 32768
        ram_file.write_bytes(saved_contract)
        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        shipyard = screen_lines(emulator)
        assert "Bumblebee SHIPYARD" in shipyard, shipyard
        assert shipyard[13].lstrip(">")=="CREW",shipyard
        emulator.screen.image.save(out/"shipyard-crew.png")
        cash_line = shipyard[3]
        select_shipyard(emulator, "CREW")
        rows = screen_lines(emulator)
        assert "Berths: 1/1" in rows and "Wages: 24 cr/warp" in rows, rows
        assert "Current skill: 7" in rows, rows
        assert_berth_icons(emulator,3,1,1,2)
        assert_contract_panel(emulator,0,[7,5,5,5],{0})
        before=cartridge(emulator)
        assert "A: Dismiss B: Back" in rows, rows
        emulator.screen.image.save(out / "saved-crew-contract.png")
        press(emulator, "down")
        vacant_role = screen_lines(emulator)
        assert vacant_role[17] == "B: Back", vacant_role
        assert_contract_panel(emulator,1,[7,5,5,5],{0})
        assert cartridge(emulator)==before, "Contract browsing wrote SRAM"
        emulator.screen.image.save(out / "saved-crew-vacant-role.png")
        press(emulator, "a")
        assert screen_lines(emulator) == vacant_role, "A on a vacant role must do nothing"
        press(emulator, "up")
        press(emulator, "a", settle=450)
        assert_no_crew_menu(emulator)
        assert cash_line in screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "SHIPYARD")
        assert_no_crew_menu(emulator)
        assert cash_line in screen_lines(emulator)
        emulator.stop()
    verify_named_crew(build_rom, planner, out)
    verify_identity_overlay(build_rom,planner,out)
    check_equipment_overview(build_rom, planner, out)
    print("PASS: ship sprites, saved crew restoration, named hiring and persistent dismissal")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
