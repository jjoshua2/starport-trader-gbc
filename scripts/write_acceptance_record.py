#!/usr/bin/env python3
"""Write a candidate-bound record after every required CI job passed."""
# SPDX-License-Identifier: GPL-2.0-or-later
import hashlib
import json
from pathlib import Path
import sys

from package_achievement_review import capture_hashes, check_profile
from verify_release_package import GAME_ROM, require
from verify_visual_evidence import verify_bank_report


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def review_identity(package, evidence, commit):
    from PIL import Image

    rom = package / GAME_ROM
    build = json.loads((package / "review-build.json").read_text())
    require((package / "source-commit.txt").read_text().strip() == commit
            and build["source_commit"] == commit and build["rom_sha256"] == digest(rom),
            "Review cartridge or source commit mismatch")
    require(build["profile"] == "unified" and build["clock_policy"] == "double"
            and build["hardware_verified"] is False and build["visual_quality_accepted"] is False,
            "Expected production-clock software review")
    stem = "starport-trader-preview"
    symbols = check_profile(rom.read_bytes(), build["rom_sha256"],
                            (evidence / (stem + ".gbc.build-config")).read_text(),
                            (evidence / (stem + ".noi")).read_text())
    require(symbols == build["review_symbols"], "Review symbols mismatch")
    verify_bank_report(json.loads((package / "rom-bank-budget.json").read_text()),
                       (evidence / (stem + ".map")).read_text(), commit,
                       build["rom_sha256"], rom.stat().st_size)
    captures = evidence / "achievement-ui"
    hashes = capture_hashes(captures)
    require(hashes == build["capture_sha256"], "Review capture inventory or digest mismatch")
    for name in hashes:
        with Image.open(captures / name) as image:
            require(image.format == "PNG" and image.size == (160, 144), f"Invalid native capture: {name}")
            image.load()
    return {"rom_sha256": build["rom_sha256"], "source_zip_sha256": digest(package / "source.zip"),
            "native_screenshots": len(hashes), "review_build_sha256": digest(package / "review-build.json"),
            "save_budget": build["save_budget"]}


def record(package, atlas, output, commit, run_url, evidence):
    game = review_identity(package, evidence, commit)
    rom, source = game["rom_sha256"], game["source_zip_sha256"]
    require(rom == digest(package / GAME_ROM) and source == digest(package / "source.zip"),
            "Tested cartridge or source mismatch")
    manifest = json.loads((atlas / "manifest.json").read_text())
    reference = json.loads((atlas / "verified-evidence.json").read_text())
    require(manifest["source_commit"] == reference["source_commit"] == commit
            and manifest["rom_sha256"] == reference["rom_sha256"]
            and reference["manifest_sha256"] == digest(atlas / "manifest.json")
            and len(manifest["screens"]) == reference["verified_native_captures"] > 0,
            "Classic regression atlas mismatch")
    data = {
        **game,
        "profile": "unified",
        "classic_reference": reference,
        "scope": "software only; no physical or visual-quality acceptance",
        "source_commit": commit,
        "rom_sha256": rom,
        "source_zip_sha256": source,
        "workflow_run": run_url,
        "passed_workflows": ["build", "bank", "encounter", "score", "stress",
                             "generation", "coverage", "startup", "achievements"],
        "hardware_verified": False,
        "visual_quality_accepted": False,
    }
    output.mkdir(parents=True, exist_ok=True)
    (output / "software-acceptance.json").write_text(json.dumps(data, indent=2)+"\n")
    (output / "software-acceptance.md").write_text(
        "# V1 software acceptance — PASS\n\n"
        f"Source commit: `{commit}`\n\nROM SHA-256: `{rom}`\n\n"
        f"Source ZIP SHA-256: `{source}`\n\n"
        f"[CI run and artifacts]({run_url})\n\n"
        f"One cartridge includes Classic, NG+ and Frontier. The controller tests captured "
        f"{game['native_screenshots']} native screens. The separate regression atlas "
        f"contains {len(manifest['screens'])} Classic reference captures.\n\n"
        "**Physical cartridge testing and visual-quality approval remain separate gates.** "
        "This record does not authorize a tag, ABI freeze, or public release.\n")
    print(f"PASS: software-only acceptance evidence for {commit} / {rom}")


if __name__ == "__main__":
    package, atlas, output = map(Path, sys.argv[1:4])
    record(package, atlas, output, *sys.argv[4:6], Path(sys.argv[6]))
