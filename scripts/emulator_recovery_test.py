#!/usr/bin/env python3
"""Verify coverage, battle rescue, and cartridge restart on Game Boy Color."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import open_title_menu
from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def open_coverage(emulator):
    from emulator_bank_ui_test import check_bank_heading
    world=screen_lines(emulator)[1]
    open_hub_option(emulator, "BANK")
    check_bank_heading(emulator,world)
    press(emulator, "right")
    assert "SHIP COVERAGE" in screen_lines(emulator)
    check_bank_heading(emulator,world,True)


def port_tech(emulator):
    press(emulator, "select")
    report = screen_lines(emulator)
    assert "PORT REPORT" in report, report
    tech = int(report[6].split()[1].rstrip(":"))
    press(emulator, "b")
    return tech


def play_into_rescue(emulator):
    open_title_menu(emulator)
    press(emulator, "select")
    press(emulator, "up")
    press(emulator, "right")
    press(emulator, "right")
    press(emulator, "down")
    for _ in range(4):
        press(emulator, "left")  # Allocate fewer points to the pilot.
    press(emulator, "down")
    for _ in range(4):
        press(emulator, "right")
    press(emulator, "a", settle=6000)

    # Pod sales obey the original Flea minimum technology (4). The title
    # seed depends on button timing, so do not assume all fresh starts qualify.
    if port_tech(emulator) < 4:
        open_coverage(emulator)
        press(emulator, "a")
        assert "NOT SOLD HERE" in screen_lines(emulator), screen_lines(emulator)
        return None

    # Fund the pod by selling the starting laser. Leave the recovered
    # pilot with cash for insurance and fuel, then flee hostile contacts.
    open_hub_option(emulator, "SHIPYARD")
    for _ in range(4):
        press(emulator, "down")
    press(emulator, "a")
    rows=screen_lines(emulator)
    assert rows[0].endswith("SELL GEAR") and rows[3]=="Slot 1/3",rows
    assert rows[4]=="Pulse laser" and rows[17]=="A: Select B: Back",rows
    press(emulator, "a")
    assert screen_lines(emulator)[17]=="A: Confirm B: Cancel"
    press(emulator, "a")
    rows=screen_lines(emulator)
    assert rows[4]=="(empty slot)" and rows[14]=="DONE",rows
    press(emulator, "b")
    press(emulator, "b")
    open_coverage(emulator)
    press(emulator, "a")
    assert "Escape pod: READY" in screen_lines(emulator), screen_lines(emulator)
    press(emulator, "a")
    assert "Policy: ACTIVE" in screen_lines(emulator), screen_lines(emulator)
    press(emulator, "b")
    press(emulator, "b")

    for voyage in range(1, 20):
        open_hub_option(emulator, "SHIPYARD")
        for _ in range(6):
            if ">FILL FUEL" in screen_lines(emulator):
                break
            press(emulator, "up")
        else:
            raise AssertionError("Shipyard refuel option missing")
        press(emulator, "a")
        while screen_lines(emulator)[3]=="FLIGHT TIP":
            press(emulator,"b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        press(emulator, "a")
        press(emulator, "a", settle=900)
        for _ in range(130):
            rows = screen_lines(emulator)
            if "POD EJECTED" in rows:
                press(emulator,"b",settle=70)
                rows=screen_lines(emulator)
            if "Escape pod recovered" in rows:
                return voyage
            if "SPACE ENCOUNTER" not in rows:
                break
            # Sample the port before the temporary rescue message expires.
            press(emulator, "b" if "PIRATE SHIP" in rows or "Hostile contact" in rows else "a", settle=120)
        else:
            raise AssertionError("Encounter never ended while testing rescue")
    return None  # Another deterministic fresh career may have hostile encounters.


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-coverage-") as temp:
        # Speed mode changes title timing and thus the generated galaxy.
        # Find a legal pod seller through ordinary controller input; retain
        # the separate unavailable-at-low-tech assertion.
        for attempt in range(16):
            rom = Path(temp) / f"coverage-{attempt}.gbc"
            shutil.copyfile(build_rom, rom)
            emulator = boot(rom)
            emulator.tick(attempt * 61)
            press(emulator, "start", settle=6000)
            if port_tech(emulator) >= 4:
                break
            open_coverage(emulator)
            press(emulator, "a")
            assert "NOT SOLD HERE" in screen_lines(emulator), screen_lines(emulator)
            emulator.stop()
        else:
            raise AssertionError("No legal pod seller in sixteen deterministic fresh careers")
        open_coverage(emulator)
        rows = screen_lines(emulator)
        assert "No pod: death final" in rows and "Pod saves captain" in rows, rows
        assert "New Flea; cargo lost" in rows and "Rescue: 500cr +3d" in rows, rows
        assert rows[7]=="RECOVERY TERMS",rows
        attrs=lambda y:bytes(emulator.memory[1,0x9800+32*y:0x9800+32*y+20])
        assert attrs(0)==bytes([1])*17+bytes([14])*3
        assert attrs(4)==attrs(11)==bytes([4])*20
        assert attrs(7)==attrs(15)==bytes([1])*20
        assert attrs(17)==bytes([7])*20
        assert bytes(emulator.memory[0,0x9800+32*17+14:0x9800+32*17+20])==bytes([96,0,34,65,67,75])
        assert rows[17]=="B: Back" and rows[13]=="NOT ENOUGH CREDITS",rows
        # The planet now reaches the lower right of the illustration.
        # Verify the dark paper in the empty final cell of the warning.
        image=emulator.screen.image.convert("RGB")
        assert set(attrs(2))=={10,12}
        assert len(image.crop((0,8,160,24)).getcolors())>=6
        assert max(image.getpixel((159,39)))<100
        emulator.screen.image.save(out / "coverage-pod-guidance.png")
        press(emulator, "a")
        assert "NOT ENOUGH CREDITS" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "a")
        press(emulator, "a")
        press(emulator, "right")
        press(emulator, "a")
        rows = screen_lines(emulator)
        assert "Escape pod: READY" in rows and "Pod saves captain" in rows, rows
        assert "Policy: OFF" in rows and "No cargo insurance" in rows, rows
        assert rows[17]=="A: Insure B: Back",rows
        press(emulator, "a")
        coverage = screen_lines(emulator)
        assert coverage[17]=="A: End policy B: Back",coverage
        assert "Policy: ACTIVE" in coverage and "Premium: 22 cr" in coverage
        assert "Cover: ship value" in coverage and "New Flea; cargo lost" in coverage
        assert "Rescue: 500cr +3d" in coverage
        emulator.screen.image.save(out / "ship-coverage.png")
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_coverage(emulator)
        assert screen_lines(emulator) == coverage
        press(emulator, "a")
        assert "Policy: OFF" in screen_lines(emulator)
        assert "Escape pod: READY" in screen_lines(emulator)
        emulator.stop()
        print("PASS: escape pod purchase, premium display, policy persistence and cancellation")

        # Vary only normal title idle timing, never inject game state or
        # bypass purchase/insurance/encounter controls. Bound the search and
        # fail if no legal start actually produces a rescue.
        for attempt in range(12):
            rescue_rom = Path(temp) / f"rescue-{attempt}.gbc"
            shutil.copyfile(build_rom, rescue_rom)
            emulator = boot(rescue_rom)
            emulator.tick(attempt * 61)
            voyage = play_into_rescue(emulator)
            if voyage is not None:
                emulator.screen.image.save(out / "escape-pod-rescue.png")
                emulator.stop()
                break
            emulator.stop()
        else:
            raise AssertionError("No controller rescue in twelve deterministic fresh careers")

        emulator = boot(rescue_rom)
        press(emulator, "a", settle=900)
        open_coverage(emulator)
        rows = screen_lines(emulator)
        assert "Policy: OFF" in rows and "Escape pod: NONE" in rows
        assert any(row.startswith("Fees paid ") and int(row[10:]) > 0 for row in rows)
        emulator.stop()
    print(f"PASS: controller escape pod rescue on voyage {voyage} and consumed policy after restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
