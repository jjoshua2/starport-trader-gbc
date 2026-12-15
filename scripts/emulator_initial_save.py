#!/usr/bin/env python3
"""Require a durable first checkpoint before a new career becomes playable.

Real controls construct each candidate. The sole injected fault drops its
commit marker at st_save_verify, after capturing the actual attempted record.
Matching host codecs decode the saves; no live game state is fabricated.
"""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

# Configure the shipping font before emulator helpers inspect native text.
os.environ["STORY_FONT_REVIEW"] = "1"
from emulator_quest_offers_review import configure
configure(10, True)
from emulator_clock_policy import EXPECT_FAST, assert_speed
from emulator_defeat_test import boot, open_hub_option, open_title_menu, press, screen_lines, title_state
from emulator_interrupted_save import BANK, cartridge, newest, sequence
from emulator_terminal_save import has_award, occupied, without_ack
from profile_startup import symbols

SCALE = 1 if EXPECT_FAST else 2
SETTLE = 60 * SCALE
STATUS = {0: "empty", 1: "active", 2: "result"}


def tap(p, key, settle=SETTLE):
    press(p, key, settle=settle)


def decoded(planner, raw):
    return json.loads(subprocess.check_output([str(planner), "--initial-state"], input=raw[:BANK]))


def name(value):
    return bytes.fromhex(value).split(b"\0", 1)[0].decode("ascii")


def stable(state):
    result = dict(state)
    result["state"] = without_ack(result["state"])
    return result


class Trace:
    def __init__(self, p, names, size, target, fault):
        self.p, self.names, self.size, self.target = p, names, size, target
        self.fault, self.published = fault, False
        self.calls, self.attempts, self.initial, self.errors, self.forbidden = Counter(), [], [], [], []
        self.hooks = []
        for symbol in ("st_generate_galaxy", "st_genesis", "st_draw_hub", "st_draw_service_tip",
                       "st_career_finish", "st_draw_career_ending"):
            self.hook(symbol, self.called, symbol)
        self.hook("st_save_verify", self.verify, None)

    def hook(self, symbol, callback, argument):
        assert symbol in self.names, symbol
        self.p.hook_register(*self.names[symbol], callback, argument)
        self.hooks.append(self.names[symbol])

    def called(self, symbol):
        self.calls[symbol] += 1
        if not self.published and symbol in ("st_draw_hub", "st_draw_service_tip", "st_draw_career_ending"):
            self.forbidden.append(symbol)

    def verify(self, _):
        # PyBoy may swallow callback exceptions, so report them outside.
        try:
            raw = cartridge(self.p)
            self.attempts.append(raw)
            if not self.published:
                self.initial.append(raw)
                if self.fault:
                    # The only emulator-memory write in this regression.
                    self.p.memory[0, 0xa000 + self.target * self.size] = 0
                else:
                    self.published = True
        except Exception as error:
            self.errors.append(repr(error))

    def check(self):
        assert not self.errors, self.errors
        assert not self.forbidden, ("gameplay presented before first publication", self.forbidden)
        assert self.calls["st_generate_galaxy"] == self.calls["st_genesis"] == 1, self.calls

    def close(self):
        for address in self.hooks:
            self.p.hook_deregister(*address)
        self.hooks.clear()


