#!/usr/bin/env python3
"""Verify candidate ROM readback and a sequence of four independent SRAM saves.

This is an optional offline evidence collector for a tester with a cartridge
programmer. Never accesses or writes a cartridge. The output verifies supplied
bytes, not their physical origin, playable semantics, visual quality or the
complete hardware release checklist.
SPDX-License-Identifier: GPL-2.0-or-later
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

from inspect_sram import BANK, CAREERS, HEADER, inspect_dump, compare_dumps


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify_rom(package, readback):
    commit = (package / "source-commit.txt").read_text().strip()
    require(re.fullmatch(r"[0-9a-f]{40}", commit), "Invalid package source commit")
    rom = (package / "starport-trader.gbc").read_bytes()
    source = (package / "source.zip").read_bytes()
    expected = f"{sha(rom)}  starport-trader.gbc\n{sha(source)}  source.zip\n"
    require((package / "SHA256SUMS").read_text() == expected, "Package checksum mismatch")
    require(len(rom) in (256*1024,512*1024,1024*1024,2048*1024,4096*1024),
            "Unsupported candidate ROM size")
    require(rom[0x143] in (0x80, 0xc0) and rom[0x147] == 0x1b and rom[0x149] == 3,
            "Expected CGB MBC5+RAM+battery and 32 KiB SRAM")
    require(3 <= rom[0x148] <= 7 and len(rom) == (32768 << rom[0x148]),
            "ROM header/size mismatch")
    check = 0
    for value in rom[0x134:0x14d]:
        check = (check - value - 1) & 255
    require(rom[0x14d] == check, "Invalid cartridge header checksum")
    require(readback.read_bytes() == rom, "Programmed ROM readback differs from candidate")
    return {"source_commit": commit, "rom_sha256": sha(rom),
            "source_zip_sha256": sha(source), "rom_bytes": len(rom)}


def validated(raw, schema, record_bytes):
    report = inspect_dump(raw, schema, record_bytes)
    newest = []
    for bank in report["banks"]:
        career = bank["career"]
        require(all(rec["status"] == "valid" for rec in bank["records"]),
                f"Career {career}: both records must have valid headers and CRC")
        copy = bank["newest_copy"] - 1
        start = (career - 1) * BANK + copy * record_bytes
        payload = raw[start + HEADER:start + record_bytes]
        newest.append({"career": career, "sequence": bank["records"][copy]["sequence"],
                       "payload_sha256": sha(payload)})
    require(len({rec["payload_sha256"] for rec in newest}) == CAREERS,
            "Newest career payloads are not distinct (possible aliased banks or identical fixtures)")
    report["newest_payloads"] = newest
    return report


def verify_sequence(baseline, steps, cold, schema, record_bytes):
    require(len(steps) == CAREERS and sorted(c for c, _ in steps) == list(range(1, CAREERS+1)),
            "Supply exactly one change for each of careers 1–4, in capture order")
    old_raw = baseline.read_bytes()
    old = validated(old_raw, schema, record_bytes)
    initial = old
    verified_steps = []
    for career, path in steps:
        raw = path.read_bytes()
        report = validated(raw, schema, record_bytes)
        comparison = compare_dumps(old_raw, raw)
        require(comparison["changed_careers"] == [career],
                f"Career {career}: unexpected changed banks {comparison['changed_careers']}")
        before = old["newest_payloads"][career - 1]
        after = report["newest_payloads"][career - 1]
        advance = (after["sequence"] - before["sequence"]) % (1 << 32)
        require(0 < advance < (1 << 31), f"Career {career}: newest sequence did not advance")
        require(before["payload_sha256"] != after["payload_sha256"],
                f"Career {career}: no actual career payload change")
        verified_steps.append({"changed_career": career, "sequence_advance": advance,
                               "comparison": comparison, "snapshot": report})
        old_raw, old = raw, report
    raw = cold.read_bytes()
    final = validated(raw, schema, record_bytes)
    comparison = compare_dumps(old_raw, raw)
    require(not comparison["changed_careers"],
            f"Cold readback: career bytes changed {comparison['changed_careers']}")
    return {"baseline": initial, "steps": verified_steps,
            "cold_readback": final, "cold_comparison": comparison}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path, help="extracted tested ROM/source artifact")
    parser.add_argument("--rom-readback", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--step", nargs=2, action="append", required=True,
                        metavar=("CAREER", "DUMP"), help="one isolated change, in capture order")
    parser.add_argument("--cold", type=Path, required=True, help="final dump after cold boot with no changes")
    parser.add_argument("--schema", type=int, required=True, help="exact candidate SRAM BUDGET")
    parser.add_argument("--record-bytes", type=int, required=True, help="exact candidate SRAM BUDGET")
    args = parser.parse_args()
    try:
        identity = verify_rom(args.package, args.rom_readback)
        steps = [(int(career), Path(path)) for career, path in args.step]
        sequence = verify_sequence(args.baseline, steps, args.cold, args.schema, args.record_bytes)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(json.dumps({
        "scope": "supplied ROM/SRAM byte evidence only; tester must establish physical origin and finish checklist",
        "readback_checks_pass": True,
        "hardware_verified": False,
        **identity, **sequence,
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
