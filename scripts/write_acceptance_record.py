#!/usr/bin/env python3
"""Write a candidate-bound record after every required CI job passed."""
# SPDX-License-Identifier: GPL-2.0-or-later
import hashlib
import json
from pathlib import Path
import sys


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def record(package, atlas, output, commit, run_url):
    if (package / "source-commit.txt").read_text().strip() != commit:
        raise ValueError("Package commit mismatch")
    rom = digest(package / "starport-trader.gbc")
    source = digest(package / "source.zip")
    manifest = json.loads((atlas / "manifest.json").read_text())
    if manifest["source_commit"] != commit or manifest["rom_sha256"] != rom:
        raise ValueError("Visual evidence does not match the tested ROM")
    if not manifest["screens"]:
        raise ValueError("Empty visual evidence")
    data = {
        "scope": "software only; no physical or visual-quality acceptance",
        "source_commit": commit,
        "rom_sha256": rom,
        "source_zip_sha256": source,
        "workflow_run": run_url,
        "passed_workflows": ["build", "bank", "encounter", "score", "stress",
                             "generation", "coverage", "startup"],
        "native_screenshots": len(manifest["screens"]),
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
        "All eight required workflows passed at this commit. "
        f"The visual atlas contains {len(manifest['screens'])} native emulator captures.\n\n"
        "**Physical cartridge testing and visual-quality approval remain separate gates.** "
        "This record does not authorize a tag, ABI freeze, or public release.\n")
    print(f"PASS: software-only acceptance evidence for {commit} / {rom}")


if __name__ == "__main__":
    package, atlas, output = map(Path, sys.argv[1:4])
    record(package, atlas, output, *sys.argv[4:6])
