#!/usr/bin/env python3
"""Cold boot from actual MBC5 SRAM snapshots during ROM-driven commits.

The test uses ordinary button input to create and change careers. It observes
SRAM through PyBoy's banked read interface at each frame, writes captured bytes
to a separate cartridge image, and boots a fresh emulator. No fabricated torn
payloads, live game-state edits, or SDCC struct offsets. Frame cuts are not
electrical power-failure tests or exhaustive instruction-level interruption.
"""
from binascii import crc_hqx
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, open_hub_option, press, screen_lines, save_and_exit_port

BANK = 8192
BANKS = 4
MAGIC = b"STG1"
HEADER = 14


def on_bank(p):
    # Local branch heading replaces the old generic name. Require the
    # full account controls and both balances before calling it a bank.
    rows = screen_lines(p)
    return (rows[0].endswith(" Bank")
            and bytes(p.memory[1,0x9820:0x9834])==bytes([15])*6+bytes([14])*8+bytes([15])*6
            and rows[8].startswith("Credits: ") and rows[9].startswith("Debt: ")
            and rows[16] == "B:BACK START:SAVE")


def bank(p, n=0):
    return bytes(p.memory[n, 0xA000:0xBFFF]) + bytes([p.memory[n, 0xBFFF]])


def cartridge(p):
    return b"".join(bank(p, i) for i in range(BANKS))


def stride(raw):
    size = HEADER + int.from_bytes(raw[6:8], "little")
    assert HEADER < size <= BANK // 2, size
    return size


def sequence(record, size):
    if record[:4] != MAGIC or stride(record) != size:
        return None
    if crc_hqx(record[4:12] + record[HEADER:size], 0xffff) != int.from_bytes(record[12:14], "little"):
        return None
    return int.from_bytes(record[8:12], "little")


def newest(raw, size):
    records = [sequence(raw[i * size:(i + 1) * size], size) for i in range(2)]
    if records[0] is None:
        assert records[1] is not None, "No valid save"
        return 1, records[1]
    if records[1] is None:
        return 0, records[0]
    newer = 0 < (records[1] - records[0]) % (1 << 32) < (1 << 31)
    return (1, records[1]) if newer else (0, records[0])


