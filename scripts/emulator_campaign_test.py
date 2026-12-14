#!/usr/bin/env python3
"""Buy the original moon, power-cycle, fly to Utopia, win and restore ranking."""
from pathlib import Path
import shutil
import os
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, read_console_span, HUB_FOOTERS, read_hub_fuel, check_story_frame, check_story_heading, check_wide_moon, check_wide_jarek, check_wide_experiment, check_quest_offer, active_quest_scene, quest_art_rows, quest_scene_details
from emulator_interrupted_save import BANK, cartridge
from emulator_menu_clear_latency import planes, pixels
from profile_startup import symbols
from generate_encounter_tiles import SPECIALS
from emulator_defeat_test import quest_page_summary, graphical_footer


def check_final_flight(rom, planner, out):
    for retire, fixture, title in (
            (True, "--market-local-event", "CAREER COMPLETE"),
            (False, "--continuous-audio-defeat", "SHIP DESTROYED")):
        with TemporaryDirectory() as tmp:
            local = Path(tmp) / "career.gbc"
            shutil.copyfile(rom, local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([planner, fixture]))
            p = boot(local)
            try:
                press(p, "a", 1200)
                if retire:
                    open_hub_option(p, "CAREER")
                    press(p, "a")
                press(p, "a", 35)
                saved = cartridge(p)
                for row in range(18):
                    base = 0x9800 + 32*row
                    assert all(9 <= a <= 13 for a in p.memory[1,base:base+20]), row
                p.screen.image.save(out / ("retirement-sunset.png" if retire else "defeat-orbit.png"))
                if retire:
                    press(p, "a", 25)  # Skip stops at scores, even with A.
                else:
                    p.tick(125, render=True)
                assert title in screen_lines(p), screen_lines(p)
                assert cartridge(p) == saved
            finally:
                p.stop(save=False)


def verify_contact_art(emulator, name):
    # Independently project the original authored special silhouette to
    # the new 32x24 enemy art; verify all twelve native tile payloads.
    rows = SPECIALS[name]
    expected = bytearray()
    for ty in range(3):
        for tx in range(4):
            for yy in range(8):
                lo = hi = 0
                for xx in range(8):
                    pix = ".123".index(rows[(ty*8+yy)*16//24][(tx*8+xx)*24//32])
                    lo = (lo << 1) | (pix & 1)
                    hi = (hi << 1) | (pix >> 1)
                expected.extend((lo, hi))
    start = 0x8000 + 16 * 207
    assert emulator.memory[0xFF40] & 2, "Encounter sprites hidden"
    assert bytes(emulator.memory[1, start:start + len(expected)]) == expected, name
    for row in range(3):
        for col in range(4):
            addr = 0xFE00 + 4*(18+row*4+col)
            y, x, tile, attr = emulator.memory[addr:addr+4]
            assert (x, y)==(128+8*col, 40+8*row), (name,row,col,x,y)
            assert tile==207+row*4+3-col and attr & 0x28==0x28, (name,tile,attr)


def fixture(build_rom, planner, directory, name):
    rom = Path(directory) / (name + ".gbc")
    shutil.copyfile(build_rom, rom)
    saved = subprocess.check_output([Path(planner).resolve(), "--campaign-" + name])
    assert len(saved) == 32768
    rom.with_suffix(".gbc.ram").write_bytes(saved)
    return rom


def event_attributes(emulator):
    return tuple(bytes(emulator.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))


def check_event_art(emulator):
    attrs=event_attributes(emulator)
    assert all(attrs[y]==bytes([8])+bytes([14])*18+bytes([40]) for y in range(2,6)),attrs
    check_story_frame(emulator,2,5,14)
    assert attrs[0]==bytes([1])*20
    pixels=emulator.screen.image.convert("RGB").crop((8,16,152,48))
    assert len(pixels.getcolors())==4
    assert len({pixels.crop((x,y,x+8,y+8)).tobytes() for y in range(0,32,8) for x in range(0,144,8)})>=12
    return pixels.tobytes()


# These are actual different disclosed scenes, not just recolored repeats.
DISTINCT_SCENES = {
    "AMBASSADOR JAREK", "JONATHAN WILD", "MORGAN'S REACTOR",
    "GEMULON RESCUED", "SPACE MONSTER", "DRAGONFLY SIGHTING",
    "SCARAB DESTROYED", "DANGEROUS EXPERIMENT", "MERCHANT PRINCE",
    "SEALED CARGO", "ALIEN INVASION",
}
observed_scenes = {}


def open_event(emulator, title, dynamic=None, warning=None, accept=True):
    moon=title=="MOON FOR SALE" and os.environ.get("STORY_WIDE_REVIEW")=="1"
    scene=active_quest_scene(title)
    immersive=scene is not None
    wide=moon or immersive
    title_row=quest_art_rows(scene) if immersive else 10 if moon else 6
    footer="A: Accept B: Back" if accept else "B: Back"
    press(emulator, "select")
    # Measure full dialogue tilemap publication, not the first drawn
    # pixel. Art and attributes are published before the final footer.
    emulator.button_press("a")
    for frames in range(1,13):
        emulator.tick(1,render=False)
        if frames==2:
            emulator.button_release("a")
        assert_speed(emulator)
        rows=screen_lines(emulator)
        if immersive:
            details=quest_scene_details(scene,dynamic)
            complete=(rows[title_row:16]==details and rows[16]==(warning or "") and rows[17]==footer and rows[0].isalpha())
        else:
            complete=rows[15]=="" and rows[17]==footer and (not warning or rows[13]==warning)
        if rows[title_row]==title and complete:
            emulator.button_release("a")
            emulator.tick(2,render=True)
            break
    else:
        emulator.button_release("a")
        # Preserve late actual-ROM visual evidence, but never waive the
        # original 12-frame gate or publish it as a passing screenshot.
        key={"jarek":"JAREK_LATE_CAPTURE","experiment":"EXPERIMENT_LATE_CAPTURE"}.get(scene["id"],"QUEST_OFFER_LATE_CAPTURE") if immersive else "MOON_LATE_CAPTURE"
        diagnostic=os.environ.get(key)
        if wide and diagnostic:
            emulator.tick(120,render=True)
            emulator.screen.image.save(Path(diagnostic))
        raise AssertionError(f"Event {title} took more than 12 frames: {rows}")
    print(f"Complete event dialogue {title}: {frames} frames",flush=True)
    assert title in screen_lines(emulator), screen_lines(emulator)
    assert screen_lines(emulator)[title_row]==title,screen_lines(emulator)
    check_story_heading(emulator,title_row,title)
    if moon:
        check_wide_moon(emulator)
    elif immersive:
        check_quest_offer(emulator,title,warning=warning,dynamic=dynamic,accept=accept)
    else:
        check_event_art(emulator)
    if title in DISTINCT_SCENES:
        # Compare actual displayed tile patterns, independent of palette and
        # tile numbering. A recolored copy alone must not pass this check.
        cells=bytes(v for y in (range(1,title_row) if immersive else range(2,10) if moon else range(2,6))
                    for v in emulator.memory[0,0x9800+32*y+(0 if wide else 1):0x9800+32*y+(20 if wide else 19)])
        # GBDK background writes follow LCDC.4; sprite memory's unsigned
        # base is not necessarily the background tile data address.
        def pattern(tile):
            if emulator.memory[0xff40]&0x10:
                addr=0x8000+16*tile
            else:
                addr=0x9000+16*(tile if tile<128 else tile-256)
            return bytes(emulator.memory[1,addr:addr+16])
        shape=b"".join(pattern(v) for v in cells)
        assert len(set(shape[i:i+16] for i in range(0,len(shape),16)))>=12
        # The invasion offer and successful warning intentionally share
        # the same quest illustration; the other categories differ.
        invasion_titles={"GEMULON RESCUED","ALIEN INVASION"}
        for name, prior in observed_scenes.items():
            same_scene=name==title or ({name,title}==invasion_titles and os.environ.get("STORY_QUEST_OFFERS_REVIEW")!="1")
            assert (shape==prior)==same_scene,(title,name,"incorrect scene geometry")
        observed_scenes[title]=shape
    if title in DISTINCT_SCENES:
        emulator.screen.image.save(Path("build/smoke")/("event-"+title.lower().replace(" ","-").replace("'","")+".png"))


def check_additional_event_art(build_rom,planner):
    from emulator_interrupted_save import cartridge
    with TemporaryDirectory(prefix="starport-additional-event-art-") as temp:
        for fixture_name,title,detail in (
            ("sealed-cargo","SEALED CARGO","Contents unknown."),
            ("invasion-offer","ALIEN INVASION","Deadline: 6 warps"),
        ):
            p=boot(fixture(build_rom,planner,temp,fixture_name))
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                open_event(p,title)
                assert detail in screen_lines(p),screen_lines(p)
                press(p,"b")
                assert cartridge(p)==before,"Browsing an illustrated offer changed SRAM"
            finally:
                p.stop(save=False)


def check_passenger_and_invasion(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-quests-") as temp:
        rom = fixture(build_rom, planner, temp, "jarek")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "AMBASSADOR JAREK")
        assert "Needs one free berth" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Jarek to Devidia" in screen_lines(emulator)
        assert any(row.startswith("1 berth res") for row in screen_lines(emulator))
        emulator.screen.image.save(out / "campaign-jarek.png")
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        press(emulator, "right")
        assert "Jarek to Devidia" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "jarek-delivery")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "JAREK ARRIVES")
        assert "Trader skill +1" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "No open quests" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "gemulon")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "GEMULON RESCUED")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "a")
        assert "FUEL COMPACTOR" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-compactor.png")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_hub_option(emulator, "SHIPYARD")
        assert screen_lines(emulator)[5]=="Fuel  18/18", screen_lines(emulator)
        emulator.stop()


