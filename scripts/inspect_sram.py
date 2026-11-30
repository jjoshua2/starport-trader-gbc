#!/usr/bin/env python3
"""Read-only inspection of raw 32 KiB Starport Trader MBC5 SRAM readbacks.

Use the schema and record byte count from the exact candidate's SRAM BUDGET
CI line. This verifies headers, CRC, ordering and byte isolation, NOT game
semantics or physical hardware by itself. No programmer access or writes.
SPDX-License-Identifier: GPL-2.0-or-later
"""
import argparse
from binascii import crc_hqx
import hashlib
import json
from pathlib import Path

BANK = 8192
CAREERS = 4
HEADER = 14


def check_length(raw):
    if len(raw) != CAREERS * BANK:
        raise ValueError(f"expected {CAREERS * BANK} raw SRAM bytes, got {len(raw)}")


def newest_copy(sequences):
    a, b = sequences
    if a is None:
        return 2 if b is not None else None
    if b is None:
        return 1
    return 2 if 0 < (b-a) % (1 << 32) < (1 << 31) else 1


def inspect_record(record, schema, record_bytes):
    if record[:4] != b"STG1":
        return {"status": "no-magic"}
    if int.from_bytes(record[4:6], "little") != schema:
        return {"status": "schema-mismatch"}
    if HEADER + int.from_bytes(record[6:8], "little") != record_bytes:
        return {"status": "size-mismatch"}
    if crc_hqx(record[4:12]+record[HEADER:], 0xffff) != int.from_bytes(record[12:14], "little"):
        return {"status": "crc-mismatch"}
    return {"status": "valid", "sequence": int.from_bytes(record[8:12], "little")}


def inspect_dump(raw, schema, record_bytes):
    check_length(raw)
    if not 0 < schema <= 65535 or not HEADER < record_bytes <= (BANK-2)//2:
        raise ValueError("invalid candidate schema or redundant record size")
    banks = []
    for i in range(CAREERS):
        start = i * BANK
        records = [inspect_record(raw[start+j*record_bytes:start+(j+1)*record_bytes],
                                  schema, record_bytes) for j in range(2)]
        banks.append({"career": i+1, "records": records,
                      "newest_copy": newest_copy([rec.get("sequence") for rec in records])})
    selector, settings = raw[BANK-1], raw[BANK-2]
    slot, flags = selector & 3, settings & 7
    selector_valid = selector == (0xa0 | slot | ((slot ^ 3) << 2))
    settings_valid = settings == (0x80 | flags | ((flags ^ 7) << 3))
    return {"sha256": hashlib.sha256(raw).hexdigest(), "bytes": len(raw),
            "schema": schema, "record_bytes": record_bytes, "banks": banks,
            "selector": {"raw": selector, "valid": selector_valid,
                         "effective_career": slot+1 if selector_valid else 1},
            "settings": {"raw": settings, "valid": settings_valid,
                         "effective_flags": flags if settings_valid else 3}}


def compare_dumps(before, after):
    check_length(before)
    check_length(after)
    # Only two global metadata bytes live outside a player's own state.
    # Compare all other bytes, including unused SRAM, for stray writes.
    changed = []
    for i in range(CAREERS):
        start, end = i*BANK, (i+1)*BANK-(2 if i == 0 else 0)
        if before[start:end] != after[start:end]:
            changed.append(i+1)
    return {"before_sha256": hashlib.sha256(before).hexdigest(),
            "changed_careers": changed,
            "global_metadata_changed": before[BANK-2:BANK] != after[BANK-2:BANK]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dump", type=Path)
    parser.add_argument("--schema", type=int, required=True)
    parser.add_argument("--record-bytes", type=int, required=True)
    parser.add_argument("--before", type=Path, help="compare with an earlier raw dump")
    parser.add_argument("--only-career", type=int, choices=range(1, CAREERS+1),
                        help="require exactly this career changed (metadata separate); needs --before")
    parser.add_argument("--require-redundant", action="store_true",
                        help="require all eight records to have valid CRC/header")
    args = parser.parse_args()
    if args.only_career and not args.before:
        parser.error("--only-career requires --before")
    try:
        raw = args.dump.read_bytes()
        report = inspect_dump(raw, args.schema, args.record_bytes)
        ok = True
        if args.before:
            report["comparison"] = compare_dumps(args.before.read_bytes(), raw)
            if args.only_career:
                ok = report["comparison"]["changed_careers"] == [args.only_career]
        if args.require_redundant:
            ok = ok and all(rec["status"] == "valid" for bank in report["banks"] for rec in bank["records"])
        report["requested_checks_pass"] = ok
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(json.dumps(report, indent=2))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
