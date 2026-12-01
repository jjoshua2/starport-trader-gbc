#!/usr/bin/env python3
"""Compare the actual production parallel recipe to the original serial path."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def run(args, *, capture=False):
    return subprocess.run(args, cwd=ROOT, check=True, text=True,
                          stdout=subprocess.PIPE if capture else None,
                          stderr=subprocess.STDOUT if capture else None)


def benchmark(jobs, cppflags):
    work = Path("build/gbdk-parallel-benchmark")
    serial = work / "serial" / "starport-trader-preview.gbc"
    parallel = work / "parallel" / "starport-trader-preview.gbc"
    for p in (serial.parent, parallel.parent):
        (ROOT / p).mkdir(parents=True, exist_ok=True)

    def measure(output, workers):
        start = time.monotonic()
        run(["make", "-B", f"ROM={output}", f"GBC_JOBS={workers}",
             f"GBC_CPPFLAGS={cppflags}"])
        return time.monotonic() - start

    serial_time = measure(serial, 1)
    parallel_time = measure(parallel, jobs)
    a, b = (ROOT / serial).read_bytes(), (ROOT / parallel).read_bytes()
    print(f"GBDK_BENCHMARK workers={jobs} serial={serial_time:.3f}s "
          f"parallel={parallel_time:.3f}s speedup={serial_time/parallel_time:.3f}x "
          f"flags={cppflags!r}", flush=True)
    print("serial SHA256:", hashlib.sha256(a).hexdigest(), flush=True)
    print("parallel SHA256:", hashlib.sha256(b).hexdigest(), flush=True)
    if a != b:
        raise ValueError("Parallel build changed ROM bytes; do not enable it")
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
    parser.add_argument("--cppflags", default="")
    args = parser.parse_args()
    if not 2 <= args.jobs <= 16:
        parser.error("--jobs must be between 2 and 16")
    benchmark(args.jobs, args.cppflags)