def check_wild(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-wild-") as temp:
        rom = fixture(build_rom, planner, temp, "wild")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "JONATHAN WILD")
        rows = screen_lines(emulator)
        first=quest_art_rows(active_quest_scene("JONATHAN WILD"))+1 if active_quest_scene("JONATHAN WILD") else 7
        assert rows[first:first+3] == ["Smuggle Wild to", "Kravat.", "Beware police!"], rows
        assert "Beam laser or better" in rows
        from emulator_interrupted_save import cartridge
        before=cartridge(emulator)
        art=check_quest_offer(emulator,"JONATHAN WILD") if active_quest_scene("JONATHAN WILD") else check_event_art(emulator)
        press(emulator,"b")
        assert all(not (v&8) for row in event_attributes(emulator) for v in row)
        assert cartridge(emulator)==before,"Canceling event changed SRAM"
        press(emulator,"a")
        assert (check_quest_offer(emulator,"JONATHAN WILD") if active_quest_scene("JONATHAN WILD") else check_event_art(emulator))==art
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        assert event_attributes(emulator)[6]==bytes([3])*20
        assert check_event_art(emulator)!=art
        press(emulator, "b")
        press(emulator, "right")
        assert "Wild to Kravat" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        press(emulator, "right")
        assert "Wild to Kravat" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "wild-delivery")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "WILD ARRIVES")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "left")
        rows = screen_lines(emulator)
        preview=rows[9]=="Ship now>hire"
        assert ">Hire: Zeethibal" in rows and rows[14]==("Pay 0cr/warp" if preview else "Pay: 0 cr"), rows
        # Verify the actual label and right-aligned numeric cells separately.
        # A two-digit skill has two spaces after Pilot in the new roster.
        assert read_console_span(emulator,10,6,7).strip()=="Pilot", rows
        assert read_console_span(emulator,10,17 if preview else 13,2)=="10", rows
        assert read_console_span(emulator,11,6,7).strip()=="Fighter", rows
        assert read_console_span(emulator,11,17 if preview else 13,2).strip()=="8", rows
        emulator.screen.image.save(out / "campaign-zeethibal.png")
        press(emulator, "a", settle=1200)
        assert "Crew: Zeethibal" in screen_lines(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        press(emulator, "left")
        rows = screen_lines(emulator)
        assert "Crew: Zeethibal" in rows and "Wages: 0 cr/warp" in rows, rows
        emulator.stop()


def check_cargo_quests(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-cargo-quests-") as temp:
        rom = fixture(build_rom, planner, temp, "tribbles")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "MERCHANT PRINCE")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Tribbles: 1" in screen_lines(emulator), screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 1000" in screen_lines(emulator)
        press(emulator, "select")
        press(emulator, "right")
        assert "Tribbles: 1" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "tribble-sale")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "TRIBBLE BUYER",dynamic={"tribble_reward":"Reward: 50000 cr"})
        assert "Reward: 50000 cr" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "b")
        assert "Credits: 51000" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "reactor")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "MORGAN'S REACTOR",dynamic={"wild_leaves":""})
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Reactor to Nix" in screen_lines(emulator)
        assert any(row.startswith("18 safe warps") for row in screen_lines(emulator))
        emulator.screen.image.save(out / "campaign-reactor.png")
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Gnat 0/0 bays" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "reactor-delivery")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "REACTOR DELIVERED")
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "a")
        assert "MORGAN'S LASER" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-morgan-laser.png")
        press(emulator, "b")
        press(emulator, "b")
        assert "Gnat 0/15 bays" in screen_lines(emulator)
        emulator.stop()


