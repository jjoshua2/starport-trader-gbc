"""Play The Broken Relay with controller input on the integrated cartridge.
The only initial setup is the existing core ROM's earned-moon fixture.
"""
import re
import shutil
from profile_startup import symbols
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from emulator_defeat_test import boot, press, screen_lines, open_title_menu, graphical_footer, title_state
from emulator_defeat_test import check_port_notice, wait_port_notice
from emulator_interrupted_save import select_bank, bank, cartridge, stride, newest

OUT = Path("build/frontier")
OUT.mkdir(parents=True, exist_ok=True)


def idle_art(p, bottom, reduced):
    """Only the illustrated rows may move, never a control or the save."""
    saved = cartridge(p)
    frames = set()
    fixed = set()
    for _ in range(152):
        p.tick(1, True)
        pixels = p.screen.image.tobytes()
        stride = len(pixels) // 144
        frames.add(pixels[8*stride:bottom*stride])
        fixed.add(pixels[:8*stride] + pixels[bottom*stride:])
    assert len(fixed) == 1 and cartridge(p) == saved
    assert (len(frames) == 1) if reduced else (len(frames) >= 3), (bottom, reduced, len(frames))


def presentation(source, checkpoint):
    """Exercise feedback on disposable copies of a real Haven arrival."""
    names = symbols(Path(source).with_suffix(".noi"))
    header = (Path(__file__).resolve().parents[1] / "src/audio.h").read_text()
    with TemporaryDirectory() as tmp:
        rom = Path(tmp) / "feedback.gbc"
        shutil.copyfile(source, rom)
        Path(str(rom) + ".ram").write_bytes(checkpoint)
        for reduced in (False, True):
            p = boot(rom)
            try:
                open_title_menu(p)
                if reduced:
                    for key in ("right", "a", "b"):
                        press(p, key)
                # GBDK banked byte argument follows two return addresses
                # and the saved bank. Inspect only the real sequencer entry.
                log = []
                def record(values):
                    log.append(values[p.memory[p.register_file.SP + 6]])
                cues = re.findall(r"^\s+ST_AUDIO_(\w+),", header, re.M)
                scenes = re.findall(r"^\s+ST_MUSIC_(\w+),", header, re.M)
                p.hook_register(*names["st_audio_play"], record, cues)
                if not reduced:
                    before = cartridge(p)
                    for key, expected in (
                        ("down", ["MOVE"]), ("down", []), ("right", ["MOVE"]),
                        ("b", ["CANCEL"]), ("select", ["CONFIRM"]),
                        ("b", ["CANCEL"]), ("b", ["CANCEL"]),
                    ):
                        log.clear()
                        press(p, key, 175)
                        assert log == expected, (key, log, screen_lines(p))
                    open_title_menu(p)
                    assert cartridge(p) == before
                press(p, "start", 40)
                assert "> NEW GAME+" in screen_lines(p)
                log.clear()
                press(p, "select", 40)
                assert not log and "> NEW GAME+" in screen_lines(p)
                idle_art(p, 56, reduced)
                press(p, "up")
                if not reduced:
                    p.screen.image.save(OUT / "classic-choice.png")
                for key in ("down", "a", "select"):
                    press(p, key, 40)
                assert "Survey Vale." in screen_lines(p)
                idle_art(p, 40, reduced)
                for key in ("b", "b", "b"):
                    press(p, key)
                press(p, "a", 900)
                assert "Haven / Mission" in screen_lines(p)
                idle_art(p, 32, reduced)
                if reduced:
                    continue

                p.hook_register(*names["st_audio_set_scene"], record, scenes)
                for key, cue, scene in (
                    ("right", "MOVE", "NAVIGATION"), ("right", "MOVE", "DOCK"),
                    ("start", "CONFIRM", "DOCK"), ("up", "MOVE", "DOCK"),
                    ("b", "CANCEL", "DOCK"), ("a", "TRADE", "DOCK"),
                    ("select", "CONFIRM", "DOCK"), ("a", "SELL", "DOCK"),
                    ("b", "CANCEL", "QUEST"), ("left", "MOVE", "DOCK"),
                    ("down", "MOVE", "DOCK"), ("a", "CONFIRM", "DOCK"),
                    ("b", "CANCEL", "DOCK"),
                ):
                    log.clear()
                    press(p, key, 95)
                    assert log == [cue, scene], (key, log, screen_lines(p))
            finally:
                p.stop(save=False)
    print("PASS records, browser, chooser, charter and mission motion, Reduced Motion and 13 Frontier sound/scene pairs")


