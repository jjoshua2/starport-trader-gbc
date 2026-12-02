#!/usr/bin/env python3
"""Exercise every integrated planetary scene in the actual default ROM."""
from pathlib import Path
import hashlib
import json
import os
import sys

from emulator_campaign_test import observed_scenes
from emulator_defeat_test import QUEST_SCENES
from emulator_quest_offers_review import configure, preview, REVIEWS
import emulator_moon_offer_review as moon
import emulator_jarek_offer_review as jarek
import emulator_experiment_offer_review as experiment
from verify_quest_bank import verify

def main(rom, planner, out):
    rom, planner, out = (Path(p).resolve() for p in (rom, planner, out))
    out.mkdir(parents=True, exist_ok=True)
    # No feature toggles to the ROM. These are expected presentation modes
    # for the normal cartridge, verified against actual maps and glyph bytes.
    # Isolate extra captures from the standard release atlas.
    os.chdir(out)
    Path("build/smoke").mkdir(parents=True, exist_ok=True)
    for bank in (38, 46, 55, 56, 57, 58, 61, 62):
        verify(rom, rom.with_suffix(".map"), bank)
    configure(10, True)
    for label, review in (("moon", moon), ("jarek", jarek), ("experiment", experiment)):
        dest = out / label
        dest.mkdir(exist_ok=True)
        observed_scenes.clear()
        review.preview(rom, planner, True, dest)
    cases = [scene for scene in QUEST_SCENES.values()
             if scene["review"] in REVIEWS.values()]
    assert len(cases) == 32 and len(QUEST_SCENES) == 34
    dest = out / "catalog"
    dest.mkdir(exist_ok=True)
    committed = preview(rom, planner, True, dest, cases, 10)
    assert "moon-claim" in committed
    manifest = {
        "rom_sha256": hashlib.sha256(rom.read_bytes()).hexdigest(),
        "scene_count": len(cases) + 3,
        "scenes": ["moon", "jarek", "experiment"] + [s["id"] for s in cases],
        "committed_fixtures": sorted(committed),
        "hardware_verified": False,
    }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print("PASS: all 35 planetary scenes on the ordinary production ROM; "
          "native art, controller timing, dialogue, cancellations/refusals and committed outcomes")

if __name__ == "__main__":
    main(*sys.argv[1:])
