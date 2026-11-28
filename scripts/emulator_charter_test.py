#!/usr/bin/env python3
"""Exercise the charter UI and persistence with a funded career fixture."""
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def fund_career(emulator):
    # Identify starting credits followed by zero debt, cost basis and day count.
    # Modify only fixture cash. The ROM writes all cart data through its usual save path.
    wram_base = 0xC000
    wram = bytes(emulator.memory[wram_base:0xD000])
    opening_balance = (1000).to_bytes(4, "little") + bytes(4 + 10 * 4 + 2)
    offset = wram.find(opening_balance)
    assert offset >= 0 and wram.find(opening_balance, offset + 1) == -1, (
        "Expected a unique fresh career balance in work RAM"
    )
    address = wram_base + offset
    emulator.memory[address:address + 4] = list((501234).to_bytes(4, "little"))
    press(emulator, "start", settle=450)


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-charter-") as temp:
        rom = Path(temp) / "charter.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        press(emulator, "start", settle=2500)
        open_hub_option(emulator, "CAREER")
        press(emulator, "select")
        unfunded = screen_lines(emulator)
        assert "Cost: 500000 cr" in unfunded and "NEED MORE CREDITS" in unfunded, unfunded
        press(emulator, "a")
        assert screen_lines(emulator) == unfunded, "An unfunded commander signed the charter"
        press(emulator, "b")
        press(emulator, "b")
        fund_career(emulator)
        emulator.stop()

        emulator = boot(rom)
        press(emulator, "a", settle=900)
        open_hub_option(emulator, "CAREER")
        assert "Charter available" in screen_lines(emulator)
        press(emulator, "select")
        confirmation = screen_lines(emulator)
        assert "Credits: 501234" in confirmation and "A: SIGN CHARTER" in confirmation, confirmation
        press(emulator, "b")
        press(emulator, "select")
        assert screen_lines(emulator) == confirmation, "Canceling took a payment or ended the career"
        press(emulator, "a", settle=450)
        ending = screen_lines(emulator)
        assert "SETTLEMENT FOUNDED" in ending and "Credits: 1234" in ending, ending
        emulator.screen.image.save(out / "settlement-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. CHARTERED" in rankings and "2. EMPTY" in rankings, rankings
        emulator.screen.image.save(out / "settlement-rankings.png")
        emulator.stop()

        ram = rom.with_suffix(".gbc.ram")
        saved_result = ram.read_bytes()
        emulator = boot(rom)
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == ending, "Continue should show the charter ending and balance"
        press(emulator, "a")
        assert screen_lines(emulator) == rankings, "Continue should preserve the single charter rank"
        emulator.stop()
        assert ram.read_bytes() == saved_result, "Viewing a completed charter changed cartridge data"
    print("PASS: charter affordability, cancellation, exact payment and one rank after restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
