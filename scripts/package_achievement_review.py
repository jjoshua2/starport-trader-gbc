#!/usr/bin/env python3
"""Publish only the tested, full-game achievement review cartridge and GPL source.

This is not a v1 release, a seeded fixture, or proof of physical acceptance.
SPDX-License-Identifier: GPL-2.0-or-later
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from inspect_sram import BANK, HEADER, inspect_dump
from verify_release_package import GAME_ROM, git, require, verify

REQUIRED = {
    "st_front_begin", "st_front_act", "st_front_draw", "st_ach_live_browse", "st_ach_live_create_mode", "st_draw_challenge_brief",
    "st_draw_explore", "st_sram_save_achievement_profile",
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def check_profile(rom, tested_sha, config, noi):
    require(sha(rom) == tested_sha, "ROM changed since the native tests started")
    require(len(rom) == 4 * 1024 * 1024 and rom[0x148] == 7,
            "Achievement review requires the full 4 MiB cartridge")
    flags = set(config.splitlines())
    require({"-DST_ACHIEVEMENT_REVIEW", "-DST_ACHIEVEMENT_SAVE_LAB",
             "-DST_ALWAYS_DOUBLE_SPEED", "-Wm-yo256"} <= flags
            and "-DST_FORCE_NORMAL_SPEED" not in flags,
            "Expected the production-clock achievement review build configuration")
    symbols = {}
    for name, addr in re.findall(r"^DEF _([A-Za-z0-9_]+) (0x[0-9A-Fa-f]+)$", noi, re.M):
        if name in REQUIRED:
            require(name not in symbols, f"Duplicate review symbol: {name}")
            value = int(addr, 16)
            bank, offset = value >> 16, value & 0xffff
            require(1 <= bank < 256 and 0x4000 <= offset < 0x8000,
                    f"Review symbol outside a banked ROM section: {name}")
            symbols[name] = {"bank": bank, "address": offset}
    require(symbols.keys() == REQUIRED, "Full achievement review symbols missing")
    return symbols


def save_budget(raw, expected_schema):
    # The real native integrated test saves through the cartridge controller.
    # Only report metadata and CRC validity; never package the SRAM itself.
    require(len(raw) == 4 * BANK and raw[:4] == b"STG1", "Expected real saved career")
    schema = int.from_bytes(raw[4:6], "little")
    require(schema == expected_schema and schema >= 0xaa00, "Unexpected review save schema")
    stride = HEADER + int.from_bytes(raw[6:8], "little")
    report = inspect_dump(raw, schema, stride)
    require(all(r["status"] == "valid" for r in report["banks"][0]["records"]),
            "Controller test did not leave two CRC-valid records in slot 1")
    require(2 * stride <= BANK - 3, "Save records overlap the training/metadata bytes")
    return {"schema": schema, "record_bytes": stride, "sram_bytes": 4 * BANK,
            "bank_bytes": BANK, "copies_per_career": 2,
            "unallocated_bytes_per_bank_excluding_three_reserved": BANK - 3 - 2 * stride}


def capture_hashes(captures):
    # Only native controller runs belong here. The core fixture has no gallery.
    required = {"mastery.png", "sector.png", "accord.png", "broadside.png", "integrated-menu.png", "integrated-trade-unlock.png", "legacy-contract-offer.png",
                "legacy-contract-paid.png", "legacy-lifetime.png", "ng-challenge-ranking.png",
                "ng-impossible-plus-ranking.png", "ng-result-restored.png"}
    hashes = {p.name: sha(p.read_bytes()) for p in sorted(captures.glob("*.png"))}
    require(required <= hashes.keys(), f"Missing native review captures: {sorted(required - hashes.keys())}")
    return hashes


def package(rom, tested_sha, ram, output, captures, commit="HEAD"):
    # Do not overwrite a previous package on failure or accidentally publish
    # a stale package. Create and verify in a sibling temporary directory.
    require(not output.exists(), "Output already exists; use a fresh package directory")
    source_commit = git("rev-parse", "--verify", commit + "^{commit}").decode().strip()
    source_header = git("show", source_commit + ":src/save_codec.h").decode()
    versions = re.findall(r"^#define ST_SAVE_VERSION (0x[0-9a-fA-F]+)u\b", source_header, re.M)
    require(len(versions) == 1, "Cannot identify the review schema in tracked source")
    budget = save_budget(ram.read_bytes(), int(versions[0], 16))
    config = Path(str(rom) + ".build-config").read_text()
    data = rom.read_bytes()
    symbols = check_profile(data, tested_sha, config, rom.with_suffix(".noi").read_text())
    require((sum(data) - data[0x14e] - data[0x14f]) % 65536 == int.from_bytes(data[0x14e:0x150], "big"),
            "Invalid cartridge global checksum")
    script_dir = Path(__file__).resolve().parent
    subprocess.run(["python3", str(script_dir / "validate_gbc_header.py"), str(rom)], check=True)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".achievement-review-", dir=output.parent) as tmp:
        stage = Path(tmp) / "package"
        stage.mkdir()
        shutil.copyfile(rom, stage / GAME_ROM)
        subprocess.run(["git", "archive", "--format=zip", "--prefix=starport-trader-source/",
                        "--output=" + str(stage / "source.zip"), source_commit], check=True)
        (stage / "LICENSE").write_bytes(git("show", source_commit + ":LICENSE"))
        (stage / "source-commit.txt").write_text(source_commit + "\n")
        (stage / "SHA256SUMS").write_text("".join(
            f"{sha((stage / name).read_bytes())}  {name}\n"
            for name in (GAME_ROM, "source.zip")))
        (stage / "STATUS.txt").write_text(
            "Starport Trader pre-v1. Start in Classic. After winning a moon, choose New Game+ and switch Frontier on or off.\n"
            "Native integrated controller tests passed on this ROM at production CGB double speed.\n"
            "Physical Chromatic testing, visual approval and balance acceptance remain pending.\n"
            "Use a new emulator save or backed-up disposable compatible cartridge.\n"
            f"Save schema {budget['schema']:#06x} is incompatible with ordinary preview saves.\n"
            "No fixture SRAM is included. Do not replace or reuse an existing save.\n"
            "Rebuild from source with GBDK 4.6.0: make CLOCK_POLICY=double "
            "ROM=build/starport-trader-preview.gbc\n")
        (stage / "review-build.json").write_text(json.dumps({
            "source_commit": source_commit, "rom_sha256": tested_sha,
            "clock_policy": "double", "profile": "unified", "hardware_verified": False,
            "capture_sha256": capture_hashes(captures),
            "visual_quality_accepted": False, "review_symbols": symbols, "save_budget": budget,
        }, indent=2) + "\n")
        subprocess.run(["python3", str(script_dir / "report_rom_banks.py"),
                        str(rom.with_suffix(".map")), str(rom), "--commit", source_commit,
                        "--output", str(stage / "rom-bank-budget.json")], check=True)
        rows = json.loads((stage / "rom-bank-budget.json").read_text())["banks"]
        for name, symbol in symbols.items():
            require(symbol["address"] < 0x4000 + rows[symbol["bank"]]["code_bytes"],
                    f"Review symbol outside linked code: {name}")
        verify(stage, rom, source_commit, GAME_ROM)
        stage.rename(output)
    print(f"PASS: exact native review cartridge package; schema {budget['schema']:#06x}, "
          f"record {budget['record_bytes']} B, no SRAM distributed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--tested-sha", required=True)
    parser.add_argument("--ram", type=Path, required=True, help="private native-controller test save, metadata only")
    parser.add_argument("--captures", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    package(args.rom, args.tested_sha, args.ram, args.output, args.captures)


if __name__ == "__main__":
    main()
