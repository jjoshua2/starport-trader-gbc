#!/usr/bin/env python3
"""Profile actual normal-speed chart stages with emulator-only ROM hooks."""
# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys

from emulator_defeat_test import boot, press, screen_lines, HUB_FOOTERS
from emulator_interrupted_save import cartridge
from profile_startup import symbols

CLOCK = 4194304
STAGES = (
    ("st_draw_local_chart", "header/setup"),
    ("st_map_reachable_set", "reachability, projection, labels, ring"),
    ("set_bkg_data", "strip raster and VRAM publication"),
    ("st_local_markers_draw", "sprite markers"),
    ("st_move_local_target", "selected destination footer"),
    ("st_ui_color_row", None),
)


class ChartProfile:
    def __init__(self, p, names):
        self.p = p
        self.times = []
        self.footer_rows = 0
        self.error = None
        for name, _ in STAGES:
            bank, addr = names[name]
            assert (bank == 0 and addr < 0x4000) or (bank > 0 and 0x4000 <= addr < 0x8000)
            p.hook_register(bank, addr, self.record, name)
        # Either the old live scan or the compact sealed-context lookup
        # starts the geometry/cache-validation phase. On a cold miss the
        # later range hook is ignored, so this remains a complete stage.
        if "st_local_cache_match_context" in names:
            bank,addr=names["st_local_cache_match_context"]
            p.hook_register(bank,addr,self.record,"st_map_reachable_set")
        if "st_local_markers_restore" in names:
            bank,addr=names["st_local_markers_restore"]
            p.hook_register(bank,addr,self.record,"st_local_markers_draw")

    def record(self, name):
        # GBDK publishes several tiles and colors before/after the desired
        # boundaries. Only the first pattern upload after reachability is
        # the start of the raster phase (blank/rail tile publication).
        if self.error is not None or len(self.times) == len(STAGES):
            return
        try:
            expected = STAGES[len(self.times)][0]
            if name != expected:
                return
            assert not self.p.memory[0xff4d] & 0x80, "profile left normal speed"
            if name == "st_ui_color_row":
                self.footer_rows += 1
                if self.footer_rows != 3:
                    return
            self.times.append(self.p._cycles())
        except Exception as error:
            self.error = error

    def report(self, label):
        if self.error is not None:
            raise RuntimeError("Chart profile hook failed") from self.error
        assert len(self.times) == len(STAGES), (label, self.times)
        elapsed = [b-a for a,b in zip(self.times,self.times[1:])]
        assert all(c > 0 for c in elapsed), elapsed
        total = sum(elapsed)
        print(f"LOCAL_PROFILE {label}: {total/CLOCK*1000:.2f}ms (renderer entry to final footer palette call)")
        for (_, stage), cycles in zip(STAGES, elapsed):
            print(f"  {stage:39s} {cycles/CLOCK*1000:8.2f} ms {cycles/total*100:5.1f}%")


def run(rom, names, initial, fixture, target, warm=False):
    with TemporaryDirectory(prefix="starport-chart-profile-") as tmp:
        local = Path(tmp)/"chart.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(initial)
        p = boot(local)
        try:
            press(p,"a",settle=1200)
            before = cartridge(p)
            if target:
                press(p,"select");press(p,"right");press(p,"select")
                assert "TRACK DESTINATION" in screen_lines(p)
                for _ in range(9):
                    if "> "+target in screen_lines(p):break
                    press(p,"down")
                else:raise AssertionError(screen_lines(p))
                press(p,"a");press(p,"b");press(p,"b")
            assert screen_lines(p)[17] in HUB_FOOTERS
            if warm:
                press(p,"b",settle=100)
                assert p.memory[0xff40] & 2, "warm-up failed"
                press(p,"b",settle=100)
                assert screen_lines(p)[17] in HUB_FOOTERS
            profile = ChartProfile(p,names)
            press(p,"b",settle=100)
            assert p.memory[0xff40] & 2, "expected local chart sprites"
            assert cartridge(p) == before
            profile.report(f"{rom.stem} {fixture} {'warm' if warm else 'cold'}")
        finally:p.stop(save=False)


def main():
    candidate, reference, planner = map(Path,sys.argv[1:4])
    for fixture, target in (("--local-trade-chart",None),
                            ("--quest-navigator","Daled"),
                            ("--equipment-overview",None)):
        initial = subprocess.check_output([planner.resolve(),fixture])
        for rom in (reference,candidate):
            names = symbols(rom.with_suffix(".noi"))
            missing = {name for name,_ in STAGES}-names.keys()
            assert not missing, (rom,missing)
            run(rom,names,initial,fixture,target, "--warm" in sys.argv)
    print("PASS: all six chart stage profiles; no ROM instrumentation or SRAM writes")


if __name__ == "__main__":main()