class Run:
    def __init__(self, rom, local, planner, names, output, case, flow, fixture):
        self.rom, self.local, self.planner, self.names = rom, local, planner, names
        self.output, self.case, self.flow = output, case, flow
        self.before, self.old = fixture, decoded(planner, fixture)
        self.size = self.old["slot_bytes"]
        if self.old["status"]:
            self.index, self.seq = newest(fixture[:BANK], self.size)
            self.good = slice(self.index * self.size, (self.index + 1) * self.size)
        else:
            self.index, self.seq, self.good = 1, 0, None
        self.target = 1 - self.index
        self.p = boot(local)
        self.trace = None
        self.title(self.old["status"])
        assert cartridge(self.p) == fixture

    def value(self, field, p=None):
        p = self.p if p is None else p
        address = self.names["st_main_" + field][1]
        return p.memory[1, address] if address >= 0xd000 else p.memory[address]

    def capture(self, suffix):
        self.p.screen.image.save(self.output / f"{self.case}-{self.flow}-{suffix}.png")

    def title(self, status):
        assert title_state(self.p) == STATUS[status] and self.value("page") == 0, screen_lines(self.p)
        assert self.value("saved_game_status") == status
        assert_speed(self.p)

    def prepare(self):
        p = self.p
        open_title_menu(p, settle=SETTLE)
        tap(p, "select")
        if "> NEW GAME+" in screen_lines(p):
            tap(p, "a"); tap(p, "left"); tap(p, "down")
        assert "NEW COMMANDER" in screen_lines(p), screen_lines(p)
        # Deliberately use a non-default allocation and an accepted name.
        tap(p, "left"); tap(p, "down"); tap(p, "right"); tap(p, "up")
        if self.case == "bonus":
            assert "NG+ 21 points max" in screen_lines(p), screen_lines(p)
            tap(p, "right")
            expected = "Used: 21/21 Left: 0" if "st_draw_unused_points" in self.names else "Used: 21/21"
            assert expected in screen_lines(p), screen_lines(p)
        tap(p, "select"); tap(p, "select")
        assert "COMMANDER NAME" in screen_lines(p), screen_lines(p)
        tap(p, "a")
        assert "NEW COMMANDER" in screen_lines(p) and "COMMANDER" in screen_lines(p)
        assert self.value("setup_difficulty") == 2
        self.capture("setup")
        assert cartridge(p) == self.before, "setup wrote a career"
        if self.old["status"]:
            tap(p, "a")
            assert "START A NEW CAREER" in screen_lines(p), screen_lines(p)
        self.trace = Trace(p, self.names, self.size, self.target, self.flow != "reference")

    def wait_write(self, count):
        for _ in range(900):
            self.p.tick(10, render=False)
            assert not self.trace.errors, self.trace.errors
            if len(self.trace.initial) >= count:
                break
        else:
            raise AssertionError(("first checkpoint did not attempt publication", screen_lines(self.p)))
        self.p.tick(SETTLE)
        assert len(self.trace.initial) == count
        self.trace.check()

    def write(self, count):
        self.p.button_press("a"); self.p.tick(2); self.p.button_release("a")
        self.wait_write(count)

    def preserved(self):
        raw = cartridge(self.p)
        assert raw[BANK:] == self.before[BANK:], "another family bank changed"
        if self.good is not None:
            assert raw[self.good] == self.before[self.good], "previous valid record changed"
            assert newest(raw[:BANK], self.size) == (self.index, self.seq)
        else:
            assert all(sequence(raw[i * self.size:(i + 1) * self.size], self.size) is None for i in range(2))
        assert decoded(self.planner, raw) == self.old, "unpublished candidate changed the visible save"
        self.trace.check()
        return raw

    def warning(self):
        rows = screen_lines(self.p)
        assert rows[16:] == ["NEW SAVE FAILED", "A:Retry B:Title"], rows
        assert self.value("page") not in (1, 45), "new career entered a gameplay/tip page before commit"
        assert self.value("saved_game_status") == self.old["status"]
        self.preserved()
        # Loading-only stays at loading speed inside this blocking prompt;
        # its normal-clock assertion belongs after successful Retry or B.

    def candidate(self):
        first = self.trace.initial[0]
        record = slice(self.target * self.size, (self.target + 1) * self.size)
        assert newest(first[:BANK], self.size) == (self.target, self.seq + 1)
        for raw in self.trace.initial:
            assert raw[record] == first[record], "retry reconstructed or changed the candidate"
            assert raw[BANK:] == self.before[BANK:]
            if self.good is not None:
                assert raw[self.good] == self.before[self.good]
        state = decoded(self.planner, first)
        assert state["status"] == 1 and state["state"]["ending"] == 0
        assert name(state["name"]) == "COMMANDER"
        assert state["skills"] == ([5, 6, 5, 5] if self.case == "bonus" else [4, 6, 5, 5])
        assert state["state"]["difficulty"] == 2 and state["days"] == 0
        if "budget" in state["state"]:
            assert state["state"]["budget"] == (21 if self.case == "bonus" else 20)
            assert state["state"]["mode"] == 0
        if self.old["status"]:
            for field in ("completed", "endings", "moon_wins", "legacy", "wins_by_level", "scores", "lifetime"):
                assert state["state"][field] == self.old["state"][field], field
            for field in ("archive", "bests", "preferences", "leave_empty", "combat_options", "service_tips"):
                assert state[field] == self.old[field], field
            if "profile" in state["state"]:
                assert state["state"]["profile"] == self.old["state"]["profile"]
                assert state["state"]["ng_scores"] == self.old["state"]["ng_scores"]
        else:
            assert state["state"]["completed"] == state["state"]["moon_wins"] == 0
            assert occupied(state["state"]["scores"]) == 0 and not state["archive"]
        assert state["state"]["best"] == 0, "new career retained an old result's best announcement"
        return state

    def cold_check(self, raw, status, state):
        with TemporaryDirectory(prefix="initial-save-cold-") as temp:
            rom = Path(temp) / "cold.gbc"
            shutil.copyfile(self.rom, rom)
            rom.with_suffix(".gbc.ram").write_bytes(raw)
            p = boot(rom)
            try:
                assert title_state(p) == STATUS[status], screen_lines(p)
                assert cartridge(p) == raw
                if status:
                    tap(p, "a", 1200)
                    assert decoded(self.planner, cartridge(p)) == state
                    # Confirm Continue loaded the exact full decoded game,
                    # not merely that the stored checkpoint stayed intact.
                    address = self.names["st_main_game"][1]
                    game_hash = 2166136261
                    for at in range(address, address + state["game_bytes"]):
                        value = p.memory[1, at] if at >= 0xd000 else p.memory[at]
                        game_hash = ((game_hash ^ value) * 16777619) & 0xffffffff
                    assert game_hash == state["state"]["game_hash"], "cold Continue loaded a different game"
                    if status == 2:
                        assert any(label in screen_lines(p) for label in ("CAREER COMPLETE", "MOON CLAIMED"))
                    else:
                        assert self.value("page", p) in (1, 45), screen_lines(p)
                        assert "Credits: 1000" in screen_lines(p) or "FLIGHT TIP" in screen_lines(p), screen_lines(p)
                    p.tick(480, render=False)
                    assert cartridge(p) == raw, "cold resume republished or changed the checkpoint"
                assert_speed(p)
            finally:
                p.stop(save=False)

    def accounting(self, before, now, moon=False):
        old, state = before["state"], now["state"]
        assert now["status"] == 2 and state["ending"] == (4 if moon else 2)
        assert state["completed"] == old["completed"] + 1
        assert state["moon_wins"] == old["moon_wins"] + int(moon)
        assert state["endings"] == old["endings"] | (4 if moon else 2)
        wins = list(old["wins_by_level"]); wins[2] += int(moon)
        assert state["wins_by_level"] == wins
        assert state["legacy"] == old["legacy"] + int(moon)
        assert state["lifetime"] == old["lifetime"]
        ranked = "ng_scores" if self.case == "bonus" else "scores"
        assert occupied(state[ranked]) == occupied(old[ranked]) + 1
        matches = [row for row in state[ranked] if name(row["name"]) == "COMMANDER"]
        assert len(matches) == 1 and matches[0]["ending"] == (2 if moon else 1), matches
        if self.case == "bonus":
            assert state["scores"] == old["scores"] and matches[0]["budget"] == 21 and matches[0]["mode"] == 0
        elif "ng_scores" in state:
            assert state["ng_scores"] == old["ng_scores"]
        bests = list(before["bests"])
        at = 5 * int(self.case == "bonus") + 2
        value = (now["points"] & 0xffffffff) ^ 0x80000000
        prior = bests[at]
        flag = (1 if not prior else 2) if value > prior else 3 if value == prior else 0
        bests[at] = max(prior, value)
        assert state["best"] == flag and now["bests"] == bests, ("personal best", prior, value, state)
        if not moon:
            assert now["archive"] == before["archive"], "retirement incorrectly archived a captain"
            if "profile" in state:
                assert state["profile"] == old["profile"], "retirement fabricated an award"
        else:
            assert now["archive"][1:] == before["archive"]
            entry = now["archive"][0]
            assert name(entry["name"]) == "COMMANDER" and entry["sequence"] == state["completed"]
            assert entry["ending"] == 2 and entry["difficulty"] == 2
            assert not has_award(old, "profile", "MOON_NORMAL")
            assert has_award(state, "profile", "MOON_NORMAL") and has_award(state, "career", "MOON_NORMAL")
            assert has_award(state, "new_awards", "MOON_NORMAL")
            # MOON_NORMAL is not a story-worthy catalog fact. The shared
            # moon facts belong in this new archive entry, but were already
            # earned by the prior Beginner captain, so are not new facts.
            for award in ("FIRST_MOON", "PEACEFUL", "QUICK_MOON", "LOW_COST_MOON"):
                assert has_award({"profile": entry["facts"]}, "profile", award)
            assert not any(bytes.fromhex(entry["new_facts"]))

    def retire(self, candidate):
        if self.value("page") == 45:
            assert self.case == "active" and self.trace.calls["st_draw_service_tip"] > 0
            tap(self.p, "b")
        assert self.value("page") == 1
        open_hub_option(self.p, "CAREER")
        tap(self.p, "a")
        assert "CONFIRM RETIREMENT" in screen_lines(self.p), screen_lines(self.p)
        tap(self.p, "a", 1600)
        rows = screen_lines(self.p)
        assert "CAREER COMPLETE" in rows and rows[17] == "A: Rankings B: Title", rows
        assert self.trace.calls["st_career_finish"] == 1
        now = decoded(self.planner, cartridge(self.p))
        self.accounting(candidate, now)
        assert cartridge(self.p)[BANK:] == self.before[BANK:]
        assert self.value("saved_game_status") == 2
        self.capture("retired")
        tap(self.p, "a")
        assert "CAREER RANKINGS" in screen_lines(self.p), screen_lines(self.p)
        tap(self.p, "b")
        self.title(2)
        raw = cartridge(self.p)
        assert stable(decoded(self.planner, raw)) == stable(now)
        self.cold_check(raw, 2, decoded(self.planner, raw))
        assert self.trace.calls["st_career_finish"] == 1
        return now


