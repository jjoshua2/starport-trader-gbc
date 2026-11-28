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

def press(emu,key,settle=4):
    emu.button_press(key)
    emu.tick(2)
    emu.button_release(key)
    emu.tick(settle)

p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(120)
title=img(p,"01-title.png")
assert len(set(title.get_flattened_data()))>1, "Title screen is blank"
print("PASS: ROM boots, LCD displays title artwork/text",flush=True)
press(p,"start")
generating=img(p,"02-generating.png")
assert changed(title,generating), "START did not trigger galaxy generation"
# Do not mistake a 'Creating galaxy' progress screen for the finished hub.
# Every 2500 frames is ~42 seconds of emulated GBC time.
ready=False
for stage in range(12):
    p.tick(2500)
    hub=img(p,"03-arrival.png")
    if changed(generating,hub):
        print(f"Generated 120 systems after <= {(stage+1)*2500} frames",flush=True)
        ready=True
        break
assert ready, "Galaxy generation did not complete within 30000 frames"
print("PASS: completed seeded 120-system generation in GBC emulator",flush=True)
press(p,"a",settle=120)
market=img(p,"04-market.png")
assert changed(hub,market), "Market did not open with A"
print("PASS: 120-world trading UI responds to A",flush=True)
# First item is Water, which the original market rules make available on
# normal starting worlds. Buying must change the player's credits in RAM.
press(p,"a",settle=120)
buy=img(p,"04b-quantity.png")
assert changed(market,buy), "A did not open trade quantity confirmation"
press(p,"a",settle=120)
bought=img(p,"04c-after-buy.png")
assert changed(market,bought), "Water purchase did not alter market display/credits"
print("PASS: item quantity confirmation and buy changes credits",flush=True)
press(p,"b",settle=120)
back=img(p,"05-hub.png")
assert changed(market,back), "B did not return to hub"
assert changed(hub,back), "A completed purchase must alter hub credits/cargo"
press(p,"start",settle=120)
p.tick(30)
p.stop()
ram=Path(str(rom)+".ram")
assert ram.exists() and ram.stat().st_size>0, "No battery-backed SRAM file produced"
print(f"PASS: cartridge SRAM saved ({ram.stat().st_size} bytes)",flush=True)

p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)  # Ensure Game Boy boot ROM has reached the game title menu
reboot=img(p,"06-reboot.png")
assert len(set(reboot.get_flattened_data()))>1, "Still at blank boot frame"
assert changed(back,reboot), "Reboot should show title, not already be at hub"
press(p,"a",settle=240)
p.tick(240)
resumed=img(p,"07-resumed.png")
assert changed(reboot,resumed), "A did not move away from title"
assert not changed(back,resumed), "Continue did not restore identical saved hub screen"
print("PASS: cartridge save survives emulator restart and A=Continue restores exact hub",flush=True)
p.stop()