def check_lottery(build_rom, planner):
    with TemporaryDirectory(prefix="starport-lottery-") as temp:
        rom = fixture(build_rom, planner, temp, "lottery")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 1000" in screen_lines(emulator)
        open_event(emulator, "LOTTERY WINNER")
        assert "Reward: 1000 cr" in screen_lines(emulator)
        press(emulator, "b")  # Cancel does not claim the prize.
        press(emulator, "b")
        assert "Credits: 1000" in screen_lines(emulator)
        open_event(emulator, "LOTTERY WINNER")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "a")  # Repeated A must not pay again.
        press(emulator, "b")
        press(emulator, "b")
        assert "Credits: 2000" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 2000" in screen_lines(emulator)
        press(emulator, "select")
        press(emulator, "a")
        assert "LOTTERY WINNER" not in screen_lines(emulator)
        emulator.stop()


def check_boss_quests(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-bosses-") as temp:
        rom = fixture(build_rom, planner, temp, "monster-offer")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "SPACE MONSTER")
        assert "Reward: 15000 cr" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Monster at Acamar" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "monster-fight")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "QUEST ENCOUNTER" in screen_lines(emulator)
        assert "Space monst" in screen_lines(emulator)
        verify_contact_art(emulator, "monster")
        emulator.screen.image.save(out / "campaign-monster.png")
        press(emulator, "a", settle=1200)
        assert "Credits: 1000" in screen_lines(emulator)
        open_event(emulator, "MONSTER DEFEATED")
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "b")
        assert "Credits: 16000" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 16000" in screen_lines(emulator)
        press(emulator, "select")
        assert "R: Quests  SEL: News" in screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "dragonfly-clue")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "DRAGONFLY SIGHTING",dynamic={"dragonfly_target":"Melina"})
        assert "Melina" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "right")
        assert "Fly: Melina" in screen_lines(emulator)
        emulator.stop()

        # Open the original Baratas newspaper before following the clue.
        rom = fixture(build_rom, planner, temp, "dragonfly-clue")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        press(emulator, "select")
        press(emulator, "a", settle=1200)
        assert "Investigators spot" in screen_lines(emulator), screen_lines(emulator)
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "dragonfly-fight")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "QUEST ENCOUNTER" in screen_lines(emulator)
        assert "Dragonfly" in screen_lines(emulator)
        verify_contact_art(emulator, "dragonfly")
        emulator.screen.image.save(out / "campaign-dragonfly.png")
        press(emulator, "a", settle=1200)
        open_event(emulator, "DRAGONFLY DESTROYED")
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "a")
        assert "LIGHTNING SHIELD" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-lightning-shield.png")
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        assert "R: Quests  SEL: News" in screen_lines(emulator)
        press(emulator, "right")
        assert "No open quests" in screen_lines(emulator)
        emulator.stop()
    print("PASS: monster and Dragonfly controller combat, reward and cold resume")


def check_scarab(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-scarab-") as temp:
        rom = fixture(build_rom, planner, temp, "scarab-reward")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "SCARAB DESTROYED")
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "a")
        assert "UPGRADE HULL" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_hub_option(emulator, "SHIPYARD")
        assert any(row.startswith("Hull 150/150") for row in screen_lines(emulator)), screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-scarab-hull.png")
        emulator.stop()

        # The last contact ends in a reactor loss, even with 150/150 hull.
        # 1,000 cash + 75% of the Gnat and pulse laser - 500 for a Flea.
        rom = fixture(build_rom, planner, temp, "scarab-meltdown")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert "Your hull: 150/150" in rows and "> PASS" in rows, rows
        press(emulator, "b", settle=1200)
        rows = screen_lines(emulator)
        assert "Flea 0/10 bays" in rows and "Credits: 9500" in rows, rows
        emulator.stop(save=True)
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert rows[4] in ("Day 3", "Day 3 Fuel 20/20") and "Credits: 9500" in rows, rows
        emulator.stop(save=False)
        print("PASS: Scarab hull insurance after meltdown and cold resume")


def check_experiment(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-experiment-") as temp:
        rom = fixture(build_rom, planner, temp, "experiment")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "DANGEROUS EXPERIMENT")
        press(emulator, "a", settle=1200)
        press(emulator, "b")
        press(emulator, "right")
        rows=screen_lines(emulator)
        assert "Experiment at Daled" in rows and "10 warps left" in rows,rows
        emulator.stop()

        rom = fixture(build_rom, planner, temp, "experiment-reward")
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_event(emulator, "EXPERIMENT STOPPED")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_hub_option(emulator, "GALAXY MAP")
        assert "SEL: Singularity" in screen_lines(emulator)
        press(emulator, "select")
        assert "SEL: Tech view" in screen_lines(emulator)
        press(emulator, "down")
        press(emulator, "a")
        assert "Use singularity?" in screen_lines(emulator)
        assert "No fuel or time cost" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-singularity.png")
        press(emulator, "b")
        assert "SEL: Tech view" in screen_lines(emulator)
        press(emulator, "a")
        press(emulator, "a", settle=1200)
        for _ in range(100):
            rows = screen_lines(emulator)
            if "SPACE ENCOUNTER" not in rows:
                break
            hostile = any(line.startswith("> ATTACK") for line in rows[13:17])
            press(emulator, "b" if hostile else "a", settle=150)
        else:
            raise AssertionError("Singularity voyage did not resolve")
        assert screen_lines(emulator)[4].startswith("Day 0"), screen_lines(emulator)
        assert read_hub_fuel(emulator)=="0/14"
        emulator.stop()
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        open_hub_option(emulator, "GALAXY MAP")
        assert "SEL: Singularity" not in screen_lines(emulator)
        emulator.stop()