def exercise(run):
    run.prepare()
    run.write(1)
    p = run.p
    if run.flow != "reference":
        run.warning(); run.capture("failed")
        # A deliberate Retry accepts once only after its full release.
        p.button_press("a"); p.tick(120 * SCALE)
        run.warning(); assert len(run.trace.initial) == 1
        p.button_release("a"); run.wait_write(2); run.warning()
        run.write(3); run.warning()
        for key in ("start", "select", "right"):
            tap(p, key); run.warning()
        p.tick(480, render=False)
        assert len(run.trace.initial) == 3
        run.candidate()
        if run.flow == "cancel":
            failed = run.preserved()
            # B wins a physical A+B chord. Keeping A held cannot retry or
            # enter the old career; this modal waits for complete release.
            p.button_press("a"); p.button_press("b"); p.tick(SETTLE)
            run.warning()
            p.button_release("b"); p.tick(SETTLE)
            run.warning(); assert len(run.trace.initial) == 3
            p.button_release("a"); p.tick(SETTLE)
            run.title(run.old["status"])
            p.tick(480, render=False)
            assert cartridge(p) == failed
            assert len(run.trace.initial) == 3 and not run.trace.published
            run.preserved(); run.capture("cancelled-title")
            run.cold_check(failed, run.old["status"], run.old)
            return {"attempts": 3, "published": False}
        run.trace.fault = False
        run.write(4)
    assert run.trace.published
    candidate = run.candidate()
    assert run.value("saved_game_status") == 1 and run.value("page") in (1, 45)
    assert_speed(p)
    published = run.trace.initial[-1]
    assert cartridge(p) == published, "successful first checkpoint did not publish the same candidate"
    assert newest(published[:BANK], run.size) == (run.target, run.seq + 1)
    run.capture("committed")
    run.cold_check(published, 1, candidate)
    ending = run.retire(candidate)
    result = {"attempts": len(run.trace.initial), "published": True,
              "candidate": candidate, "ending": ending,
              "candidate_sha256": hashlib.sha256(published[run.target * run.size:(run.target + 1) * run.size]).hexdigest()}
    if run.case == "bonus" and run.flow == "retry":
        result["moon"] = moon_follow_on(run, published, candidate)
    return result


