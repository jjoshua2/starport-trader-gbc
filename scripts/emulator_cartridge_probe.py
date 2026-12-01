#!/usr/bin/env python3
"""Exercise the actual standalone diagnostic, both patterns and cold boots."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
from pyboy import PyBoy

rom = Path(sys.argv[1])
data = rom.read_bytes()
assert data[0x143] in (0x80, 0xc0)
assert data[0x147] == 0x1b
banks = {3: 4, 4: 16}[data[0x149]]
assert len(data) in (32768, 4194304)
assert len(data) == (32768 << data[0x148])
assert int.from_bytes(data[0x14e:0x150], "big") == (
    sum(data) - data[0x14e] - data[0x14f]) & 65535
full = f"{(1 << banks)-1:04x}"

def rows(p):
    return ["".join(chr(v+32) for v in
                    p.memory[0x9800+y*32:0x9800+y*32+20]).strip().lower()
            for y in range(18)]

def wait_report(p, p1, p2):
    for _ in range(100):
        p.tick(60, render=False)
        screen = rows(p)
        if ("ready" in screen and f"p1 mask: {p1}" in screen
                and f"p2 mask: {p2}" in screen):
            if len(data) == 4194304:
                assert "rom 2-255: pass" in screen, screen
            return
    raise AssertionError(screen)

def boot(local):
    p = PyBoy(str(local), window="null", sound_emulated=False, fast_mode=True)
    p.set_emulation_speed(0)
    return p

def phase(p, key, p1, p2):
    # Single A alone must not write; only the two-button chord can.
    p.button_press(key)
    p.tick(4, render=False)
    p.button_press("start")
    p.tick(4, render=False)
    p.button_release(key)
    p.button_release("start")
    wait_report(p, p1, p2)

def expected(salt):
    return bytes((i ^ (i >> 8) ^ (bank * 13) ^ 0x53 ^ salt) & 255
                 for bank in range(banks) for i in range(8192))

with TemporaryDirectory(prefix="starport-cartridge-probe-") as tmp:
    local = Path(tmp)/"probe.gbc"
    shutil.copyfile(rom, local)
    ram = local.with_suffix(".gbc.ram")
    initial = bytes([0x5a]) * (banks*8192)
    ram.write_bytes(initial)
    p = boot(local)
    try:
        wait_report(p, "0000", "0000")
        p.button_press("a")
        p.tick(120, render=False)
        p.button_release("a")
        p.tick(4, render=False)
        wait_report(p, "0000", "0000")
    finally:
        p.stop()
    assert ram.read_bytes() == initial, "boot or A alone modified SRAM"

    p = boot(local)
    try:
        wait_report(p, "0000", "0000")
        phase(p, "a", full, "0000")
    finally:
        p.stop()
    assert ram.read_bytes() == expected(0), "P1 raw SRAM mismatch"

    p = boot(local)
    try:
        wait_report(p, full, "0000")
    finally:
        p.stop()
    assert ram.read_bytes() == expected(0), "cold P1 was modified"

    p = boot(local)
    try:
        wait_report(p, full, "0000")
        phase(p, "b", "0000", full)
    finally:
        p.stop()
    assert ram.read_bytes() == expected(255), "P2 raw SRAM mismatch"

    p = boot(local)
    try:
        wait_report(p, "0000", full)
    finally:
        p.stop()
    assert ram.read_bytes() == expected(255), "cold P2 was modified"

print(f"PASS: {len(data)//1024} KiB ROM, {banks} SRAM banks, two full-byte patterns, read-only boot and cold retention (emulator only)")