def check_tonic(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-tonic-") as temp:
        initial = None
        for variant, message in (("good", "Skill tonic taken"), ("old", "Strange tonic taken")):
            rom = fixture(build_rom, planner, temp, "tonic-" + variant)
            emulator = boot(rom)
            press(emulator, "a", settle=1200)
            rows = screen_lines(emulator)
            assert "FLOATING BOTTLE" in rows and "Marmoset's tonic" in rows, rows
            assert "> PASS" in rows and any("DRINK TONIC" in row for row in rows), rows
            verify_contact_art(emulator, "bottle")
            if initial is None:
                initial = rows
            else:
                assert rows == initial, rows
            emulator.screen.image.save(out / ("tonic-" + variant + ".png"))
            press(emulator, "down")
            assert "> DRINK TONIC" in screen_lines(emulator), screen_lines(emulator)
            press(emulator, "a", settle=1200)
            assert message in screen_lines(emulator), screen_lines(emulator)
            emulator.stop()
            emulator = boot(rom)
            press(emulator, "a", settle=1200)
            rows = screen_lines(emulator)
            assert "Credits: 1000" in rows and rows[17] in HUB_FOOTERS, rows
            emulator.stop()
    print("PASS: indistinguishable tonics, drink controls, and cold resume after a hard-mode skill loss")


def check_rare(build_rom, planner, out):
    with TemporaryDirectory(prefix="starport-rare-") as temp:
        for name, title, action in (
            ("ahab", "CAPTAIN AHAB", "MEET CAPTAIN"),
            ("marie", "MARIE CELESTE", "TAKE ONE CRYSTAL"),
        ):
            rom = fixture(build_rom, planner, temp, name)
            emulator = boot(rom)
            press(emulator, "a", settle=1200)
            rows = screen_lines(emulator)
            assert title in rows and any(action in row for row in rows), rows
            verify_contact_art(emulator, "captain" if name == "ahab" else "marie")
            press(emulator, "down")
            if name == "ahab":
                from emulator_interrupted_save import cartridge
                before = cartridge(emulator)
                offer = screen_lines(emulator)
                assert offer[10:12] == ["Reflective shield", "For Pilot +1"], offer
                press(emulator, "a")
                rows = screen_lines(emulator)
                assert rows[10:13] == offer[10:12] + ["Give up equipment"], rows
                assert graphical_footer(emulator) == "A: Meet B: Cancel" and cartridge(emulator) == before
                emulator.screen.image.save(out / "campaign-ahab.png")
                press(emulator, "b")
                assert screen_lines(emulator) == offer and cartridge(emulator) == before
                press(emulator, "a")
            press(emulator, "a", settle=1200)
            if name == "marie":
                assert any("Alien Crystals: 4" in row for row in screen_lines(emulator))
                press(emulator, "a", settle=1200)  # PASS (selection resets after loot)
                assert "CUSTOMS POLICE" in screen_lines(emulator)
                from emulator_interrupted_save import cartridge
                before = cartridge(emulator)
                contact = screen_lines(emulator)
                press(emulator, "a")
                rows = screen_lines(emulator)
                assert rows[10:13] == ["Lose Alien Crystals", "No fine", "Record to Dubious"], rows
                assert graphical_footer(emulator) == "A: Surrender B: Cancel" and cartridge(emulator) == before, rows
                emulator.screen.image.save(out / "campaign-customs.png")
                press(emulator, "b")
                assert screen_lines(emulator) == contact and cartridge(emulator) == before
                press(emulator, "a")
                assert screen_lines(emulator) == rows
                press(emulator, "a", settle=1200)
                assert "Cargo confiscated" in screen_lines(emulator), screen_lines(emulator)
            assert "SPACE ENCOUNTER" not in screen_lines(emulator), screen_lines(emulator)
            emulator.stop()
            emulator = boot(rom)
            press(emulator, "a", settle=1200)
            assert "SPACE ENCOUNTER" not in screen_lines(emulator)
            emulator.stop()

def check_port_alerts(build_rom, planner):
    # Current-schema fixtures, read-only display: a dangerous reactor
    # remains visible even when experiment news and high debt coexist.
    cases=(("port-alerts","Experiment failed!","DEBT! 99999999 cr",5,"1 safe warp"),
           ("port-loan","Reactor 1 safe warp","Loan due: 74999 cr",4,"1 safe warp"),
           ("port-last-warp","Reactor 0 safe warps","",0,"0 safe warps"))
    with TemporaryDirectory(prefix="starport-port-alerts-") as temp:
        for name,notice,debt,role,deadline in cases:
            rom=fixture(build_rom,planner,temp,name)
            emulator=boot(rom)
            try:
                press(emulator,"a",settle=1200)
                before=bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])
                press(emulator,"select")
                rows=screen_lines(emulator)
                assert rows[0]=="PORT REPORT REACTOR!",rows
                assert rows[10]==notice and rows[11]==debt,rows
                from emulator_port_test import assert_port_instruments
                assert_port_instruments(emulator)
                emulator.screen.image.save(f"build/smoke/{name}-report.png")
                attrs=event_attributes(emulator)
                assert attrs[0]==attrs[13]==bytes([5])*20
                assert attrs[14]==bytes([role])*20
                press(emulator,"right")
                rows=screen_lines(emulator)
                y=rows.index("Reactor to Nix")+1
                assert rows[y]==deadline,rows
                detail=event_attributes(emulator)[y]
                assert detail[:4]==bytes([7])*4 and detail[5:]==bytes([13])*15,detail
                assert event_attributes(emulator)[y+1][5:] in (bytes([10])*15,bytes([11])*15)
                press(emulator,"b")
                assert screen_lines(emulator)[10:12]==[notice,debt],screen_lines(emulator)
                if name=="port-last-warp":
                    press(emulator,"b")
                    open_hub_option(emulator,"GALAXY MAP")
                    press(emulator,"a")
                    rows=screen_lines(emulator)
                    assert rows[15]=="MELTDOWN THIS WARP!" and event_attributes(emulator)[15]==bytes([5])*20,rows
                    press(emulator,"b")
                    assert "MELTDOWN THIS WARP!" not in screen_lines(emulator)
                assert bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])==before
            finally:
                emulator.stop(save=False)
    print("PASS: concurrent reactor/experiment/debt warnings, reminder balance, singular and zero safe warps, no SRAM mutation")

