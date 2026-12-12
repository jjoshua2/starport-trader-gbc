#!/usr/bin/env python3
"""Actual game legacy newspaper, survey, return and durable single claim.

SRAM is emitted by the native core fixture, not fabricated from host structs.
Only the previous captain's accomplishment is a fixture. The new captain's
read, acceptance, travel and reward are driven by ordinary controller input.
"""
import shutil
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from emulator_defeat_test import boot, press, screen_lines, title_state, open_hub_option, save_and_exit_port
from emulator_encounter_actions import wait_encounter_or_hub, safe_handle, wait_hub
from emulator_interrupted_save import cartridge, BANK
from emulator_achievement_integrated import exploration

OUT = Path('build/achievement-ui')
OUT.mkdir(parents=True, exist_ok=True)


def expect(p, *labels):
    rows = screen_lines(p)
    for label in labels:
        assert label in rows, (label, rows)
    return rows


def snap(p, label):
    p.tick(1, render=True)
    p.screen.image.save(OUT / f'legacy-{label}.png')


def open_log(p, objective=None, world=None):
    press(p, 'select')  # port report
    press(p, 'right')  # quest log
    expect(p, 'QUEST LOG', 'L:Legacy SEL: Track')
    if objective:
        expect(p, objective, world)
        press(p, 'select')
        expect(p, 'KNOWN OBJECTIVES', '> ' + world)
        press(p, 'b')
    elif objective is False:
        expect(p, 'No open quests')
    snap(p, 'quest-log')
    press(p, 'left')
    expect(p, 'LEGACY DISPATCH', 'MIRA VOSS')


def close_log(p):
    press(p, 'b')
    expect(p, 'QUEST LOG', 'L:Legacy SEL: Track')
    press(p, 'b'); press(p, 'b')
    expect(p, 'SELECT: PORT INFO')


def warp(p, name):
    open_hub_option(p, 'GALAXY MAP')
    press(p, 'right', settle=80)  # Next reachable quest
    assert screen_lines(p)[14] == name, screen_lines(p)
    press(p, 'a')
    expect(p, f'Target: {name}', 'KNOWN QUEST TARGET', 'Confirm voyage?')
    press(p, 'a', settle=100)
    for _ in range(200):
        kind, detail = wait_encounter_or_hub(p)
        if kind == 'hub':
            return
        assert kind == 'encounter', screen_lines(p)
        safe_handle(p, detail)
    raise AssertionError('legacy voyage failed to resolve')


def main(rom, fixture):
    initial = fixture.read_bytes()
    assert len(initial) == 4 * BANK
    with TemporaryDirectory(prefix='legacy-dispatch-') as tmp:
        local = Path(tmp) / 'legacy.gbc'
        shutil.copyfile(rom, local)
        Path(f'{local}.ram').write_bytes(initial)
        p = boot(local)
        try:
            assert title_state(p) == 'active'
            press(p, 'a', settle=1200)
            expect(p, 'SELECT: PORT INFO')
            press(p, 'select'); press(p, 'select')
            expect(p, 'LOCAL EDITION', 'A: Buy B: Cancel')
            press(p, 'a', settle=1200)
            expect(p, 'SEL: LEGACY STORY')
            press(p, 'select')
            rows = expect(p, 'LEGACY DISPATCH', 'MIRA VOSS', 'Classic: no payout', 'A: ACCEPT SURVEY')
            target, origin = rows[10], rows[12]
            assert target and origin and target != origin
            snap(p, 'newspaper')
            press(p, 'a'); expect(p, 'SURVEY IN PROGRESS')
            snap(p, 'accepted')
            press(p, 'b'); press(p, 'b'); press(p, 'b')
            save_and_exit_port(p);p.stop();p = boot(local)
            press(p, 'a', settle=1200)
            open_log(p, 'Legacy survey', target);expect(p, 'SURVEY IN PROGRESS', target, origin);close_log(p)
            warp(p, target);exploration(p,2,origin);open_log(p, 'File report', origin);expect(p, 'REPORT READY', 'Return to origin');snap(p, 'report');close_log(p)
            warp(p, origin);cash, _ = wait_hub(p)
            open_log(p);expect(p, 'REPORT READY', 'A: FILE REPORT')
            press(p, 'a');expect(p, 'ASSIGNMENT COMPLETE', 'Report filed');snap(p, 'claimed')
            press(p, 'a');expect(p, 'ASSIGNMENT COMPLETE')
            close_log(p);assert wait_hub(p)[0] == cash
            save_and_exit_port(p);p.stop();p=boot(local)
            press(p, 'a', settle=1200);open_log(p, False);expect(p, 'ASSIGNMENT COMPLETE')
            assert cartridge(p)[BANK:] == initial[BANK:], 'legacy quest modified another player'
            print('PASS: actual newspaper, legacy acceptance, real survey/return voyages, unpaid Classic filing and cold resume')
        finally:
            p.stop(save=False)


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
