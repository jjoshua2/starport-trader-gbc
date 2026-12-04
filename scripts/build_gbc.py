#!/usr/bin/env python3
"""Build fresh GBDK objects in parallel, preserving original link order."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile


def link_checked(command, output):
    # GBDK may emit an overlapping-bank warning but still exit successfully.
    # Never hand a corrupt image to downstream emulator/capture tests.
    result = subprocess.run(command, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    print(result.stdout, end="", flush=True)
    overlap = any(marker in result.stdout for marker in (
        "Write from one bank spans", "Multiple write of",
        "Possible overflow from Bank"))
    if result.returncode or overlap:
        output.unlink(missing_ok=True)
        result.check_returncode()
        raise SystemExit("GBDK ROM bank overlap: refusing corrupt image")


def build(jobs, command):
    driver, *args = command
    idx = args.index("-o")
    output = Path(args[idx + 1])
    if jobs == 1:
        # Exact original lcc path, including command-line flag order.
        link_checked(command, output)
        return
    sources = args[idx + 2:]
    if not sources or len(sources) != len(set(sources)) or not all(
            Path(s).suffix == ".c" and Path(s).is_file() for s in sources):
        raise ValueError("Expected distinct C source files after ROM output")
    flags = args[:idx]
    compile_flags = [f for f in flags if not f.startswith(("-Wl", "-Wm"))]
    # Keep all original flags in their original order for linking.
    output.parent.mkdir(parents=True, exist_ok=True)
    # Every invocation/variant has isolated objects. No cross-build cache,
    # stale object reuse or filename collisions even with concurrent ROMs.
    with tempfile.TemporaryDirectory(prefix=".gbdk-objects-", dir=output.parent) as tmp:
        rels = [Path(tmp) / f"{i:03d}-{Path(src).stem}.rel"
                for i, src in enumerate(sources)]

        def compile_one(pair):
            src, rel = pair
            result = subprocess.run(
                [driver, *compile_flags, "-c", "-o", str(rel), src],
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            return src, rel, result

        # Iterate in source order for stable diagnostics and link layout.
        # Wait for all started tasks before temporary objects are removed.
        failed = False
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for src, rel, result in pool.map(compile_one, zip(sources, rels)):
                print(result.stdout, end="", flush=True)
                if result.returncode or not rel.is_file() or not rel.stat().st_size:
                    print(f"GBDK compile failed: {src}", flush=True)
                    failed = True
        if failed:
            raise SystemExit(1)
        link_checked([driver, *flags, "-o", str(output), *map(str, rels)], output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not 1 <= args.jobs <= 16 or not command:
        parser.error("Specify 1–16 jobs and the lcc command after --")
    build(args.jobs, command)