def select_bank(p, current, target):
    press(p, "up", settle=1100)
    assert "SELECT CAREER SLOT" in screen_lines(p), screen_lines(p)
    forward = (target - current) % BANKS
    for _ in range(min(forward, BANKS - forward)):
        press(p, "down" if forward <= BANKS // 2 else "up")
    press(p, "a", settle=1100)
    assert any(f"UP:SLOTS {target + 1}" in row for row in screen_lines(p)), screen_lines(p)


def capture(p, action, size, label, manual_if_deferred=False, loading=False, career=0):
    """Observe every emulated frame of one transaction, including CRC publication.

    Some builds defer routine saves. If nothing commits after the action,
    explicitly use START. This checks atomicity, not autosave scheduling.
    """
    original = cartridge(p)
    start = career * BANK
    initial = original[start:start + BANK]
    previous, seq = newest(initial, size)
    target = 1 - previous
    begin = target * size
    end = begin + size
    old_target = initial[begin:end]
    previous_bytes = initial[previous * size:(previous + 1) * size]
    cuts = {"before": original}
    changed_cuts = []
    first_cut = None
    last_cut = None
    frame = 0
    action_frame = 0
    manual = False
    p.button_press(action)
    for frame in range(1, 7201 if loading else 901):
        p.tick(1, render=False)
        if frame == action_frame + 2:
            p.button_release("start" if manual else action)
        if not loading:
            assert not p.memory[0xFF4D] & 0x80, f"{label}: routine commit used turbo"
        raw = bank(p, career)
        assert raw[previous * size:(previous + 1) * size] == previous_bytes, (
            label, frame, "previous committed record changed during save"
        )
        record = raw[begin:end]
        candidate = sequence(record, size)
        if candidate == (seq + 1) % (1 << 32):
            assert newest(raw, size) == (target, candidate), (label, frame)
            cuts["committed"] = cartridge(p)
            break
        if record != old_target:
            assert candidate is None, (label, frame, "published intermediate valid record", candidate)
            snap = cartridge(p)
            if first_cut is None:
                first_cut = (frame, snap)
            last_cut = (frame, snap)
            if not changed_cuts or changed_cuts[-1][1] != snap:
                changed_cuts.append((frame, snap))
        if manual_if_deferred and frame == 180 and first_cut is None:
            assert on_bank(p), (label, screen_lines(p))
            p.button_press("start")
            manual = True
            action_frame = frame
    else:
        raise AssertionError(f"{label}: save did not publish: {screen_lines(p)}")
    p.button_release(action)
    if manual:
        p.button_release("start")
    # Ordinary normal-speed saves must still expose two distinct cuts.
    # A turbo replacement can straddle a different number of sampled
    # frame boundaries depending on the generated galaxy and timing.
    # Its caller retries from the exact retired cartridge if necessary,
    # and requires two cuts in a single real replacement before passing.
    if not loading:
        assert first_cut is not None, f"{label}: no observed interrupted frame"
        assert len(changed_cuts) >= 2, f"{label}: fewer than two distinct intermediate SRAM snapshots"
    if first_cut is not None:
        cuts["first-invalid"] = first_cut[1]
    if len(changed_cuts) >= 3:
        cuts["middle-invalid"] = changed_cuts[len(changed_cuts) // 2][1]
    if len(changed_cuts) >= 2:
        cuts["last-invalid"] = last_cut[1]
        assert cuts["first-invalid"] != cuts["last-invalid"], label
    for name, raw in cuts.items():
        assert len(raw) == BANKS * BANK, (label, name)
        # No foreign bank writes, including during the interrupted commit.
        assert raw[:start] == original[:start] and raw[start + BANK:] == original[start + BANK:], (label, name, "cross-bank write")
        if name != "committed":
            assert newest(raw[start:start + BANK], size) == (previous, seq), (label, name)
        else:
            assert newest(raw[start:start + BANK], size) == (target, (seq + 1) % (1 << 32)), (label, name)
    p.tick(420, render=False)
    assert cartridge(p) == cuts["committed"], f"{label}: unexpected additional commit"
    assert not p.memory[0xFF4D] & 0x80, f"{label}: remained in turbo"
    print(f"{label}: slot {previous}->{target}, sequence {seq}->{(seq + 1) % (1 << 32)}, "
          f"{len(changed_cuts)} distinct interrupted frames, commit at frame {frame}"
          f"{' (manual START)' if manual else ''}", flush=True)
    return cuts, target, len(changed_cuts)


def cold_check(rom, cuts, label, old, new, size):
    """Boot independent cartridge snapshots; compare observable career + rankings."""
    for name, raw in cuts.items():
        with TemporaryDirectory(prefix="starport-power-cut-") as temp:
            local = Path(temp) / "cut.gbc"
            shutil.copyfile(rom, local)
            ram = Path(f"{local}.ram")
            ram.write_bytes(raw)
            p = boot(local)
            try:
                expected = new if name == "committed" else old
                credits, debt, retired, ranked = expected
                rows = screen_lines(p)
                assert ("A: LAST RESULT" if retired else "A: CONTINUE") in rows, (label, name, rows)
                # Rankings are part of the same CRC record as the game.
                press(p, "down", settle=1100)
                rows = screen_lines(p)
                assert ("1. RETIRED" if ranked else "1. EMPTY") in rows, (label, name, rows)
                assert "2. EMPTY" in rows, (label, name, rows)
                press(p, "b", settle=1100)
                press(p, "a", settle=1200)
                rows = screen_lines(p)
                if retired:
                    assert "CAREER COMPLETE" in rows, (label, name, rows)
                else:
                    assert f"Credits: {credits}" in rows, (label, name, rows)
                    open_hub_option(p, "BANK")
                    assert screen_lines(p)[9]==f"Debt:{debt:>13}", (label, name, screen_lines(p))
                assert not p.memory[0xFF4D] & 0x80, (label, name, "turbo leaked")
                # Viewing or loading a checkpoint does not repair or rewrite it.
                assert cartridge(p) == raw, (label, name, "cold boot altered SRAM")
                assert newest(raw[:BANK], size)[0] in (0, 1)
            finally:
                p.stop(save=False)


def profile(planner, raw, career):
    start = career * BANK
    return subprocess.check_output([str(planner), "--profile-progress"],
                                   input=raw[start:start + BANK]).decode().splitlines()


def check_moon_cut(rom, planner):
    """Put a production-codec pre-claim fixture in player 4, not player 1.

    The final victory is performed by the real ROM; the initial funds and
    destination are a deliberately prepared boundary fixture, not an
    automated fresh-career win. Other three banks contain valid careers.
    """
    fixture = subprocess.check_output([str(planner), "--powercut-moon"])
    ordinary = subprocess.check_output([str(planner), "--autosave-quiet-voyage"])
    assert len(fixture) == len(ordinary) == BANKS * BANK
    # All four populated banks are compared byte for byte during every cut.
    initial = bytearray(ordinary[:BANK] * 3 + fixture[:BANK])
    # Encode the same validated global selector the cartridge UI uses.
    # The test also selects slot 4 by controller below, rather than relying
    # on a fabricated selection write during a transaction.
    initial[BANK - 1] = 0
    with TemporaryDirectory(prefix="starport-moon-power-cut-") as temp:
        local = Path(temp) / "moon-cut.gbc"
        shutil.copyfile(rom, local)
        Path(f"{local}.ram").write_bytes(initial)
        p = boot(local)
        try:
            select_bank(p, 0, 3)
            press(p, "a", settle=1200)
            assert screen_lines(p)[1] == "Utopia", screen_lines(p)
            # Establish both redundant records before the decisive commit.
            press(p, "start", settle=1200)
            size = stride(bank(p, 3))
            press(p, "select")
            press(p, "a")
            assert "YOUR MOON" in screen_lines(p), screen_lines(p)
            cuts, _, count = capture(p, "a", size, "player 4 moon victory", career=3)
            ending = screen_lines(p)
            assert "MOON CLAIMED" in ending, ending
            score = next(row for row in ending if row.startswith("Score: "))
        finally:
            p.stop(save=False)
    prior = profile(planner, cuts["before"], 3)
    final = profile(planner, cuts["committed"], 3)
    assert prior == ["0 0 0 0 0", "EMPTY"], prior
    assert final[0] == "1 4 0 1 1", final
    assert final[1].split()[:2] == ["2", "109"], final
    assert final[2] == "COMMANDER", final
    for name, raw in cuts.items():
        expected = name == "committed"
        assert profile(planner, raw, 3) == (final if expected else prior), (name, "mixed profile")
        for n in range(3):
            assert profile(planner, raw, n) == ["0 0 0 0 0", "EMPTY"], (name, n)
        with TemporaryDirectory(prefix="starport-moon-cut-reboot-") as temp:
            local = Path(temp) / "reboot.gbc"
            shutil.copyfile(rom, local)
            Path(f"{local}.ram").write_bytes(raw)
            p = boot(local)
            try:
                rows = screen_lines(p)
                assert "UP:SLOTS 4 R:HELP" in rows, rows
                assert ("A: LAST RESULT" if expected else "A: CONTINUE") in rows, (name, rows)
                press(p, "down", settle=1100)
                rows = screen_lines(p)
                assert ("1. MOON VICTORY" if expected else "1. EMPTY") in rows, (name, rows)
                assert "2. EMPTY" in rows, (name, rows)
                if expected:
                    assert score in rows, (name, rows)
                press(p, "b", settle=1100)
                press(p, "a", settle=1200)
                rows = screen_lines(p)
                if expected:
                    assert rows == ending, (name, rows)
                else:
                    assert rows[1] == "Utopia", (name, rows)
                    press(p, "select")
                    press(p, "a")
                    assert "YOUR MOON" in screen_lines(p), (name, screen_lines(p))
                assert cartridge(p) == raw, (name, "read-only resume changed save")
                # For the last interrupted snapshot, complete the real
                # action again and prove it is counted once, not twice.
                if name == "last-invalid":
                    press(p, "a", settle=1200)
                    assert screen_lines(p) == ending, screen_lines(p)
                    repaired = cartridge(p)
                    assert profile(planner, repaired, 3) == final
                    assert repaired[:3 * BANK] == raw[:3 * BANK]
            finally:
                p.stop(save=False)
    print(f"PASS: player 4 moon victory: {len(cuts)} cold boots, {count} distinct interrupted snapshots, "
          "exact result, ranking, victory counter and legacy; one legal retry; three populated foreign banks", flush=True)


def main(rom, planner=None):
    rom = rom.resolve()
    scenarios = []
    with TemporaryDirectory(prefix="starport-rom-power-cut-") as temp:
        local = Path(temp) / "power-cut.gbc"
        shutil.copyfile(rom, local)
        p = boot(local)
        try:
            # Populate a second player's actual career first. Remaining
            # banks are untouched; all three non-target banks are compared.
            select_bank(p, 0, 3)
            press(p, "start", settle=6000)
            open_hub_option(p, "BANK")
            press(p, "a", settle=1200)
            press(p, "start", settle=1200)
            save_and_exit_port(p,settle=1200)
            select_bank(p, 3, 0)
            press(p, "start", settle=6000)
            assert "Credits: 1000" in screen_lines(p), screen_lines(p)
            size = stride(bank(p))
            press(p, "start", settle=1200)
            assert sequence(bank(p)[:size], size) is not None
            assert sequence(bank(p)[size:2 * size], size) is not None
            open_hub_option(p, "BANK")
            cuts, target, count = capture(p, "a", size, "borrow 500", manual_if_deferred=True)
            scenarios.append(("borrow 500", cuts, (1000, 0, False, False), (1500, 500, False, False), target, count))
            if not on_bank(p):
                open_hub_option(p, "BANK")
            cuts, target, count = capture(p, "select", size, "repay 500", manual_if_deferred=True)
            scenarios.append(("repay 500", cuts, (1500, 500, False, False), (1000, 0, False, False), target, count))
            if on_bank(p):
                press(p, "b")
            open_hub_option(p, "CAREER")
            press(p, "a")
            assert "CONFIRM RETIREMENT" in screen_lines(p), screen_lines(p)
            cuts, target, count = capture(p, "a", size, "retire")
            scenarios.append(("retire", cuts, (1000, 0, False, False), (None, None, True, True), target, count))
            retired_cartridge = cuts["committed"]
            press(p, "start", settle=1100)
            assert "START A NEW CAREER" in screen_lines(p), screen_lines(p)
            cuts, target, count = capture(p, "a", size, "replace retired career", loading=True)
            scenarios.append(("replace retired career", cuts, (None, None, True, True), (1000, 0, False, True), target, count))
            replacement_count = count
        finally:
            p.stop(save=False)
        # Do not let an arbitrary frame phase weaken atomicity coverage.
        # Replay from the exact previously committed retired cartridge;
        # use only the real controller and ordinary title idle time to
        # vary the replacement seed/phase. Every observed cut from every
        # attempt is still cold-booted below, not merely the best attempt.
        for attempt, delay in enumerate((0, 17, 37, 61, 89, 127, 181, 239), 1):
            if replacement_count >= 2:
                break
            retry = Path(temp) / f"replacement-retry-{attempt}.gbc"
            shutil.copyfile(rom, retry)
            retry.with_suffix(".gbc.ram").write_bytes(retired_cartridge)
            p = boot(retry)
            try:
                assert "A: LAST RESULT" in screen_lines(p), screen_lines(p)
                press(p, "a", settle=1200)
                assert "CAREER COMPLETE" in screen_lines(p), screen_lines(p)
                press(p, "start", settle=1100 + delay)
                assert "START A NEW CAREER" in screen_lines(p), screen_lines(p)
                assert cartridge(p) == retired_cartridge
                label = f"replace retired career retry {attempt}"
                cuts, target, replacement_count = capture(p, "a", size, label, loading=True)
                scenarios.append((label, cuts, (None, None, True, True), (1000, 0, False, True), target, replacement_count))
            finally:
                p.stop(save=False)
        assert {case[4] for case in scenarios} == {0, 1}
        for label, cuts, old, new, _, _ in scenarios:
            cold_check(rom, cuts, label, old, new, size)
        assert replacement_count >= 2, "Turbo replacement: insufficient distinct interrupted-frame coverage after bounded replay"
        print(f"PASS: {sum(len(case[1]) for case in scenarios)} cold boots from real SRAM cuts; "
              f"{sum(case[5] for case in scenarios)} distinct interrupted snapshots; "
              "both redundant records, atomic ranking and replacement, foreign-bank isolation", flush=True)


    if planner is not None:
        check_moon_cut(rom, planner.resolve())


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else None)
