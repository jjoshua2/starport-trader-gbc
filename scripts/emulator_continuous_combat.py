#!/usr/bin/env python3
"""Real controller tests for optional Palm-style continuous combat."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys
from emulator_encounter_actions import boot, press, screen_lines

def rounds(p):
    rows = screen_lines(p)
    assert rows[9].startswith("Battle round: "), rows
    return int(rows[9].split(":")[1])

def wait_for(p, predicate, budget=180):
    for _ in range(budget):
        p.tick(1, render=False)
        if predicate():
            return
    raise AssertionError(screen_lines(p))

def check(rom, planner, mode, button, label):
    with TemporaryDirectory(prefix="starport-auto-combat-") as temp:
        local = Path(temp) / "combat.gbc"
        shutil.copyfile(rom, local)
        local.with_suffix(".gbc.ram").write_bytes(
            subprocess.check_output([str(planner.resolve()), "--continuous-" + mode]))
        p = boot(local)
        try:
            assert "A: CONTINUE" in screen_lines(p), screen_lines(p)
            press(p, "a", 1200)
            assert rounds(p) == 0
            p.button_press(button)
            p.tick(2, render=False)
            p.button_release(button)
            if mode == "low-hull":
                p.tick(300, render=False)
                assert rounds(p) == 1 and "ANY BUTTON: STOP" not in screen_lines(p)
                return
            wait_for(p, lambda: label in screen_lines(p))
            assert rounds(p) == 1, screen_lines(p)
            wait_for(p, lambda: "Battle round: 2" in screen_lines(p) and label in screen_lines(p))
            # A cancellation must be consumed rather than issue a different
            # action; even holding it must not start another combat turn.
            p.button_press("a")
            p.tick(120, render=False)
            p.button_release("a")
            p.tick(120, render=False)
            assert rounds(p) == 2, screen_lines(p)
            assert "ANY BUTTON: STOP" not in screen_lines(p)
            press(p, "start", 120)
            p.stop()
            p = boot(local)
            press(p, "a", 1200)
            assert rounds(p) == 2, screen_lines(p)
            assert "ANY BUTTON: STOP" not in screen_lines(p)
            p.tick(180, render=False)
            assert rounds(p) == 2, "Resume restarted automation"
        finally:
            p.stop(save=False)

if __name__ == "__main__":
    rom, planner = map(Path, sys.argv[1:3])
    check(rom, planner, "attack", "select", "AUTO ATTACK")
    check(rom, planner, "flee", "b", "AUTO RETREAT")
    check(rom, planner, "low-hull", "select", "AUTO ATTACK")
    print("PASS: opted-in attack/retreat, consumed interruption, manual low hull, cold resume")