class Expedition:
    def __init__(self, rom, *, selected=False):
        self.rom = rom
        self.p = boot(rom)
        if not selected:
            select_bank(self.p, 0, 2)
        self.others = self.neighbors()
        self.timings = {"Map": [], "Flight": []}

    def neighbors(self):
        return [bank(self.p, i) for i in (0, 1, 3)]

    def rows(self):
        return screen_lines(self.p)

    def expect(self, *labels):
        lines = self.rows()
        for label in labels:
            assert any(label in line for line in lines), (label, lines)

    def press(self, *keys, wait=90):
        for key in keys:
            press(self.p, key, wait)
            self.p.tick(1, True)

    def timed(self, key, action):
        # Measure through the last change to the visible map and attributes.
        frames = []
        self.p.button_press(key)
        for i in range(92):
            if i == 2:
                self.p.button_release(key)
            self.p.tick(1, i == 91)
            frames.append(tuple(bytes(self.p.memory[b, 0x9800:0x9a40]) for b in (0, 1)))
        last = max(i for i, state in enumerate(frames) if state != frames[-1]) + 2
        assert last < 90, (action, last)
        self.timings[action].append(last)

    def capture(self, name):
        self.p.screen.image.save(OUT / (name + ".png"))

    def reboot(self):
        assert self.others == self.neighbors()
        self.p.stop()
        self.p = boot(self.rom)
        self.press("a", wait=900)
        assert self.others == self.neighbors()

    def fail_copy(self, keys, cause):
        """Confirm a deliberate failure on an isolated copy of this checkpoint."""
        with TemporaryDirectory() as tmp:
            rom = Path(tmp) / "failure.gbc"
            shutil.copyfile(self.rom, rom)
            Path(str(rom) + ".ram").write_bytes(cartridge(self.p))
            other = Expedition(rom, selected=True)
            try:
                other.press("a", wait=900)
                other.press(*keys)
                other.expect("Charter failed", cause)
                other.reboot()
                other.expect("Charter failed", cause)
            finally:
                other.p.stop(save=False)

    def start(self, charter):
        open_title_menu(self.p)
        self.press("start")
        self.expect("CLASSIC", "> NEW GAME+", "Optional Frontier")
        self.capture("new-game")
        self.press("a")
        self.expect(">FRONTIER: On", charter, "Select: Charters")
        self.capture("ng-"+charter.split()[0])
        self.press("up", "left", "left", "down", "select")
        self.expect(charter)
        self.capture("charter-"+charter.split()[0])
        self.press("a")
        self.expect(">FRONTIER: On", charter)
        self.press("a")
        self.expect("UNUSED SKILL POINTS", "Frontier enabled")
        self.press("a")
        self.expect("START A NEW CAREER", charter, "BEGINNER", "Cannot be undone.")
        self.capture("replacement")
        self.press("a", wait=1200)
        self.expect(charter, "Trace signal", "Unknown signal")
        self.capture("signal-"+charter.split()[0])
        self.press("b")
        self.expect("SELECT: PORT INFO")
        self.press("select", "down")
        self.expect("Trace signal", "B: Report", "2 safe jumps")
        self.press("a", "a")
        self.expect("Signal located", "2 safe jumps")
        target = self.rows()[6]
        self.expect("A: Map")
        self.press("a", wait=150)
        self.expect("GALAXY MAP")
        self.press("a", wait=150)
        self.expect("Target: " + target)
        self.press("a", wait=450)
        for _ in range(30):
            rows = " ".join(self.rows())
            if "PORT INFO" in rows:
                break
            if "A: Accept B: Back" in rows:
                self.press("b", wait=150)  # Leave the local offer pending.
                self.expect("PORT INFO")
                break
            assert "ENCOUNTER" in rows, rows
            self.press("a" if "ALLOW INSPECTION" in rows or "> PASS" in rows else "b", wait=350)
        self.expect("PORT INFO")
        self.press("select")
        self.capture("report")
        assert bytes(self.p.memory[0, 0x9940:0x994e]) == bytes(ord(c) - 32 for c in "Down: Frontier")
        self.press("right", "start")
        self.expect("Signal located", "B: Quests", "1 safe jump")
        self.press("b", "b")
        self.expect("PORT REPORT")
        self.press("down", "a", "a", "a", "a")
        self.expect("Haven / Mission", "Rescue shuts gate")
        self.capture("haven")
        self.press("a", "a")
        self.expect("Gate severed")

    def go(self, where):
        self.timed("b", "Map")
        self.expect("/ Map")
        for _ in range(7):
            if self.rows()[9] == where:
                break
            self.press("down")
        self.expect(where, "Open / fuel covered")
        self.timed("a", "Flight")
        if where != "Home gate":
            self.expect(where + " / Mission")

    def blocked_mission(self, label, reason, capture):
        saved = cartridge(self.p)
        self.expect(label, reason, "B: Map")
        before = self.rows()
        assert "A:" not in before[-1], before
        self.capture(capture)
        for _ in range(2):
            self.press("a")
            assert self.rows() == before
            assert cartridge(self.p) == saved

    def fitted_survey(self):
        """Replay from a copy of the earned license, leaving mastery intact."""
        with TemporaryDirectory() as tmp:
            rom = Path(tmp) / "survey.gbc"
            shutil.copyfile(self.rom, rom)
            Path(str(rom) + ".ram").write_bytes(cartridge(self.p))
            other = Expedition(rom, selected=True)
            try:
                other.start("Pathfinder")
                other.press("left", "left", "a", "a")
                other.expect("Already fitted")
                other.press("b")
                other.go("Vale")
                other.press("down")
                other.expect("> Use survey array", "A: Accept")
                other.capture("fitted-array")
                other.press("a")
                other.expect("A: Confirm", "B: Cancel")
                other.press("b")
                other.expect("> Use survey array", "A: Accept")
                other.press("a", "a")
                other.expect("Cairn: find core")
                other.reboot()
                other.expect("Cairn: find core")
            finally:
                other.p.stop(save=False)

    def path(self, source):
        self.start("Pathfinder")
        # The sector map filters destinations. Its cursor rules must never
        # apply to the next captain's list of charters, even before reboot.
        self.press("right")
        self.expect("Haven / Map")
        self.p.button_press("start")
        self.p.tick(300)
        self.p.button_release("start")
        self.p.tick(300)
        open_title_menu(self.p)
        saved = bank(self.p, 2)
        self.press("start", "a", "select")
        self.expect("Pathfinder")
        self.press("down")
        self.expect("Lifeline")
        self.press("up")
        self.expect("Pathfinder")
        self.press("b", "b", "b")
        assert bank(self.p, 2) == saved
        self.reboot()
        self.expect("Gate severed", "Ember lost in 8")
        presentation(source, cartridge(self.p))
        saved = cartridge(self.p)
        self.press("left", "a", "a")
        self.expect("Haven / News", "Down: Withdraw")
        self.press("down", "a")
        self.expect("Abandon charter?", "Retry needs new run", "B: Cancel")
        self.capture("withdrawal")
        self.press("b", "a")
        self.expect("Down: Withdraw")
        self.press("left", "a")
        self.expect("License required", "B: Mission")
        assert "A:" not in self.rows()[-1]
        self.press("up", "a")
        self.expect("At Spire only")
        self.capture("blocked-repair")
        self.press("b")
        assert cartridge(self.p) == saved
        self.fail_copy(("left", "down", "a", "a"), "Withdrew")
        self.press("right", "right", "select", "a")
        self.expect("None aboard")
        self.press("select")
        self.p.button_press("down")
        self.p.tick(45)
        self.p.button_release("down")
        self.p.tick(90)
        assert self.rows()[5].strip().split()[0] not in ("Water", "Furs"), self.rows()
        for _ in range(10):
            if "Water" in self.rows()[5]:
                break
            self.press("down")
        self.press("start", "select")
        self.expect("Quantity 12 / 12", "Total 288")
        self.capture("quantity")
        self.press("b")
        assert cartridge(self.p) == saved
        self.press("start", "up", "a")
        self.expect("Aboard 2", "952 cr", "A: Buy 1")
        self.capture("market")
        self.press("right", "a", "a", "b")
        self.go("Cairn")
        self.blocked_mission("Recover gyro", "Visit Vale first", "missing-survey")
        self.press("right", "right", "right", "a", "a")
        self.expect("Water paid 240 cr", "League")
        self.capture("water-paid")
        self.press("b")
        self.go("Haven")
        self.press("right", "right", "right", "down", "a", "a", "b")
        self.go("Vale")
        self.press("right", "right", "right", "a", "a")
        self.expect("Next: Cairn")
        self.press("b", "down")
        self.blocked_mission("> Use survey array", "Need survey array", "missing-array")
        self.press("up", "a", "a")
        self.go("Cairn")
        self.press("right", "right", "right", "a", "a")
        self.expect("Scan paid 180 cr", "Sign at Haven")
        self.press("a")
        assert "A:" not in self.rows()[-1]
        self.capture("jobs")
        self.press("b", "a", "a", "up")
        self.blocked_mission("> Rig:", "Need salvage rig", "missing-rig")
        self.press("down", "a", "a")
        self.go("Spire")
        self.press("down", "a", "a")
        self.go("Dawn")
        self.press("a", "a")
        self.expect("Free Ports Accord", "Ally")
        self.capture("accord")
        self.press("a", "a")
        self.go("Spire")
        self.go("Cairn")
        self.expect("Free Ports Accord")
        self.press("left")
        self.expect("Port lost")
        self.capture("aftermath")
        self.press("b")
        self.go("Haven")
        self.go("Home gate")
        self.expect("Gate site")
        self.press("b")
        self.expect("PORT INFO")
        self.reboot()
        self.expect("PORT INFO")
        self.press("select", "down", "a", "a")
        self.expect("Haven / Mission", "Free Ports Accord")
        self.press("right")
        self.capture("sector")
        self.press("b")
        self.go("Home gate")
        self.press("b")
        self.p.button_press("start")
        self.p.tick(300)
        self.p.button_release("start")
        self.p.tick(300)
        print("PASS Pathfinder, both board jobs, permanent loss, return, continue and cold reload")

    def check_result(self, title):
        self.expect("Charter ending", title, "Score ", "Start: New Game+")
        assert graphical_footer(self.p) == "A: Rankings B: Title", self.rows()
        assert bytes(self.p.memory[1, 0x9a20:0x9a34]) == bytes([7]) * 20

    def finish(self, title):
        self.go("Dawn")
        self.press("down", "a", "a")
        self.expect(title)
        self.press("down", "a", "a", wait=260)
        self.check_result(title)
        assert "Score ld" not in self.rows()
        self.capture(title.split()[0])
        data = bank(self.p, 2)
        newest(data, stride(data))
        self.reboot()
        self.check_result(title)
        assert bank(self.p, 2) == data
        saved = cartridge(self.p)
        self.press("start")
        self.expect("> NEW GAME+", "CLASSIC")
        self.press("b")
        self.check_result(title)
        self.press("a")
        self.expect("CAREER RANKINGS")
        self.press("b")
        assert title_state(self.p) == "result"
        self.press("a", wait=900)
        self.check_result(title)
        self.press("b")
        assert title_state(self.p) == "result"
        assert cartridge(self.p) == saved
        print("PASS", title, "terminal result and cold reload", stride(data), "bytes per record")

    def life(self):
        self.start("Lifeline")
        self.go("Vale")
        self.press("right", "right", "down", "down", "a", "a", "a")
        self.expect("Aboard 3")
        self.press("b", "a", "a")
        self.expect("3 sealed for Cairn")
        self.press("right", "right", "select")
        self.expect("Food", "Cargo sealed")
        saved = cartridge(self.p)
        self.press("a", "start")
        assert cartridge(self.p) == saved
        self.capture("sealed")
        self.press("b")
        self.go("Ember")
        self.capture("evacuation")
        self.press("down")
        self.blocked_mission("> Cradle / 1 bay", "Need rescue cradle", "missing-cradle")
        self.press("up", "a", "a")
        self.expect("Cairn / Mission", "To Haven", "Land crew at Haven")
        assert "Deliver food" not in " ".join(self.rows())
        self.reboot()
        self.expect("To Haven")
        self.go("Haven")
        self.go("Cairn")
        self.press("a", "a", "a", "a")
        self.go("Spire")
        self.press("a", "a")
        self.finish("Trade Commonwealth")

    def silent(self):
        self.start("Silent Cargo")
        self.go("Vale")
        self.press("a", "a")
        self.expect("Via Ember")
        saved = cartridge(self.p)
        self.press("right", "down")
        self.expect("Charter will fail", "A: Fly B: Mission")
        self.press("a")
        self.expect("Fly anyway?", "B: Cancel")
        self.capture("seizure")
        self.press("b", "b")
        assert cartridge(self.p) == saved
        self.expect("Via Ember", "Ember lost in 7")
        self.fail_copy(("right", "down", "a", "a"), "Shipment seized")
        self.go("Ember")
        self.go("Cairn")
        self.press("a", "a", "down", "a", "a")
        self.go("Spire")
        self.press("a", "a")
        self.finish("Shadow Exchange")

    def shield(self):
        self.start("Frontier Shield")
        self.go("Vale")
        self.press("a", "a")
        self.go("Cairn")
        self.press("a", "a", "a", "a")
        self.go("Spire")
        self.press("left", "left", "up", "a", "a", "b")
        self.press("a", "a")
        self.expect("Fire volley")
        self.capture("duel")
        assert "B:" not in self.rows()[-1]
        self.press("up", "a")
        self.expect("Flee and fail?", "B: Cancel")
        self.press("b")
        self.reboot()
        self.expect("Fire volley")
        for _ in range(6):
            if any("Set policy" in x for x in self.rows()):
                break
            if any("Broadside!" in line for line in self.rows()):
                self.capture("broadside")
                self.press("down")
            self.press("a")
        self.expect("Set policy")
        self.finish("Frontier Shield")


