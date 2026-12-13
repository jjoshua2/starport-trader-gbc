#!/usr/bin/env python3
"""Compare complete showroom renders against settled baseline display states."""
import argparse
import json
from pathlib import Path
import statistics

from emulator_clock_policy import assert_speed
from emulator_interrupted_save import cartridge
from emulator_showroom_response import FIXTURES, HULLS, SETTLE, display, showroom, slow


def actions():
    for panel in ("showroom", "compare"):
        if panel == "compare":
            yield "compare", "select"
        for key in ("down", "up"):
            for step in range(HULLS):
                yield f"{panel}-{key}-{step + 1}", key
    yield "review-next-hull", "down"
    yield "open-review", "a"
    yield "cancel-review", "b"
    yield "showroom", "select"
    yield "return-yard", "b"


def exercise(rom, planner, fixture, reduced, expected=None):
    result = []
    with showroom(rom, planner, fixture, reduced) as (p, _, saved, _, _):
        for index, (label, key) in enumerate(actions()):
            if expected is None:
                slow(p, key)
                result.append(display(p))
                continue
            p.button_press(key)
            for frame in range(1, 81):
                p.tick(1)
                if frame == 4:
                    p.button_release(key)
                if display(p) == expected[index]:
                    break
            else:
                raise AssertionError((fixture, reduced, label, "no complete matching display"))
            p.button_release(key)
            p.tick(SETTLE)
            assert display(p) == expected[index], (label, "display changed after completion")
            assert_speed(p)
            result.append({"action": label, "frames": frame})
        assert cartridge(p) == saved, "Read-only showroom navigation changed SRAM"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("candidate", "baseline", "planner"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/showroom-latency.json"))
    args = parser.parse_args()
    rows = []
    for fixture in FIXTURES:
        for reduced in (False, True):
            expected = exercise(args.baseline, args.planner, fixture, reduced)
            before = exercise(args.baseline, args.planner, fixture, reduced, expected)
            after = exercise(args.candidate, args.planner, fixture, reduced, expected)
            for old, new in zip(before, after):
                assert old["action"] == new["action"]
                rows.append({"fixture": fixture, "reduced": reduced, "action": old["action"],
                             "before": old["frames"], "after": new["frames"]})
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(rows, indent=2) + "\n")
    turns = [row for row in rows if "-down-" in row["action"] or "-up-" in row["action"]]
    print(f"SHOWROOM: {len(turns)} complete hull changes: "
          f"{statistics.mean(row['before'] for row in turns):.2f}f -> "
          f"{statistics.mean(row['after'] for row in turns):.2f}f")
    assert all(row["after"] <= row["before"] + 1 for row in rows), rows
    assert sum(row["after"] for row in turns) < sum(row["before"] for row in turns), rows
    print(f"PASS: {len(rows)} exact full-map/native-pixel comparisons, review/cancel and unchanged SRAM")


if __name__ == "__main__":
    main()
