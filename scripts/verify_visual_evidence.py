#!/usr/bin/env python3
"""Verify the candidate's complete native capture inventory and atlas pixels."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
import json
from pathlib import Path
import re

from report_rom_banks import bank_budget, BANK_SIZE

# Stable screenshot names, chosen from real controller regressions. These
# are minimum evidence, not a claim that every possible screen was seen.
# The per-screen fixture tests establish the contents, this gate establishes
# their presence, native dimensions, exact bytes and atlas placement.
REQUIRED = {
    "title and identity": ["01-title.png", "01b-commander-setup.png",
        "release-captain-picker.png", "release-custom-name.png",
        "layout-four-full-slots.png", "career-dossier.png",
        "commander-unspent-points.png"],
    "port and service": ["03-arrival.png", "05-hub.png", "port-report.png",
        "release-manual-service.png", "service-tip-fuel.png", "service-tip-repair.png"],
    "market": ["market-commodity-icons.png", "market-sell-color.png",
        "market-dark-buy-quantity.png", "market-crop-failure.png",
        "release-market-reserved.png", "release-market-stock.png",
        "release-market-unquoted.png", "release-market-empty.png",
        "sale-profit-color.png", "sale-loss-color.png", "layout-full-cargo.png"],
    "navigator": ["navigator-route-instrument.png", "navigator-tech-eight-colors.png",
        "navigator-quest-colors.png", "09-warp-confirmation.png",
        "navigator-local-tracked.png", "navigator-local-clear.png",
        "navigator-local-objective.png", "navigator-local-long-range.png",
        "navigator-local-trading.png", "navigator-local-trading-next.png",
        "navigator-local-selected-quest.png", "navigator-local-out-of-range-quest.png",
        "navigator-local-edge-quest.png",
        "destination-average-prices.png"],
    "bank and coverage": ["bank-color.png", "bank-debt-block-guidance.png",
        "release-bank-borrow.png", "release-bank-repay.png", "coverage-pod-guidance.png",
        "ship-coverage.png"],
    "shipyard and equipment": ["05b-shipyard.png", "shipyard-full-cargo.png",
                             "shipyard-crew.png", "05c-ships.png",
        "05dd-confirm-ship.png", "installed-equipment.png",
        "equipment-buy-comparison.png", "equipment-sell-quote.png",
        "installed-equipment-starting.png", "installed-equipment-low-charge.png",
        "ship-quote-tribbles.png", "ship-quote-debt.png"],
    "campaign and personnel": ["port-newspaper-purchase.png", "port-newspaper.png",
        "campaign-quest-page-1.png", "campaign-quest-page-2.png",
        "campaign-quest-route-cues.png", "campaign-quest-here.png", "campaign-quest-wormhole.png",
        "campaign-moon-offer.png", "campaign-jarek.png", "campaign-reactor.png",
        "mercenary-hire.png", "mercenary-empty-berth.png", "mercenary-dismiss.png"],
    "help and settings": ["release-credits.png", "flight-options.png",
        "flight-options-enabled.png", "combat-options.png",
        "guide-1.png", "guide-2.png", "guide-3.png", "guide-4.png", "guide-5.png",
        "academy-01-port.png", "academy-09-done.png"],
    "combat and recovery": ["combat-asymmetric-staging.png", "combat-gauges.png",
        "combat-shield-only-motion.png", "combat-shield-only-static.png",
        "combat-heavy-revealed-impact.png", "combat-low-hull-color.png",
        "14-combat-resume.png", "escape-pod-rescue.png"],
    "persistent dock landscapes": ["dock-tech-0.png", "dock-tech-1.png", "dock-tech-2.png", "dock-tech-3.png", "dock-tech-4.png", "dock-tech-5.png", "dock-tech-6.png", "dock-tech-7.png"],
    "native planetary approaches": ["arrival-tech-0-accent-0.png", "arrival-tech-1-accent-2.png",
        "arrival-tech-2-accent-0.png", "arrival-tech-3-accent-3.png",
        "arrival-tech-4-accent-1.png", "arrival-tech-5-accent-4.png",
        "arrival-tech-6-accent-3.png", "arrival-tech-7-accent-4.png",
        "arrival-tech-4-accent-3.png"],
    "wide automatic combat": ["combat-attack-motion.png", "combat-flee-motion.png",
        "combat-wide-aura-shield-only.png", "combat-wide-aura-shield-only-static.png",
        "combat-wide-shield-weak.png", "combat-wide-volley-crossing.png",
        "combat-wide-enemy-absorption.png", "combat-wide-enemy-absorption-static.png"],
    "distinct disclosed quest scenes": ["event-ambassador-jarek.png",
        "event-jonathan-wild.png", "event-morgans-reactor.png",
        "event-gemulon-rescued.png", "event-space-monster.png",
        "event-dragonfly-sighting.png", "event-scarab-destroyed.png",
        "event-dangerous-experiment.png", "event-merchant-prince.png",
        "event-sealed-cargo.png", "event-alien-invasion.png", "campaign-moon-offer.png"],
    "endings and rankings": ["career-full-retirement.png", "defeat-ending.png",
        "career-full-moon-ending.png", "rankings-full-width-color.png"],
}

HEX = re.compile(r"[0-9a-f]{64}")
PNG = re.compile(r"[A-Za-z0-9_-]+\.png")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_manifest(m, commit, rom_hash, required=REQUIRED):
    if (m.get("source_commit") != commit or m.get("rom_sha256") != rom_hash
            or m.get("native_size") != [160, 144] or m.get("scales") != [1, 3]):
        raise ValueError("Wrong atlas candidate or native geometry")
    if m.get("excluded") != []:
        raise ValueError("Excluded or unreported non-native captures")
    entries = m.get("screens", [])
    if not entries:
        raise ValueError("Empty screenshot inventory")
    seen = set()
    for i, entry in enumerate(entries):
        name = entry.get("file", "")
        if (not PNG.fullmatch(name) or name in seen
                or not HEX.fullmatch(entry.get("sha256", ""))
                or entry.get("page") != i // 12 + 1 or entry.get("cell") != i % 12 + 1):
            raise ValueError(f"Invalid or repeated capture entry {entry}")
        seen.add(name)
    if [entry["file"] for entry in entries] != sorted(seen):
        raise ValueError("Capture inventory is not in canonical filename order")
    for group, names in required.items():
        missing = set(names) - seen
        if missing:
            raise ValueError(f"Missing {group} evidence: {sorted(missing)}")
    return entries


def verify_bank_report(report, map_text, commit, rom_hash, rom_size):
    if rom_size % BANK_SIZE or rom_size // BANK_SIZE not in (16, 32, 64, 128, 256):
        raise ValueError("Unsupported candidate ROM length")
    bank_count = rom_size // BANK_SIZE
    if (report.get("source_commit") != commit or report.get("rom_sha256") != rom_hash
            or report.get("bank_size") != BANK_SIZE
            or report.get("banks") != bank_budget(map_text, bank_count)):
        raise ValueError("Bank report does not match candidate and linker map")


def verify(rom, atlas, captures, linker, commit, output, reference_identity=None):
    # Keep the manifest and bank validation importable by standard-library
    # host tests. Actual pixel verification uses the pinned Pillow runtime.
    from PIL import Image
    if reference_identity is None:
        rom_hash, rom_size = digest(rom), rom.stat().st_size
    else:
        # Recheck the diagnostic atlas against the fingerprint already
        # obtained from the local ROM. Only the game is distributed.
        prior = json.loads(reference_identity.read_text())
        rom_hash, rom_size = prior["rom_sha256"], prior["rom_bytes"]
        if prior["source_commit"] != commit or not HEX.fullmatch(rom_hash):
            raise ValueError("Wrong Classic reference identity")
    manifest_path = atlas / "manifest.json"
    entries = verify_manifest(json.loads(manifest_path.read_text()), commit, rom_hash)
    actual = {p.name for p in captures.glob("*.png")}
    if actual != {e["file"] for e in entries}:
        raise ValueError("Raw screenshot set differs from manifest")
    report_path = linker / "rom-bank-budget.json"
    report = json.loads(report_path.read_text())
    verify_bank_report(report, (linker / "starport-trader-preview.map").read_text(),
                       commit, rom_hash, rom_size)
    pages = (len(entries) + 11) // 12
    expected_sheets = {f"atlas-{scale}x-{page:02d}.png"
                       for scale in (1, 3) for page in range(1, pages + 1)}
    if {p.name for p in atlas.glob("atlas-*.png")} != expected_sheets:
        raise ValueError("Missing or unexpected atlas pages")
    for scale in (1, 3):
        sw, sh = 160 * scale, 144 * scale
        cw, ch = sw + 24, sh + 76
        for page in range(1, pages + 1):
            sheet_name = f"atlas-{scale}x-{page:02d}.png"
            with Image.open(atlas / sheet_name) as sheet_source:
                sheet = sheet_source.convert("RGB")
            if sheet.size != (4 * cw, 48 + 3 * ch):
                raise ValueError(f"Invalid atlas geometry: {sheet_name}")
            for cell, entry in enumerate(entries[(page-1)*12:page*12]):
                path = captures / entry["file"]
                if digest(path) != entry["sha256"]:
                    raise ValueError(f"Capture hash mismatch: {path.name}")
                with Image.open(path) as raw:
                    if raw.size != (160, 144):
                        raise ValueError(f"Non-native capture: {path.name}")
                    expected = raw.convert("RGB").resize((sw, sh), Image.Resampling.NEAREST)
                x, y = cell % 4 * cw + 12, 48 + cell // 4 * ch + 12
                if sheet.crop((x, y, x + sw, y + sh)).tobytes() != expected.tobytes():
                    raise ValueError(f"Atlas pixels differ: {sheet_name}, {path.name}")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps({
        "source_commit": commit,
        "rom_sha256": rom_hash,
        "rom_bytes": rom_size,
        "manifest_sha256": digest(manifest_path),
        "bank_budget_sha256": digest(report_path),
        "required_capture_groups": REQUIRED,
        "required_captures": len({name for names in REQUIRED.values() for name in names}),
        "verified_native_captures": len(entries),
        "verified_atlas_pages": pages * 2,
        "fixed_rom_tail_bytes": report["banks"][0]["free_tail_bytes"],
        "visual_quality_accepted": False,
        "hardware_verified": False,
    }, indent=2) + "\n")
    print(f"PASS: {len(entries)} raw native captures and every 1x/3x atlas cell match; "
          f"{len(REQUIRED)} required groups and exact linker budget verified")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    identity = p.add_mutually_exclusive_group(required=True)
    identity.add_argument("--rom", type=Path)
    identity.add_argument("--reference-identity", type=Path)
    p.add_argument("--atlas", type=Path, required=True)
    p.add_argument("--captures", type=Path, required=True)
    p.add_argument("--linker", type=Path, required=True)
    p.add_argument("--commit", required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    verify(args.rom, args.atlas, args.captures, args.linker, args.commit, args.output, args.reference_identity)
