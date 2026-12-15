#!/usr/bin/env python3
"""Controller-only repeat, quantity shortcut, and no unintended commits."""
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import sys

from emulator_defeat_test import boot, open_hub_option, press, screen_lines


def cursor(rows):
    selected = [i for i in range(4, 14) if rows[i].startswith(">")]
    return selected[0] if len(selected) == 1 else None


def hold(p, button, frames, settle=240):
    p.button_press(button)
    p.tick(frames, render=False)
    p.button_release(button)
    p.tick(settle, render=False)


def quantity(p):
    match = re.fullmatch(r"Quantity: (\d+) / (\d+)", screen_lines(p)[10])
    assert match, screen_lines(p)
    return tuple(map(int, match.groups()))


def bank(p):
    return bytes(p.memory[0, address] for address in range(0xA000, 0xC000))


def check(p):
    press(p, "start", settle=6000)
    open_hub_option(p, "MARKET")
    before = bank(p)
    assert cursor(screen_lines(p)) == 4
    press(p, "down")
    assert cursor(screen_lines(p)) == 5
    press(p, "up")
    assert cursor(screen_lines(p)) == 4

    # Observe cursor positions, not transient arrow erasure.
    p.button_press("down")
    moves = []
    for frame in range(100):
        p.tick(1, render=False)
        selected = cursor(screen_lines(p))
        if selected is not None and (not moves or moves[-1] != selected):
            moves.append(selected)
    p.button_release("down")
    p.tick(240, render=False)
    assert len(moves) >= 4, moves
    stopped = cursor(screen_lines(p))
    p.tick(120, render=False)
    assert cursor(screen_lines(p)) == stopped
    press(p, "up")
    assert cursor(screen_lines(p)) == 4 + (stopped - 5) % 10
    for _ in range(10):
        if cursor(screen_lines(p)) == 4:
            break
        press(p, "up")
    assert cursor(screen_lines(p)) == 4

    # Market left/right is a toggle, not a repeatable direction.
    hold(p, "right", 120)
    assert screen_lines(p)[2].startswith("SELL")
    hold(p, "left", 120)
    rows = screen_lines(p)
    assert rows[2].startswith("BUY")
    price, stock = map(int, rows[4].split()[-2:])
    credits = int(rows[2].split(":")[-1])

    # A held through the transition must not buy or reopen the dialog.
    hold(p, "a", 120)
    q, maximum = quantity(p)
    assert q == 1 and maximum >= 1, (q, maximum)
    initial = screen_lines(p)
    p.tick(1,render=True)
    initial_pixels = p.screen.image.convert("RGB").tobytes()
    hold(p, "select", 120)
    assert quantity(p) == (maximum, maximum)
    expanded = screen_lines(p)
    assert all(initial[i] == expanded[i] for i in range(18) if i not in (10, 11, 16))
    assert initial[16]=="Hold 0>1/15"
    assert expanded[16]==f"Hold 0>{maximum}/15"
    assert expanded[11] == f"Total: {maximum * price}"
    press(p, "select")
    assert quantity(p) == (1, maximum)
    assert screen_lines(p) == initial
    p.tick(1,render=True)
    assert p.screen.image.convert("RGB").tobytes() == initial_pixels, "Partial redraw did not restore original dialog"
    press(p, "left")
    assert quantity(p) == (1, maximum)
    hold(p, "right", 180)
    assert 1 <= quantity(p)[0] <= maximum
    press(p, "select")
    if quantity(p)[0] != maximum:
        press(p, "select")
    assert quantity(p) == (maximum, maximum)
    assert bank(p) == before, "Navigation or proposed quantities wrote SRAM"

    press(p, "b")
    assert screen_lines(p) == rows, "Cancel changed market state"
    press(p, "a")
    assert quantity(p) == (1, maximum)
    hold(p, "a", 180, settle=520)
    after = screen_lines(p)
    assert after[2].startswith("BUY"), after
    assert int(after[2].split(":")[-1]) == credits - price, after
    assert int(after[4].split()[-1]) == stock - 1, after
    assert bank(p) != before, "Confirmed purchase did not persist"


def main(rom):
    with TemporaryDirectory(prefix="starport-navigation-") as tmp:
        local = Path(tmp) / "navigation.gbc"
        shutil.copyfile(rom, local)
        p = boot(local)
        try:
            check(p)
        finally:
            p.stop(save=False)
    print("PASS: directional holds, release/reversal, edge-only actions, max toggle and single durable purchase")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