def assert_quest_panel(p,rows):
    from emulator_defeat_test import glyph_address, packed_quest_span
    import re
    header=(Path(__file__).resolve().parents[1]/"src/quest_log_tiles.h").read_text()
    match=re.search(r"quest_log_tiles\[13\]\[192\]=\{([\s\S]*?)\};",header)
    patterns=bytes(int(v,16) for v in re.findall(r"0x[0-9a-fA-F]+",match[1]))
    head=re.search(r"quest_log_header\[16\]=\{([\s\S]*?)\};",header)
    stripe=bytes(int(v,16) for v in re.findall(r"0x[0-9a-fA-F]+",head[1]))
    assert len(patterns)==13*192 and len({patterns[i:i+192] for i in range(0,len(patterns),192)})==13
    assert rows[0]=="QUEST LOG" and rows[16]=="U/D Move SEL: Track",rows
    assert rows[1].endswith(("Nav:All","Nav:One")),rows
    attrs=event_attributes(p)
    assert attrs[0]==bytes([1])*20 and attrs[16]==bytes([2])*20
    assert attrs[1]==bytes([10])*14+bytes([8])*6
    assert attrs[2]==bytes([10])*20 and attrs[15]==bytes([9])*7+bytes([10])*5+bytes([9])*8
    assert attrs[17]==bytes([6])*20
    assert p.memory[0,0x9800+32*17+14]==96
    count=re.fullmatch(r"Page \d+/\d+  (\d+) (quests?)",quest_page_summary(rows))
    assert count and count[2]==("quest" if count[1]=="1" else "quests"),rows
    assert rows[17] in ("A: Track B: Back","A: Untrack B: Back","B: Back"),rows
    def pattern(tile,bank=0):
        address=glyph_address(p,tile)
        return bytes(p.memory[bank,address:address+16])
    for x in (0,1,2,17,18,19):
        assert p.memory[0,0x9800+x]==240 and pattern(240)==stripe
    def kind(label):
        if label.startswith("Claim moon at "):return 0
        if label.startswith("Antidote"):return 1
        if label.startswith("Find Prof."):return 2
        if label.startswith(("Jarek ","Wild ")):return 3
        if label.startswith(("Warn Gemulon","Gemulon invaded")):return 4
        if label.startswith(("Gemulon: get","Nix: claim","Acamar: get","Zalkon: get","Scarab: claim")):return 5
        if label.startswith("Reactor to"):return 6
        if label.startswith("Tribbles:"):return 7
        if label.startswith("Monster at"):return 8
        if label.startswith("Fly:"):return 9
        if label.startswith("Scarab: wormholes"):return 10
        if label.startswith(("Experiment at Daled","Singularity ready")):return 11
        if label.startswith("Space-time unstable"):return 12
        raise AssertionError(("unknown mission",label))
    pixels=p.screen.image.convert('RGB')
    count=int(rows[15].split()[-2])
    visible=min(4,count-(int(rows[15].split()[1].split("/")[0])-1)*4)
    selected=[]
    for i in range(visible):
        y=3+3*i
        label=rows[y]
        k=kind(label)
        base=192+12*i
        text_base=45*i
        for j in range(12):
            off=0x9800+32*(y+j//4)+j%4
            assert p.memory[0,off]==base+j and p.memory[1,off]==7,(y,label,j)
            assert pattern(base+j)==patterns[192*k+16*j:192*k+16*(j+1)]
        for j in range(3):
            assert attrs[y+j][:4]==bytes([7])*4
            off=0x9800+32*(y+j)+5
            assert bytes(p.memory[0,off:off+15])==bytes(range(text_base+15*j,text_base+15*j+15))
            for t in range(text_base+15*j,text_base+15*j+15):
                b=pattern(t,1)
                for scan in range(8):
                    if j!=2 or scan!=7 or i+1==visible:
                        assert b[2*scan+1]==b[2*scan],(y,j,t,scan)
        focused=attrs[y][4]==1
        assert attrs[y][5:]==bytes([9 if focused else 8])*15
        assert p.memory[0,0x9800+32*y+4]==(ord("|")-32 if focused else 0)
        if focused:selected.append(y)
        assert packed_quest_span(p,y,5,15,text_base)==label
        assert attrs[y+1][5:] in tuple(bytes([v])*15 for v in (10,12,13))
        dist=packed_quest_span(p,y+2,5,9,text_base+30)
        tail=packed_quest_span(p,y+2,14,6,text_base+39)
        if dist:
            assert re.fullmatch(r"(?:\*?\d+ pc|HERE)",dist),rows
        role=11 if dist.startswith("*") or dist=="HERE" else 10
        assert attrs[y+2][5:14]==bytes([role])*9
        assert tail in ("","TRACKED"),rows
        assert attrs[y+2][14:]==bytes([15 if tail else role])*6
        if tail:assert rows[1].endswith("Nav:One")
        # Check both bitplanes and the actual display, including the
        # descender of "pc" and the dim continuation beneath TRACKED.
        bottom=(y+3)*8-1
        for x in range(40,160):
            if dist.endswith(" pc") and x==41+6*dist.index("p"):
                ink,rgb=3,((136,248,168) if role==11 else (112,192,232))
            elif i+1==visible:
                ink,rgb=0,(8,32,72)
            elif 88<=x<(108 if tail else 156):
                ink,rgb=2,(48,96,144)
            else:
                ink,rgb=1,(24,56,104)
            if x%8==0:
                lo,hi=pattern(text_base+30+(x-40)//8,1)[-2:]
            bit=7-x%8
            assert ((lo>>bit)&1)+2*((hi>>bit)&1)==ink,(label,x,ink)
            assert pixels.getpixel((x,bottom))==rgb,(label,x,rgb)
        # Independent of the generator, verify the twin highlights and foot.
        for x,dy in ((8,1),(7,2),(11,1),(10,2),(28,22)):
            assert pixels.getpixel((x,y*8+dy))==(104,176,224),(label,x,dy)
        for x in range(32):
            expected=(8,32,72) if x<12 or x>=28 else (24,56,104) if x<20 else (104,176,224)
            assert pixels.getpixel((x,bottom))==expected,(label,x)
    assert len(selected)==int(count!=0),rows
    assert p.memory[0xff4f]&1==0
    return selected[0] if selected else None


def quest_tap(p,key,blocked=False,hold=6,gap=6):
    # Default: five taps a second on the shipping clock. A blocked step
    # must leave the display intact even between taps.
    if blocked:before=planes(p),pixels(p)
    p.button_press(key)
    for frame in range(1,hold+gap+1):
        p.tick(1)
        if frame==hold:p.button_release(key)
        if blocked:
            assert (planes(p),pixels(p))==before,("blocked quest step redrew",key,frame)
    if not EXPECT_FAST:p.tick(60)


def quest_burst(p,key,start,steps,cursor_address):
    # Inspect each accepted direction, without advancing any extra frames.
    # Endpoint-only checks can hide a double move behind the list clamp.
    for step in range(1,steps+1):
        quest_tap(p,key,hold=4,gap=4)
        expected=start+(step if key=="down" else -step)
        assert p.memory[1,cursor_address]==expected,("quest edge",key,step,expected,p.memory[1,cursor_address])


def check_quest_input_stress(p,first,third,report,snapshot,cursor_address,count=9):
    """Real input edges across two full pages and a shorter last page."""
    last_y=3+3*((count-1)%4)
    first_display=planes(p),pixels(p)
    # Track the first mission, then leave and return to its page at the
    # same 4f/4f rate. Cursor movement must never track the newly focused
    # mission or lose a marker that is temporarily off-screen.
    press(p,"a")
    tracked_first=screen_lines(p)
    assert tracked_first[1].endswith("Nav:One") and tracked_first[5].endswith("TRACKED")
    assert tracked_first[17]=="A: Untrack B: Back"
    tracked_first_display=planes(p),pixels(p)
    for _ in range(count-1):press(p,"down")
    tracked_third=screen_lines(p)
    tracked_third_display=planes(p),pixels(p)
    assert tracked_third[1].endswith("Nav:One") and tracked_third[15]==third[15]
    assert assert_quest_panel(p,tracked_third)==last_y
    for offset in range(6):
        for key,expected,display in (("up",tracked_first,tracked_first_display),
                                     ("down",tracked_third,tracked_third_display)):
            if offset:p.tick(offset)
            quest_burst(p,key,count-1 if key=="up" else 0,count-1,cursor_address)
            p.tick(60)
            rows=screen_lines(p)
            assert rows==expected and assert_quest_panel(p,rows)==(3 if key=="up" else last_y),("tracked rapid quest tap",offset,key,rows)
            assert (planes(p),pixels(p))==display,("tracked rapid quest display",offset,key)
            assert cartridge(p)==snapshot,("tracked quest navigation changed SRAM",offset,key)
    for _ in range(count-1):press(p,"up")
    press(p,"a")
    assert screen_lines(p)==first and (planes(p),pixels(p))==first_display

    # A sustained direction must cross both boundaries, clamp, and stop
    # without replaying deferred repeats after the physical release.
    for key,expected in (("down",third),("up",first)):
        p.button_press(key)
        p.tick(180)
        rows=screen_lines(p)
        assert rows==expected and assert_quest_panel(p,rows)==(3 if key=="up" else last_y),("held quest direction",key,rows)
        display=planes(p),pixels(p)
        p.tick(60)
        assert (planes(p),pixels(p))==display,("held quest boundary redrew",key)
        p.button_release(key)
        p.tick(60)
        assert screen_lines(p)==expected and (planes(p),pixels(p))==display
        assert cartridge(p)==snapshot

    # B starts four frames after the direction that turns a page. It must
    # win even while the direction remains physically held. Exercise both
    # full-page transitions and both directions across the short last page.
    for steps,key in ((3,"down"),(7,"down"),(8,"up"),(4,"up")):
        for _ in range(steps):press(p,"down")
        p.button_press(key)
        p.tick(4)
        p.button_press("b")
        p.tick(4)
        p.button_release("b")
        p.tick(36)
        assert screen_lines(p)==report,("Back lost at quest page boundary",steps,key,screen_lines(p))
        p.button_release(key)
        p.tick(60)
        assert screen_lines(p)==report,("held navigation leaked after Back",steps,key)
        press(p,"right")
        assert screen_lines(p)==first and (planes(p),pixels(p))==first_display
        assert cartridge(p)==snapshot
    print("PASS: tracked rapid pages, held directions, full/short-page Back priority and unchanged SRAM")


def check_quest_pagination(build_rom, planner, out):
    cursor_address=symbols(Path(build_rom).with_suffix(".noi"))["st_main_quest_cursor"][1]
    with TemporaryDirectory(prefix="starport-quest-pages-") as temp:
        rom=fixture(build_rom,planner,temp,"quest-overflow")
        p=boot(rom)
        press(p,"a",settle=1200)
        snapshot=cartridge(p)
        press(p,"select")
        report=screen_lines(p)
        press(p,"right")
        assert_speed(p)
        from math import isqrt
        coordinates={}
        for item in subprocess.check_output([str(Path(planner).resolve()),"--quest-coordinates"],input=snapshot[:BANK]).decode().splitlines():
            name,x,y=item.split()
            coordinates[name]=(int(x),int(y))
        def check_distance(rows,label,target):
            row=rows.index(label)+2
            hx,hy=coordinates["HOME"]
            x,y=coordinates[target]
            squared=(x-hx)**2+(y-hy)**2
            lower=isqrt(squared)
            distance=lower+int((lower+1)**2-squared < squared-lower**2)
            expected="HERE" if not squared else f"{distance} pc"
            assert rows[row].endswith(expected),(label,expected,rows[row])
        first=screen_lines(p)
        assert assert_quest_panel(p,first)==3
        assert quest_page_summary(first)=="Page 1/3  9 quests",first
        for label,target in (("Claim moon at Utopia","Utopia"),("Antidote to Japori","Japori"),
                             ("Jarek to Devidia","Devidia"),("Gemulon: get reward","Gemulon")):
            check_distance(first,label,target)
        assert "10 bays reserved" in first and "1 berth reserved" in first
        p.screen.image.save(out/"campaign-quest-page-1.png")
        # Short Back taps used to get lost during both blocked and ordinary moves.
        for key,y in (("up",3),("down",6)):
            quest_tap(p,key,blocked=key=="up")
            assert assert_quest_panel(p,screen_lines(p))==y
            press(p,"b")
            assert screen_lines(p)==report,("missed Back after",key)
            press(p,"right")
            assert screen_lines(p)==first
        # Down moves individual entries, crossing the page boundary only
        # after the fourth. Moving the cursor does not track anything.
        for y in (6,9,12):
            press(p,"down")
            rows=screen_lines(p)
            assert assert_quest_panel(p,rows)==y
            assert rows[1].endswith("Nav:All") and quest_page_summary(rows)==quest_page_summary(first),rows
        press(p,"down")
        second=screen_lines(p)
        assert assert_quest_panel(p,second)==3
        assert quest_page_summary(second)=="Page 2/3  9 quests",second
        for label,target in (("Nix: claim laser","Nix"),("Acamar: get reward","Acamar"),
                             ("Zalkon: get reward","Zalkon")):
            check_distance(second,label,target)
        assert "Tribbles: 100000" in second
        p.screen.image.save(out/"campaign-quest-page-2.png")
        # A on the non-trackable Tribbles must not change navigation.
        quest_tap(p,"down")
        no_target=screen_lines(p)
        assert no_target[17]=="B: Back" and assert_quest_panel(p,no_target)==6
        quest_tap(p,"a",blocked=True)
        assert screen_lines(p)==no_target
        # Leave the non-trackable row, select Acamar, then exercise both
        # footer changes without changing the tracked world on movement.
        quest_tap(p,"down")
        acamar=screen_lines(p)
        assert assert_quest_panel(p,acamar)==9 and acamar[9]=="Acamar: get reward"
        assert acamar[17]=="A: Track B: Back",acamar
        press(p,"a")
        tracked=screen_lines(p)
        assert tracked[11].endswith("TRACKED") and tracked[17]=="A: Untrack B: Back",tracked
        quest_tap(p,"up")
        focus=screen_lines(p)
        assert assert_quest_panel(p,focus)==6 and focus[17]=="B: Back",focus
        assert focus[11]==tracked[11],focus
        quest_tap(p,"down")
        assert screen_lines(p)==tracked and assert_quest_panel(p,tracked)==9
        press(p,"a")
        assert screen_lines(p)==acamar
        for _ in range(2):press(p,"down")
        third=screen_lines(p)
        third_display=planes(p),pixels(p)
        assert assert_quest_panel(p,third)==3
        assert quest_page_summary(third)=="Page 3/3  9 quests" and "Singularity ready" in third
        # The short page must clear all three unused cards and their colors.
        for plane in planes(p):
            for y in range(6,15):
                assert plane[32*y:32*y+20]==bytes(20),("stale quest card",y)
        p.screen.image.save(out/"campaign-quest-page-3.png")
        quest_tap(p,"down",blocked=True)
        assert screen_lines(p)==third
        press(p,"up");assert assert_quest_panel(p,screen_lines(p))==12
        assert quest_page_summary(screen_lines(p))=="Page 2/3  9 quests"
        press(p,"b");press(p,"right")
        assert screen_lines(p)==first
        first_display=planes(p),pixels(p)
        # Traverse all nine quests in both directions without pausing on page turns.
        for key,expected in (("down",third),("up",first)):
            for _ in range(8):quest_tap(p,key)
            p.tick(60)
            rows=screen_lines(p)
            y=assert_quest_panel(p,rows)
            assert rows==expected and y==3,("missed tap",key,rows[15],rows[y])
        # Shipping-clock regression for #457: eight distinct edges at
        # 4f down / 4f released, with no waits at either page boundary.
        # Six phase offsets, both directions; match both complete map
        # planes, native pixels, focus and every SRAM byte after settling.
        if EXPECT_FAST:
            for offset in range(6):
                for key,expected,display in (("down",third,third_display),("up",first,first_display)):
                    if offset:p.tick(offset)
                    quest_burst(p,key,0 if key=="down" else 8,8,cursor_address)
                    p.tick(60)
                    rows=screen_lines(p)
                    y=assert_quest_panel(p,rows)
                    assert rows==expected and y==3,("rapid quest tap lost",offset,key,rows[15],y)
                    assert (planes(p),pixels(p))==display,("rapid quest display",offset,key)
                    assert cartridge(p)==snapshot,("rapid quest navigation changed SRAM",offset,key)
            # Returning to the report must not replay any navigation or
            # leave stale focus/track state when the log opens again.
            press(p,"b");assert screen_lines(p)==report
            press(p,"right");assert (planes(p),pixels(p))==first_display
            check_quest_input_stress(p,first,third,report,snapshot,cursor_address)
        assert cartridge(p)==snapshot,"Quest navigation changed SRAM"
        p.stop(save=False)
    print("PASS: all nine quests, exact distances, cursor bounds, tracking and unchanged SRAM")


def check_quest_pagination_extra(build_rom,planner,out):
    """A second count shifts every later card and fills two rows on page 3."""
    cursor_address=symbols(Path(build_rom).with_suffix(".noi"))["st_main_quest_cursor"][1]
    with TemporaryDirectory(prefix="starport-quest-ten-") as temp:
        p=boot(fixture(build_rom,planner,temp,"quest-overflow10"))
        try:
            press(p,"a",settle=1200)
            snapshot=cartridge(p)
            press(p,"select");report=screen_lines(p)
            press(p,"right")
            first=screen_lines(p);first_display=planes(p),pixels(p)
            assert quest_page_summary(first)=="Page 1/3  10 quests" and first[9]=="Find Prof. Berger",first
            selected=[]
            for cursor in range(10):
                if cursor:press(p,"down")
                rows=screen_lines(p)
                y=assert_quest_panel(p,rows)
                assert y==3+3*(cursor%4) and quest_page_summary(rows)==f"Page {1+cursor//4}/3  10 quests"
                selected.append(rows[y])
            assert len(set(selected))==10,selected
            third=screen_lines(p);third_display=planes(p),pixels(p)
            assert third[3]=="Zalkon: get reward" and third[6]=="Singularity ready",third
            for plane in planes(p):
                for y in range(9,15):
                    assert plane[32*y:32*y+20]==bytes(20),("ten-quest stale card",y)
            p.screen.image.save(out/"campaign-quest-ten-page-3.png")
            if EXPECT_FAST:
                for offset in range(6):
                    for key,expected,display,focus in (("up",first,first_display,3),("down",third,third_display,6)):
                        if offset:p.tick(offset)
                        quest_burst(p,key,9 if key=="up" else 0,9,cursor_address)
                        p.tick(60)
                        rows=screen_lines(p)
                        assert rows==expected and assert_quest_panel(p,rows)==focus,("ten-quest rapid tap",offset,key,rows)
                        assert (planes(p),pixels(p))==display,("ten-quest rapid display",offset,key)
                        assert cartridge(p)==snapshot
                press(p,"b");assert screen_lines(p)==report
                press(p,"right");assert (planes(p),pixels(p))==first_display
                check_quest_input_stress(p,first,third,report,snapshot,cursor_address,count=10)
            assert cartridge(p)==snapshot
        finally:
            p.stop(save=False)
    print("PASS: ten distinct quests, two-card final page, rapid boundaries and unchanged SRAM")


def check_quest_route_cues(build_rom, planner, out):
    cases=(
        ("--quest-navigator","route-cues",(
            ("Claim moon at Utopia","Utopia",True,False),
            ("Antidote to Japori","Japori",True,False),
            ("Experiment at Daled","Daled",False,False))),
        ("--powercut-moon","here",(
            ("Claim moon at Utopia","Utopia",False,True),)),
        ("--campaign-quest-wormhole","wormhole",(
            ("Claim moon at Utopia","Utopia",True,False),)),
    )
    def all_banks(p):
        return tuple(bytes(p.memory[b,0xa000:0xbfff])+bytes([p.memory[b,0xbfff]])
                     for b in range(4))
    with TemporaryDirectory(prefix="starport-quest-route-cues-") as temp:
        for flag,suffix,entries in cases:
            rom=Path(temp)/(suffix+".gbc")
            shutil.copyfile(build_rom,rom)
            rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(Path(planner).resolve()),flag]))
            p=boot(rom)
            try:
                press(p,"a",settle=1200)
                before=all_banks(p)
                if flag=="--campaign-quest-wormhole":
                    layout=subprocess.check_output(
                        [str(Path(planner).resolve()),"--map-layout"],input=before[0]).decode().splitlines()
                    utopia=next(row.split() for row in layout if row.startswith("Utopia "))
                    assert utopia[-2:]==["1","1"],utopia
                press(p,"select")
                report=screen_lines(p)
                report_attrs=event_attributes(p)
                press(p,"right")
                rows=screen_lines(p)
                attrs=event_attributes(p)
                assert assert_quest_panel(p,rows)==3
                assert rows[2]=="*: Direct map route" and attrs[2]==bytes([10])*20
                for label,name,reachable,here in entries:
                    y=rows.index(label)+2
                    assert rows[y].startswith("*")==reachable,(label,rows)
                    assert attrs[y][5:]==bytes([11 if reachable or here else 10])*15,(label,attrs[y])
                    assert rows[y].endswith("HERE") if here else rows[y].endswith(" pc"),rows
                    if name=="Daled":
                        assert rows[y-1]=="10 warps left" and attrs[y-1][5:]==bytes([12])*15
                p.screen.image.save(out/("campaign-quest-"+suffix+".png"))
                # Direct tracking uses the same existing map state. Cursor
                # movement alone does not change it; A toggles it explicitly.
                press(p,"a")
                tracked=screen_lines(p)
                assert tracked[1].endswith("Nav:One") and tracked[17]=="A: Untrack B: Back",tracked
                assert tracked[5].endswith("TRACKED"),tracked
                assert assert_quest_panel(p,tracked)==3
                p.screen.image.save(out/("campaign-quest-"+suffix+"-tracked.png"))
                if flag=="--quest-navigator":
                    press(p,"down")
                    focus=screen_lines(p)
                    assert focus[5].endswith("TRACKED") and focus[17]=="A: Track B: Back",focus
                    press(p,"a")
                    focus=screen_lines(p)
                    assert focus[8].endswith("TRACKED") and not focus[5].endswith("TRACKED"),focus
                    assert focus[17]=="A: Untrack B: Back"
                    assert assert_quest_panel(p,focus)==6
                    # Existing galaxy map gets exactly the newly chosen world.
                    press(p,"b");press(p,"b")
                    open_hub_option(p,"GALAXY MAP")
                    assert screen_lines(p)[1].startswith("T: Japori "),screen_lines(p)
                    p.screen.image.save(out/"campaign-quest-direct-tracking-map.png")
                    press(p,"b");press(p,"select");press(p,"right")
                    press(p,"down")
                    assert screen_lines(p)[17]=="A: Untrack B: Back"
                press(p,"a")
                cleared=screen_lines(p)
                assert cleared[1].endswith("Nav:All") and cleared[17]=="A: Track B: Back",cleared
                assert not any(s.endswith("TRACKED") for s in cleared),cleared
                press(p,"b")
                assert screen_lines(p)==report and event_attributes(p)==report_attrs
                if flag=="--quest-navigator":
                    press(p,"b")
                    open_hub_option(p,"GALAXY MAP")
                    assert screen_lines(p)[16]=="U/D All  L/R Quest"
                    press(p,"right")
                    first=screen_lines(p)[14]
                    press(p,"right")
                    assert {first,screen_lines(p)[14]}=={"Utopia","Japori"}
                    press(p,"b")
                assert all_banks(p)==before,"Read-only quest navigation changed SRAM"
                if flag=="--quest-navigator":
                    # A pin rides the next normal checkpoint. Verify both
                    # controls and a cold reload of tracking and clearing.
                    for pin in (True,False):
                        press(p,"select");press(p,"right")
                        if pin:
                            press(p,"down");press(p,"a")
                            assert screen_lines(p)[8].endswith("TRACKED")
                        else:
                            press(p,"select");press(p,"select")
                            assert screen_lines(p)[1].endswith("Nav:All")
                        press(p,"b");press(p,"b")
                        assert all_banks(p)==before
                        press(p,"start",settle=1200)
                        assert all_banks(p)[1:]==before[1:]
                        p.stop()
                        p=boot(rom)
                        press(p,"a",settle=1200)
                        before=all_banks(p)
                        open_hub_option(p,"GALAXY MAP")
                        assert screen_lines(p)[1].startswith("T: Japori ")==pin,screen_lines(p)
                        press(p,"b")
            finally:
                p.stop(save=False)
    print("PASS: direct/remote/HERE/wormhole routes, one-world tracking, switching and clearing without SRAM mutation",flush=True)