def moon_follow_on(run, published, candidate):
    """One bounded real-API fixture transition after native publication.

    Starting from the first active record (not the separate retirement
    branch), buy the moon through the shared planner's production campaign
    APIs, then require native claim to publish new Normal/NG+ evidence once.
    """
    ready = subprocess.check_output([str(run.planner), "--initial-moon-ready"], input=published[:BANK])
    assert len(ready) == BANK
    fixture = ready + published[BANK:]
    before = decoded(run.planner, fixture)
    # Production quote refresh consumes RNG as the fixture visits the moon
    # seller and Utopia. The generated world/stock/wormhole content remains
    # identical; first-checkpoint Retry above still compares every byte.
    for field in ("name", "skills", "galaxy_hash", "preferences", "leave_empty", "combat_options"):
        assert before[field] == candidate[field], field
    assert before["state"]["budget"] == 21 and before["state"]["mode"] == 0
    for field in ("completed", "moon_wins", "legacy", "scores", "ng_scores"):
        assert before["state"][field] == candidate["state"][field]
    with TemporaryDirectory(prefix="initial-save-moon-") as temp:
        rom = Path(temp) / "moon.gbc"
        shutil.copyfile(run.rom, rom); rom.with_suffix(".gbc.ram").write_bytes(fixture)
        p = boot(rom)
        try:
            assert title_state(p) == "active"
            tap(p, "a", 1200); tap(p, "select"); tap(p, "a")
            assert "YOUR MOON" in screen_lines(p), screen_lines(p)
            tap(p, "a", 1600)
            assert "MOON CLAIMED" in screen_lines(p), screen_lines(p)
            now = decoded(run.planner, cartridge(p))
            run.accounting(before, now, moon=True)
            assert cartridge(p)[BANK:] == published[BANK:]
            p.screen.image.save(run.output / "bonus-retry-moon-committed.png")
            tap(p, "b")
            assert title_state(p) == "result"
            raw = cartridge(p)
            assert stable(decoded(run.planner, raw)) == stable(now)
            run.cold_check(raw, 2, decoded(run.planner, raw))
            assert_speed(p)
            return now
        finally:
            p.stop(save=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--case", choices=("empty", "active", "completed", "bonus"))
    parser.add_argument("--flow", choices=("reference", "retry", "cancel"), help="isolate a baseline negative control")
    args = parser.parse_args()
    args.rom, args.planner = args.rom.resolve(), args.planner.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    names = symbols(args.rom.with_suffix(".noi"))
    integrated = "st_ach_live_create_mode" in names
    cases = (args.case,) if args.case else (("empty", "active", "completed", "bonus") if integrated else ("empty", "active", "completed"))
    results = []
    for case in cases:
        assert integrated or case != "bonus"
        fixture = subprocess.check_output([str(args.planner), "--initial-" + case])
        assert len(fixture) == 4 * BANK
        for flow in ((args.flow,) if args.flow else ("reference", "retry", "cancel")):
            with TemporaryDirectory(prefix="starport-initial-save-") as temp:
                local = Path(temp) / "initial.gbc"
                shutil.copyfile(args.rom, local); local.with_suffix(".gbc.ram").write_bytes(fixture)
                run = Run(args.rom, local, args.planner, names, args.output, case, flow, fixture)
                try:
                    result = exercise(run)
                    results.append({"case": case, "flow": flow, **result})
                    print(f"PASS: {case} {flow}; one construction, candidate/CRC/banks/cold boot/accounting verified", flush=True)
                except Exception:
                    run.capture("failure")
                    (args.output / f"{case}-{flow}-failure.txt").write_text("\n".join(screen_lines(run.p)) + "\n")
                    raise
                finally:
                    if run.trace is not None:
                        run.trace.close()
                    run.p.stop(save=False)
    (args.output / "summary.json").write_text(json.dumps({
        "rom": str(args.rom), "integrated": integrated, "double_speed": EXPECT_FAST,
        "routes": len(results), "results": results,
    }, indent=2) + "\n")
    print(f"PASS: {len(results)} first-checkpoint routes; durable-only play, same-candidate Retry, Title cancellation, exact-once endings", flush=True)


if __name__ == "__main__":
    main()
