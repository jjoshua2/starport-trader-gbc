#!/usr/bin/env python3
"""Exercise every approved visual-preview flag in one actual ROM.

Reuse exact existing glyph, native pixel, controller, SRAM, and latency
checks. This is an integration gate, not physical or human visual approval.
"""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

import emulator_bank_font_review as bank
import emulator_font_review as font
import emulator_moon_offer_review as moon
import emulator_jarek_offer_review as jarek
from emulator_campaign_test import observed_scenes
from emulator_startup_parity import run as startup
from emulator_latency_test import FPS

ROOT = Path(__file__).resolve().parents[1]


def main(baseline, thin, combined, planner, out):
    baseline, thin, combined, planner, out = (
        Path(p).resolve() for p in (baseline, thin, combined, planner, out))
    out.mkdir(parents=True, exist_ok=True)
    # The combined ROM, not an isolated bank build, must pass all existing
    # bank heading, data, exact art pixel, SRAM and 12-frame assertions.
    bank.main((baseline, thin, combined), planner, out / "bank")

    # The port and market's top heading roles must be identical to the
    # already reviewed thin/medium preview. Compare every complete map
    # including the two intentional bank heading changes; do not ignore
    # an entire bank page merely because its heading is different.
    body = font.expected_font()
    a, errors_a, _ = font.run(thin, planner, out / "port-thin", body, True)
    b, errors_b, _ = font.run(combined, planner, out / "port-combined", body, True)
    assert a.keys() == b.keys() and not errors_a and not errors_b
    for name in a:
        if name in ("bank", "max-bank"):
            old = tuple(bytes.fromhex(row) for row in a[name])
            new = tuple(bytes.fromhex(row) for row in b[name])
            label = "".join(chr(t + 32) for t in old[0][:17]).rstrip()
            assert label.endswith(" Bank"), (name, label)
            bank.compare_maps(old, old, new, {0: label})
        else:
            assert a[name] == b[name], (name, "unintended tile or attribute changes")

    # Keep the actual wide-offer/refusal screenshot and SRAM assertions.
    # The review helpers use process-local environment and scene registry.
    os.environ.update(STORY_FONT_REVIEW="1", STORY_WIDE_REVIEW="1",
                      STORY_JAREK_REVIEW="1")
    Path("build/smoke").mkdir(parents=True, exist_ok=True)
    for label, review in (("moon", moon), ("jarek", jarek)):
        dest = out / label
        dest.mkdir(exist_ok=True)
        observed_scenes.clear()
        review.preview(combined, planner, True, dest)

    env = dict(os.environ, STORY_FONT_REVIEW="1", STORY_WIDE_REVIEW="1",
               STORY_JAREK_REVIEW="1")
    for name, args in (("emulator_flight_practice.py", [combined]),
                       ("emulator_campaign_test.py", [combined, planner])):
        subprocess.run([sys.executable, ROOT / "scripts" / name, *args],
                       env=env, check=True)

    # All-on changes only presentation; exact fresh-career payload parity
    # with the ordinary build and the existing sub-two-second startup goal.
    starts = []
    for delay in (0, 17, 59, 103):
        frames, save = startup(combined, delay)
        _, expected = startup(baseline, delay)
        assert save == expected, ("all-on fresh career differs", delay)
        assert frames / FPS < 2.0, (delay, frames)
        starts.append(frames)
    manifest = {
        "roms": {label: hashlib.sha256(path.read_bytes()).hexdigest()
                 for label, path in (("baseline", baseline), ("thin", thin),
                                     ("combined", combined))},
        "flags": ["ST_ALL_PORTS_PREVIEW", "ST_UI_FONT_PREVIEW", "ST_BANK_MEDIUM_HEADINGS",
                  "ST_STORY_MEDIUM_HEADINGS", "ST_WIDE_MOON_OFFER",
                  "ST_WIDE_JAREK_OFFER"],
        "port_screens": sorted(a), "startup_frames": starts,
        "hardware_verified": False, "visual_quality_accepted": False,
    }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print("PASS: all six visual flags coexist in one ROM; exact port/bank maps, "
          "story and quest controller checks, SRAM and startup parity", flush=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
