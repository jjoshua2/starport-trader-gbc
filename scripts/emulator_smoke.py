#!/usr/bin/env python3
"""Headless GBC runtime smoke test. Does not establish original-game parity."""
from pathlib import Path
from PIL import ImageChops
from pyboy import PyBoy
import sys

rom=Path(sys.argv[1]).resolve()
out=Path("build/smoke");out.mkdir(parents=True,exist_ok=True)

def img(emu,name):
    screenshot=emu.screen.image.convert("RGB").copy()
    screenshot.save(out/name)
    return screenshot

def changed(x,y):
    return ImageChops.difference(x,y).getbbox() is not None

def press(emu,key):
    emu.button_press(key)
    emu.tick(2)
    emu.button_release(key)
    emu.tick(4)

p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(120)
title=img(p,"01-title.png")
assert len(set(title.getdata()))>1, "Title screen is blank"
print("PASS: ROM boots, LCD displays title artwork/text",flush=True)
press(p,"start")
# GBDK's 120-world galaxy and stock initialization runs on the GBC CPU.
# A generous frame budget catches hangs, not just valid cartridge headers.
p.tick(3200)
hub=img(p,"02-arrival.png")
assert changed(title,hub), "Title was not replaced after START"
print("PASS: START changed screen after seeded galaxy generation",flush=True)
press(p,"a")
market=img(p,"03-market.png")
assert changed(hub,market), "Market did not open with A (possible galaxy-generation hang)"
print("PASS: 120-world trading UI responds to A",flush=True)
press(p,"b")
back=img(p,"04-hub.png")
assert changed(market,back), "B did not return to hub"
press(p,"start")
p.tick(30)
p.stop()
ram=Path(str(rom)+".ram")
assert ram.exists() and ram.stat().st_size>0, "No battery-backed SRAM file produced"
print(f"PASS: cartridge SRAM saved ({ram.stat().st_size} bytes)",flush=True)

p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0);p.tick(120)
reboot=img(p,"05-reboot.png")
press(p,"a")
p.tick(180)
resumed=img(p,"06-resumed.png")
assert changed(reboot,resumed), "A did not resume saved gameplay"
print("PASS: cartridge save survives emulator restart and A=Continue",flush=True)
p.stop()
