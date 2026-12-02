#!/usr/bin/env python3
"""Regenerate native art in isolated copies; tolerate checkout line endings only."""
# SPDX-License-Identifier: GPL-2.0-or-later
from collections import defaultdict
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

MARKER = re.compile(rb"scripts/(generate_[a-zA-Z0-9_]+_tiles\.(?:py|mjs))\b")


def inventory(root):
    scripts = {p.name for p in (root / "scripts").glob("generate_*_tiles.*")
               if p.suffix in (".py", ".mjs")}
    owners = defaultdict(set)
    for header in (root / "src").glob("*.h"):
        # Generated headers identify their editable source in the first
        # comment; later strings are not declarations.
        matches = set(MARKER.findall(header.read_bytes()[:512]))
        if not matches:
            continue
        if len(matches) != 1:
            raise ValueError(f"{header.name}: ambiguous generator ownership")
        name = next(iter(matches)).decode("ascii")
        if name not in scripts:
            raise ValueError(f"{header.name}: missing generator {name}")
        owners[name].add(header.relative_to(root))
    if scripts != owners.keys():
        raise ValueError(f"Generators without declared output headers: {sorted(scripts-owners.keys())}")
    if not owners:
        raise ValueError("No generated art inventory")
    return dict(owners)


def digest(path, normalize=False):
    data = path.read_bytes()
    if normalize:
        data = data.replace(b"\r\n", b"\n")
    return hashlib.sha256(data).digest()


def snapshot(root, normalize=()):
    return {p.relative_to(root): digest(p, p.relative_to(root) in normalize)
            for directory in ("src", "scripts")
            for p in (root / directory).rglob("*") if p.is_file()
            and "__pycache__" not in p.parts and p.suffix != ".pyc"}


def verify(root):
    root = root.resolve()
    owners = inventory(root)
    original = snapshot(root)
    for name, outputs in sorted(owners.items()):
        # Only this generator's declared text headers may differ in CRLF/LF.
        # Other sources and other generators' headers remain byte-exact.
        expected = dict(original)
        expected.update({rel: digest(root / rel, True) for rel in outputs})
        # Use a fresh isolated checkout subset for each generator. Delete
        # every declared output first: a no-op script must not pass.
        with tempfile.TemporaryDirectory(prefix="starport-art-") as tmp:
            work = Path(tmp)
            for directory in ("src", "scripts"):
                shutil.copytree(root / directory, work / directory,
                                ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
            for rel in outputs:
                (work / rel).unlink()
            env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1", PYTHONHASHSEED="0")
            runner = [sys.executable] if name.endswith(".py") else ["node"]
            subprocess.run(runner + [str(work / "scripts" / name)], cwd=work,
                           env=env, check=True, timeout=120)
            regenerated = snapshot(work, outputs)
            missing = set(expected) - set(regenerated)
            extra = set(regenerated) - set(expected)
            changed = {p for p in expected.keys() & regenerated.keys()
                       if expected[p] != regenerated[p]}
            if missing or extra or changed:
                raise ValueError(f"{name}: generated tree differs: "
                                 f"missing={sorted(map(str,missing))}, extra={sorted(map(str,extra))}, "
                                 f"changed={sorted(map(str,changed))}")
            print(f"PASS: {name} reproduced {', '.join(map(str,sorted(outputs)))}")
    if snapshot(root) != original:
        raise ValueError("Working tree was unexpectedly modified")
    print(f"PASS: {sum(map(len,owners.values()))} native-art headers identical after CRLF normalization "
          f"from {len(owners)} editable generators")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parents[1])