def first_career(rom):
    p = boot(rom)
    try:
        open_title_menu(p)
        press(p, "select")
        rows = screen_lines(p)
        assert "RULE: Classic" in rows and "Allocate 20 points" in rows, rows
        assert not any("Frontier" in row for row in rows), rows
        p.screen.image.save(OUT / "first-classic.png")
        press(p, "up")
        press(p, "up")
        rows = screen_lines(p)
        assert any(">ENGINEER:" in row for row in rows), rows
        press(p, "a", 8)
        wait_port_notice(p, "L: Market  R: Galaxy", budget=1400)
        assert "Credits: 1000" in screen_lines(p), screen_lines(p)
        p.tick(1, True)
        assert "L: Market  R: Galaxy" in screen_lines(p)
        p.screen.image.save(OUT / "dock-keys.png")
        p.tick(230)
        check_port_notice(p)
        for key, label in (("left", "MARKET"), ("b", "PORT INFO"), ("right", "GALAXY MAP"),
                           ("b", "PORT INFO"), ("select", "PORT REPORT"), ("up", "Select: Combat"),
                           ("select", "COMBAT OPTIONS")):
            press(p, key, 145)
            assert label in " ".join(screen_lines(p)), screen_lines(p)
            if label=="PORT INFO":
                check_port_notice(p)
        print("PASS fresh profile starts Classic with 20 points and no selectable charter")
    finally:
        p.stop(save=False)


