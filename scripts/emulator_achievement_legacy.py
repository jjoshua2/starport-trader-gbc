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
from emulator_achievement_ng import expect_footer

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
    rows = expect(p, 'QUEST LOG')
    assert rows[16] == ('Left: Legacy' if 'No open quests' in rows else 'L:Legacy SEL: Track'), rows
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
    rows = expect(p, 'QUEST LOG')
    assert rows[16] == ('Left: Legacy' if 'No open quests' in rows else 'L:Legacy SEL: Track'), rows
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
            rows = expect(p, 'LEGACY DISPATCH', 'MIRA VOSS', 'Classic: no payout', 'Accept survey', 'Return report to:')
            expect_footer(p, 'Accept', 'Back')
            target, origin = rows[8], rows[10]
            assert target and origin and target != origin
            snap(p, 'newspaper')
            # The first deliberate read records its existing badge. Let
            # that deferred save finish before checking a plain round trip.
            p.tick(360)
            unchanged=cartridge(p)
            press(p, 'b');expect(p, 'SEL: LEGACY STORY')
            press(p, 'select');expect(p, 'Accept survey')
            expect_footer(p, 'Accept', 'Back')
            assert cartridge(p)==unchanged, 'browsing an unaccepted survey changed SRAM'
            press(p, 'a'); expect(p, 'SURVEY IN PROGRESS')
            expect_footer(p, '', 'Back')
            snap(p, 'accepted')
            press(p, 'b'); press(p, 'b'); press(p, 'b')
            save_and_exit_port(p);p.stop();p = boot(local)
            press(p, 'a', settle=1200)
            open_log(p, 'Legacy survey', target);expect(p, 'SURVEY IN PROGRESS', target, origin);close_log(p)
            warp(p, target);exploration(p,2,origin);open_log(p, 'File report', origin);expect(p, 'REPORT READY', 'Return to origin')
            expect_footer(p, '', 'Back');snap(p, 'report');close_log(p)
            warp(p, origin);cash, _ = wait_hub(p)
            open_log(p);expect(p, 'REPORT READY', 'File report', 'Return report to:')
            expect_footer(p, 'Confirm', 'Back');snap(p, 'filing')
            press(p, 'a');expect(p, 'ASSIGNMENT COMPLETE', 'Report filed', 'Report station:');snap(p, 'claimed')
            expect_footer(p, '', 'Back')
            press(p, 'a');expect(p, 'ASSIGNMENT COMPLETE')
            close_log(p);assert wait_hub(p)[0] == cash
            save_and_exit_port(p);p.stop();p=boot(local)
            press(p, 'a', settle=1200);open_log(p, False);expect(p, 'ASSIGNMENT COMPLETE', 'Report station:')
            assert cartridge(p)[BANK:] == initial[BANK:], 'legacy quest modified another player'
            print('PASS: actual newspaper, legacy acceptance, real survey/return voyages, unpaid Classic filing and cold resume')
        finally:
            p.stop(save=False)


def courier(rom, fixture):
    initial = fixture.with_suffix('.courier.ram').read_bytes()
    with TemporaryDirectory(prefix='legacy-courier-') as tmp:
        local = Path(tmp) / 'contract.gbc'
        shutil.copyfile(rom, local)
        Path(f'{local}.ram').write_bytes(initial)
        p = boot(local)
        try:
            press(p, 'a', settle=1200)
            press(p, 'select'); press(p, 'select'); press(p, 'a', settle=1200)
            expect(p, 'SEL: LEGACY STORY')
            press(p, 'select')
            rows = expect(p, 'MIRA VOSS', 'Merchant', 'Deliver manifest to',
                          'Return receipt to', 'Limit: 3 jumps', 'Reward: 600 cr')
            target, origin = rows[8], rows[10]
            expect_footer(p, 'Accept', 'Back')
            snap(p, 'contract-offer')
            press(p, 'b'); press(p, 'select')
            expect(p, 'Limit: 3 jumps')
            press(p, 'a'); expect(p, 'Awaiting delivery', 'Jumps left: 3')
            press(p, 'b'); press(p, 'b'); press(p, 'b')
            warp(p, target)
            open_log(p, 'Deliver (2 left)', target)
            expect(p, 'Hand over manifest', 'Jumps left: 2')
            expect_footer(p, 'Confirm', 'Back')
            snap(p, 'contract-delivery')
            press(p, 'a'); expect(p, 'Receipt ready')
            close_log(p)
            save_and_exit_port(p); p.stop(); p = boot(local)
            press(p, 'a', settle=1200)
            open_log(p, 'File (2 left)', origin)
            expect(p, 'Jumps left: 2', 'Receipt ready')
            close_log(p)
            warp(p, origin)
            cash, _ = wait_hub(p)
            open_log(p)
            expect(p, 'File for payment', 'Jumps left: 1')
            press(p, 'a'); press(p, 'a')
            expect(p, 'MIRA VOSS', 'Last job finished!', 'Receipt station:')
            snap(p, 'contract-paid')
            close_log(p)
            assert wait_hub(p)[0] == cash + 600
            press(p, 'select'); press(p, 'select'); press(p, 'a', settle=1200)
            expect(p, 'SEL: JOB COMPLETE')
            snap(p, 'contract-news')
            press(p, 'select'); expect(p, 'MIRA VOSS', 'Last job finished!', 'Receipt station:')
            press(p, 'b'); press(p, 'b'); press(p, 'b')
            open_hub_option(p, 'CAREER')
            press(p, 'right'); press(p, 'right', settle=180)
            totals = [' '.join(row.split()) for row in screen_lines(p)]
            assert {'Voyages: 2', 'Profit: 0', 'All wins: 1'} <= set(totals), totals
            snap(p, 'lifetime')
            press(p, 'b'); press(p, 'b')
            press(p, 'a'); press(p, 'a', settle=1200)
            rows = expect(p, 'CAREER COMPLETE')
            assert 'Job done' in rows[9], rows
            snap(p, 'contract-ending')
            assert cartridge(p)[BANK:] == initial[BANK:]
            print('PASS: NG+ dispatch, manifest, receipt after cold resume, one payment, lifetime and ending')
        finally:
            p.stop(save=False)


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
    courier(Path(sys.argv[1]), Path(sys.argv[2]))
