#!/usr/bin/env python3
"""Opt-in A/B of GBDK per-source compilation; production Makefile unchanged."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
from pathlib import Path
import shlex
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def run(args, *, capture=False):
    return subprocess.run(args, cwd=ROOT, check=True, text=True,
                          stdout=subprocess.PIPE if capture else None,
                          stderr=subprocess.STDOUT if capture else None)


def compile_command(output):
    # Obtain the authoritative source ordering and flags from the current
    # Makefile rather than maintaining an independent list of game files.
    dry = run(["make", "-Bn", f"ROM={output}"], capture=True).stdout
    commands = [shlex.split(line) for line in dry.splitlines()
                if " -Wm-yC " in line and " -o " in line]
    if len(commands) != 1:
        raise ValueError("Expected exactly one GBDK ROM recipe")
    command = commands[0]
    idx = command.index("-o")
    if command[idx+1] != str(output):
        raise ValueError("Unexpected ROM target")
    sources = command[idx+2:]
    if not sources or len(sources) != len(set(sources)) or not all(
            Path(p).parent == Path("src") and Path(p).suffix == ".c"
            and (ROOT / p).is_file() for p in sources):
        raise ValueError("Unexpected GBDK source list")
    flags = command[1:idx]
    compile_flags = [x for x in flags if not x.startswith(("-Wl", "-Wm"))]
    link_flags = [x for x in flags if x.startswith(("-Wl", "-Wm"))]
    return command[0], compile_flags, link_flags, sources


def benchmark(jobs):
    work = Path("build/gbdk-parallel-benchmark")
    serial = work / "serial" / "starport-trader-preview.gbc"
    parallel = work / "parallel" / "starport-trader-preview.gbc"
    objects = work / "objects"
    for p in (serial.parent, parallel.parent, objects):
        (ROOT / p).mkdir(parents=True, exist_ok=True)
    driver, cpp, link, sources = compile_command(parallel)
    rels = [objects / f"{i:03d}-{Path(src).stem}.rel"
            for i, src in enumerate(sources)]

    start = time.monotonic()
    run(["make", "-B", f"ROM={serial}"])
    serial_time = time.monotonic() - start

    def compile_one(pair):
        src, rel = pair
        # Fresh object per source; no reuse of stale objects or flag sets.
        (ROOT / rel).unlink(missing_ok=True)
        result = run([driver, *cpp, "-c", "-o", str(rel), src], capture=True)
        if not (ROOT / rel).is_file() or not (ROOT / rel).stat().st_size:
            raise ValueError(f"No object emitted: {rel}")
        return result.stdout

    start = time.monotonic()
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for log in pool.map(compile_one, zip(sources, rels)):
            print(log, end="", flush=True)
    compile_time = time.monotonic() - start
    # SDCC/GBDK links in exactly the original source order. Parallel job
    # completion order must never determine bank or symbol placement.
    run([driver, *cpp, *link, "-o", str(parallel), *map(str, rels)])
    parallel_time = time.monotonic() - start

    a, b = (ROOT / serial).read_bytes(), (ROOT / parallel).read_bytes()
    print(f"GBDK_BENCHMARK sources={len(sources)} workers={jobs} "
          f"serial={serial_time:.3f}s parallel={parallel_time:.3f}s "
          f"parallel_compile={compile_time:.3f}s "
          f"speedup={serial_time/parallel_time:.3f}x", flush=True)
    print("serial SHA256:", hashlib.sha256(a).hexdigest(), flush=True)
    print("parallel SHA256:", hashlib.sha256(b).hexdigest(), flush=True)
    if a != b:
        raise ValueError("Parallel build changed ROM bytes; do not enable it")
    # Validate headers and independently verify both linked bank layouts.
    for rom in (serial, parallel):
        run(["python3", "scripts/validate_gbc_header.py", str(rom)])
        run(["python3", "scripts/report_rom_banks.py",
             str(rom.with_suffix(".map")), str(rom), "--commit",
             run(["git", "rev-parse", "HEAD"], capture=True).stdout.strip(),
             "--output", str(rom.parent / "rom-bank-budget.json")])
    print("PASS: byte-identical ROM and valid bank layouts", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    if args.jobs < 1 or args.jobs > 16:
        parser.error("--jobs must be between 1 and 16")
    benchmark(args.jobs)
