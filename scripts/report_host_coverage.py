#!/usr/bin/env python3
"""Measure actual production C line, branch-outcome and function coverage.

Run from the repository root after building/running with GCC --coverage.
Only native src/*.c translation units are counted, not tests, headers,
or SDCC-only/UI code that has not been compiled into the host executables.
"""
import argparse
import gzip
import json
from pathlib import Path
import subprocess

ROOT = Path.cwd()


def pct(hit, total):
    return f"{100 * hit / total:.2f}%" if total else "n/a"


def ranges(numbers):
    groups = []
    for n in sorted(set(numbers)):
        if groups and n == groups[-1][-1] + 1:
            groups[-1].append(n)
        else:
            groups.append([n])
    return ", ".join(str(g[0]) if len(g) == 1 else f"{g[0]}-{g[-1]}" for g in groups)


def collect(objdir, out):
    notes = sorted(objdir.glob("*.gcno"))
    if not notes:
        raise SystemExit(f"No production .gcno files in {objdir}; build with --coverage")
    out.mkdir(parents=True, exist_ok=True)
    result = {}
    for note in notes:
        # A table-only C unit legitimately emits .gcno but no .gcda;
        # reject missing counters for every unit with executable code.
        archive = ROOT / f"{note.stem}.gcov.json.gz"
        archive.unlink(missing_ok=True)
        subprocess.run(["gcov", "-j", "-b", "-c", str(note)], check=True,
                       stdout=subprocess.DEVNULL)
        if not archive.is_file():
            raise SystemExit(f"gcov did not create {archive.name}")
        with gzip.open(archive, "rt", encoding="utf-8") as stream:
            doc = json.load(stream)
        archive.replace(out / archive.name)
        if not doc["files"]:
            print(f"NO EXECUTABLE CODE: src/{note.stem}.c")
            continue
        if not note.with_suffix(".gcda").is_file():
            raise SystemExit(f"Missing execution counters for {note}")
        expected = f"src/{note.stem}.c"
        found = False
        for source in doc["files"]:
            path = Path(doc["current_working_directory"]) / source["file"]
            try:
                name = path.resolve().relative_to(ROOT.resolve()).as_posix()
            except ValueError:
                continue
            if name != expected:
                continue
            if name in result:
                raise SystemExit(f"Duplicate coverage for {name}")
            found = True
            lines = source["lines"]
            functions = source["functions"]
            branches = [(line["line_number"], branch["count"])
                        for line in lines for branch in line.get("branches", [])]
            missed_lines = [line["line_number"] for line in lines if not line["count"]]
            missed_branches = [line for line, count in branches if not count]
            missed_functions = [{"name": fn["name"], "line": fn["start_line"]}
                                for fn in functions if not fn["execution_count"]]
            result[name] = {
                "lines": len(lines), "lines_hit": len(lines) - len(missed_lines),
                "branches": len(branches), "branches_hit": len(branches) - len(missed_branches),
                "functions": len(functions), "functions_hit": len(functions) - len(missed_functions),
                "missed_lines": missed_lines, "missed_branches": missed_branches,
                "missed_functions": missed_functions,
            }
        if not found:
            raise SystemExit(f"Expected {expected} in {note}, but gcov did not report it")
    return result


def totals(files):
    keys = ("lines", "lines_hit", "branches", "branches_hit", "functions", "functions_hit")
    return {key: sum(row[key] for row in files.values()) for key in keys}


def report(files, baseline=None):
    aggregate = totals(files)
    print("Host production coverage (instrumented translation units only)")
    print("file                         lines hit/total      branch outcomes hit/total    functions hit/total")
    for name, row in sorted(files.items(), key=lambda item:
                            (item[1]["branches_hit"] / max(1, item[1]["branches"]), item[0])):
        print(f"{name:29} {row['lines_hit']:5}/{row['lines']:<5} {pct(row['lines_hit'], row['lines']):>7}"
              f"    {row['branches_hit']:5}/{row['branches']:<5} {pct(row['branches_hit'], row['branches']):>7}"
              f"    {row['functions_hit']:4}/{row['functions']:<4}")
    print(f"TOTAL files={len(files)} " + " ".join(
        f"{kind}={aggregate[kind + '_hit']}/{aggregate[kind]}"
        f" ({pct(aggregate[kind + '_hit'], aggregate[kind])})"
        for kind in ("lines", "branches", "functions")))
    if baseline is not None:
        if baseline.keys() != files.keys():
            raise SystemExit("Coverage stages compiled different source sets")
        base = totals(baseline)
        for kind in ("lines", "branches", "functions"):
            if base[kind] != aggregate[kind] or base[kind + "_hit"] > aggregate[kind + "_hit"]:
                raise SystemExit(f"Incomparable or reset counters for {kind}")
        print("DELTA after extended careers: " + ", ".join(
            f"+{aggregate[kind + '_hit'] - base[kind + '_hit']} {kind}"
            for kind in ("lines", "branches", "functions")))
    for name, row in sorted(files.items()):
        if not (row["missed_lines"] or row["missed_branches"] or row["missed_functions"]):
            continue
        print(f"\nGAPS {name}")
        print("  missed lines: " + (ranges(row["missed_lines"]) or "none"))
        # Multiple untaken outcomes may have the same source line; the raw
        # JSON archive retains each separate compiler branch.
        print("  untaken branch lines: " + (ranges(row["missed_branches"]) or "none"))
        print("  uncalled functions: " + (", ".join(
            f"{fn['name']}:{fn['line']}" for fn in row["missed_functions"]) or "none"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--objdir", type=Path, default=Path("build/obj"))
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    files = collect(args.objdir, args.output)
    baseline = json.loads(args.baseline.read_text())["files"] if args.baseline else None
    (args.output / "coverage.json").write_text(
        json.dumps({"files": files, "totals": totals(files)}, indent=2) + "\n")
    report(files, baseline)


if __name__ == "__main__":
    main()