def first_win(rom):
    """Slot one has exactly one victory and no prior charter."""
    p = boot(rom)
    try:
        open_title_menu(p)
        before = [bank(p, i) for i in range(4)]
        for key in ("start", "a"):
            press(p, key, 100)
        rows = screen_lines(p)
        assert ">FRONTIER: On" in rows and "Pathfinder" in rows and "NG+ 21 points max" in rows, rows
        p.screen.image.save(OUT / "first-win.png")
        for key in ("select", "down", "down", "a"):
            press(p, key, 100)
        assert "Clear 1 charter" in screen_lines(p)
        p.screen.image.save(OUT / "locked.png")
        press(p, "b")
        assert screen_lines(p) == rows
        for key in ("select", "down", "a", "a", "a", "b"):
            press(p, key, 100)
        assert "Lifeline" in screen_lines(p), screen_lines(p)
        for key in ("up", "up", "right", "down", "down", "right"):
            press(p, key, 100)
        assert ">FRONTIER: Off" in screen_lines(p) and "Set Rule to Standard" in screen_lines(p)
        for key in ("up", "up", "left", "down", "down", "right"):
            press(p, key, 100)
        assert "Lifeline" in screen_lines(p)
        for key in ("b", "up", "a"):
            press(p, key, 100)
        assert "Allocate 20 points" in screen_lines(p)
        assert [bank(p, i) for i in range(4)] == before
        print("PASS first win, locked charter, canceled replacement, incompatible rules and all four banks")
    finally:
        p.stop(save=False)