def main(build_rom, planner):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-campaign-") as temp:
        rom = Path(temp) / "campaign.gbc"
        shutil.copyfile(build_rom, rom)
        ram = rom.with_suffix(".gbc.ram")
        saved = subprocess.check_output([Path(planner).resolve(), "--campaign-moon"])
        assert len(saved) == 32768
        ram.write_bytes(saved)

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 600000" in screen_lines(emulator)
        open_event(emulator, "MOON FOR SALE")
        assert "Price: 500000 cr" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-moon-offer.png")
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "right")
        assert "Claim moon at Utopia" in screen_lines(emulator)
        emulator.screen.image.save(out / "campaign-quest-log.png")
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert "Credits: 100000" in screen_lines(emulator)
        press(emulator, "select")
        press(emulator, "right")
        assert "Claim moon at Utopia" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        for _ in range(120):
            if screen_lines(emulator)[14] == "Utopia":
                break
            press(emulator, "down", settle=100)
        else:
            raise AssertionError("Utopia missing from reachable routes")
        press(emulator, "a")
        assert "Target: Utopia" in screen_lines(emulator)
        press(emulator, "a", settle=1500)
        for _ in range(200):
            rows = screen_lines(emulator)
            assert rows[1] == "Utopia", rows
            if rows[17] in HUB_FOOTERS:
                break
            assert rows[0] == "SPACE ENCOUNTER", rows
            hostile = rows[3] == "PIRATE SHIP" or any(
                line.startswith("> ATTACK") for line in rows[13:17]
            )
            press(emulator, "b" if hostile else "a", settle=150)
        else:
            raise AssertionError("Encounter did not resolve at Utopia")
        open_event(emulator, "YOUR MOON")
        press(emulator, "a", settle=1200)
        ending = screen_lines(emulator)
        assert "MOON CLAIMED" in ending, ending
        emulator.screen.image.save(out / "campaign-moon-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. MOON VICTORY" in rankings, rankings
        assert next(x for x in ending if x.startswith("Score: ")) in rankings
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        assert screen_lines(emulator) == ending
        press(emulator, "a")
        assert screen_lines(emulator) == rankings
        emulator.stop()
    check_final_flight(build_rom, planner, out)
    check_passenger_and_invasion(build_rom, planner, out)
    check_cargo_quests(build_rom, planner, out)
    check_wild(build_rom, planner, out)
    check_lottery(build_rom, planner)
    check_scarab(build_rom, planner, out)
    check_experiment(build_rom, planner, out)
    check_tonic(build_rom, planner, out)
    check_rare(build_rom, planner, out)
    check_boss_quests(build_rom, planner, out)
    check_port_alerts(build_rom, planner)
    check_quest_pagination(build_rom, planner, out)
    check_quest_pagination_extra(build_rom, planner, out)
    check_quest_route_cues(build_rom, planner, out)
    check_additional_event_art(build_rom,planner)
    assert DISTINCT_SCENES==observed_scenes.keys(),observed_scenes.keys()
    distinct=len(set(observed_scenes.values()))
    assert distinct==(11 if os.environ.get("STORY_QUEST_OFFERS_REVIEW")=="1" else 10),distinct
    print(f"PASS: eleven event states, {distinct} distinct native quest illustrations and existing 12-frame dialogue gate")
    print("PASS: moon victory, Jarek, Gemulon, Wild, Zeethibal and quest restart")


if __name__ == "__main__":
    main(*sys.argv[1:])
