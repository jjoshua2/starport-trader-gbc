#!/usr/bin/env python3
"""Verify a release bundle against the exact tested ROM and tracked Git tree."""
# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
import hashlib
from pathlib import Path
import subprocess
import zipfile

PREFIX = "starport-trader-source/"
GAME_ROM = "starport-trader.gbc"
PAYLOADS = (GAME_ROM, "source.zip")
REVIEW_ROM = "starport-trader-achievement-review.gbc"


def git(*args):
    return subprocess.check_output(["git", *args])


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(directory, rom, commit, rom_name=PAYLOADS[0]):
    require(rom_name in (PAYLOADS[0], REVIEW_ROM), "unsupported package ROM name")
    payloads = (rom_name, PAYLOADS[1])
    commit = git("rev-parse", "--verify", commit + "^{commit}").decode().strip()
    require((directory / "source-commit.txt").read_text().strip() == commit,
            "source-commit.txt does not identify the tested commit")
    for name in payloads:
        require((directory / name).is_file(), f"missing {name}")
    expected = "".join(
        f"{hashlib.sha256((directory / name).read_bytes()).hexdigest()}  {name}\n"
        for name in payloads
    )
    require((directory / "SHA256SUMS").read_text() == expected, "SHA256SUMS mismatch")
    require((directory / rom_name).read_bytes() == rom.read_bytes(),
            "packaged ROM differs from emulator-tested ROM")

    objects = {}
    for record in git("ls-tree", "-rz", "--full-tree", commit).split(b"\0"):
        if not record:
            continue
        metadata, path = record.split(b"\t", 1)
        mode, kind, oid = metadata.decode().split()
        require(kind == "blob" and mode in ("100644", "100755", "120000"),
                "unexpected Git tree entry; update packaging policy explicitly")
        objects[PREFIX + path.decode()] = (mode, oid)
    algo = git("rev-parse", "--show-object-format").decode().strip()
    with zipfile.ZipFile(directory / "source.zip") as archive:
        require(archive.comment.decode() == commit, "archive Git commit comment mismatch")
        entries = [entry for entry in archive.infolist() if not entry.is_dir()]
        names = [entry.filename for entry in entries]
        require(len(names) == len(set(names)), "duplicate source archive path")
        require(set(names) == set(objects), "source archive file inventory differs from Git tree")
        for entry in entries:
            mode, oid = objects[entry.filename]
            content = archive.read(entry)
            header = f"blob {len(content)}\0".encode()
            require(hashlib.new(algo, header + content).hexdigest() == oid,
                    f"source file differs from Git tree: {entry.filename}")
            if mode == "100755":
                require(bool((entry.external_attr >> 16) & 0o111),
                        f"executable bit missing: {entry.filename}")
        require(archive.read(PREFIX + "LICENSE") == (directory / "LICENSE").read_bytes(),
                "bundled license differs from source")
    print(f"PASS: exact tested ROM, SHA-256, GPL license and {len(objects)} tracked source files at {commit}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--rom", required=True, type=Path)
    parser.add_argument("--commit", default="HEAD")
    parser.add_argument("--rom-name", choices=(PAYLOADS[0], REVIEW_ROM), default=PAYLOADS[0])
    args = parser.parse_args()
    verify(args.directory, args.rom, args.commit, args.rom_name)


if __name__ == "__main__":
    main()