def main(source, fixture):
    with TemporaryDirectory() as tmp:
        rom = Path(tmp) / "frontier.gbc"
        shutil.copyfile(source, rom)
        first_career(rom)
        shutil.copyfile(fixture, str(rom) + ".ram")
        first_win(rom)
        run = Expedition(rom)
        try:
            run.path(source)
            run.life()
            run.silent()
            run.shield()
            run.fitted_survey()
            open_title_menu(run.p)
            run.press("select", "a", "select", "up")
            run.expect("Master of four", "Cleared / replay", "Best ")
            run.capture("mastery")
            run.press("b")
            run.expect(">FRONTIER: On", "Used: 20/22", "Pathfinder")
            run.press("b", "up", "a")
            run.expect("RULE: Classic", "Used: 20/20")
            assert not any("FRONTIER" in row for row in run.rows())
            run.capture("classic-return")
            run.press("a")
            run.expect("START A NEW CAREER")
            run.press("a", wait=1400)
            run.expect("Credits: 1000", "SELECT: PORT INFO")
            run.reboot()
            run.expect("Credits: 1000", "SELECT: PORT INFO")
            print("PASS voluntary 20-point Classic after all four charters, same cartridge and slot")
            assert run.others == run.neighbors()
            for label, values in run.timings.items():
                print(label, len(values), "samples, frames", min(values), "to", max(values))
        finally:
            run.p.stop(save=False)


if __name__ == "__main__":
    main(*sys.argv[1:])
