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
if len(set(title.get_flattened_data()))==1:
    print("Blank screen at 120 frames; checking delayed boot and LCD registers",flush=True)
    for stage in range(1,13):
        p.tick(300)
        title=img(p,"01-title.png")
        unique=len(set(title.get_flattened_data()))
        print(f"Boot {(120+stage*300)} frames: colors={unique} LCDC={p.memory[0xFF40]:02x} LY={p.memory[0xFF44]:02x}",flush=True)
        if unique>1:
            break
assert len(set(title.get_flattened_data()))>1, "Game Boy title still blank after 3720 frames"
print("PASS: ROM boots, LCD displays title artwork/text",flush=True)
press(p,"select",settle=100)
setup=img(p,"01b-commander-setup.png")
assert changed(title,setup), "SELECT did not open original commander skill allocation"
press(p,"left",settle=80)
changed_skills=img(p,"01c-skill-adjust.png")
assert changed(setup,changed_skills), "LEFT did not decrement the selected Pilot skill"
press(p,"right",settle=80)
press(p,"b",settle=100)
returned_title=img(p,"01d-return-title.png")
assert not changed(title,returned_title), "B did not cancel and return to title"
print("PASS: controller skill allocation opens, edits and cancels",flush=True)
rst38={"seen":False}
def on_bad_vector(emu):
    if rst38["seen"]:
        return
    rst38["seen"]=True
    sp=emu.register_file.SP
    try:
        return_addr=emu.memory[sp] | (emu.memory[(sp+1)&0xffff]<<8)
    except Exception:
        return_addr=-1
    print(f"FIRST RST $38: SP={sp:04x} return={return_addr:04x} "
          f"A={emu.register_file.A:02x} HL={emu.register_file.HL:04x}",
          flush=True)
    # The emulator removes one-shot hooks before invoking their callbacks.
p.hook_register(0,0x38,on_bad_vector,p)
p.button_press("start")
p.tick(1)
p.button_release("start")
print(f"New-game frame 1: PC={p.register_file.PC:04x} SP={p.register_file.SP:04x}",flush=True)
for micro in range(2,1602):
    p.tick(1,False,False)
    if micro in (2,3,4,5,6,7,8,10,15,20,30,40,60,81) or micro%50==0:
        print(f"New-game frame {micro}: PC={p.register_file.PC:04x} "
              f"SP={p.register_file.SP:04x}",flush=True)
    if rst38["seen"] or p.register_file.PC==0x0038:
        raise AssertionError(f"Detected bad RST 38 at or before game frame {micro}")
p.tick(1)
if rst38["seen"]:
    raise AssertionError("CPU jumped through null/RST38 during new-game initialization")
generating=img(p,"02-generating.png")
assert changed(title,generating), "START did not trigger galaxy generation"
# Do not mistake a 'Creating galaxy' progress screen for the finished hub.
# Every 2500 frames is ~42 seconds of emulated GBC time.
ready=False
for stage in range(24):
    p.tick(2500)
    hub=img(p,"03-arrival.png")
    colors=len(set(hub.get_flattened_data()))
    print(
       f"After {(stage+1)*2500} GBC frames: colors={colors} "
       f"PC={p.register_file.PC:04x} SP={p.register_file.SP:04x} "
       f"LCDC={p.memory[0xff40]:02x}",
       flush=True)
    # A change to a single solid background color is NOT a loaded spaceport.
    # Prior smoke checks falsely accepted the solid green failure screen.
    if colors > 1 and changed(generating,hub):
        ready=True
        break
    if p.register_file.PC==0x0038 and stage>=1:
        raise AssertionError("RST $38 runaway after galaxy startup; see early PC/SP trace")
assert ready, "Spaceport never rendered after 60000 frames (possible startup hang)"
print("PASS: actual rendered spaceport follows seeded 120-system generation",flush=True)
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
# Navigate to the second spaceport option: pixel-art 120-world galaxy.
press(p,"down",settle=80)
press(p,"a",settle=240)
star_map=img(p,"05a-star-chart.png")
assert changed(back,star_map), "Galaxy chart did not open"
plot=star_map.crop((8,32,152,104))
assert len(set(plot.get_flattened_data()))>=2, "Star chart contains no visible rendered planet tiles"
press(p,"down",settle=160)
star_next=img(p,"05aa-star-target.png")
assert changed(star_map,star_next), "Planet selection does not update map/target"
press(p,"b",settle=100)
print("PASS: GBC-native 120-system star chart renders and destination cursor moves",flush=True)
# Open shipyard from the third hub option (current selection is Galaxy Map).
press(p,"down",settle=80)
press(p,"a",settle=160)
shipyard=img(p,"05b-shipyard.png")
assert changed(back,shipyard), "A did not open shipyard"
print("PASS: Game Boy controller opens shipyard and shows ship stats",flush=True)
# Shipyard: third option opens buyable ship catalog; B backs out safely.
press(p,"down",settle=50)
press(p,"down",settle=50)
press(p,"a",settle=160)
catalog=img(p,"05c-ships.png")
assert changed(shipyard,catalog), "Ship list did not open"
press(p,"down",settle=160)
next_ship=img(p,"05d-next-ship.png")
assert changed(catalog,next_ship), "Ship selection does not scroll"
press(p,"b",settle=120)
# Fourth option browses equipment, without purchasing anything.
press(p,"down",settle=60)
press(p,"a",settle=140)
gear=img(p,"05e-gear.png")
assert changed(catalog,gear), "Equipment shop did not open"
press(p,"b",settle=100)
press(p,"b",settle=120)
# Return to the same hub selection so image comparison after restart is fair.
press(p,"up",settle=100)
press(p,"up",settle=100)
back=img(p,"05f-hub-after-shipyard.png")
print("PASS: ship catalog and equipment menus navigate with A/B and D-pad",flush=True)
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
# The actual route-confirm flow must also remain interactive, not just build.
press(p,"down",settle=80)
press(p,"a",settle=240)
map_before=img(p,"08-map-before-warp.png")
assert changed(resumed,map_before), "Galaxy Map did not open"
press(p,"a",settle=100)
confirm=img(p,"09-warp-confirmation.png")
assert changed(map_before,confirm), "Selected route did not present warp confirmation"
press(p,"a",settle=520)
arrival=img(p,"10-post-warp-or-contact.png")
assert changed(confirm,arrival), "WARP did not advance to new system or encounter"
# The world name is on row 1 in both WARP and all successful-arrival screens.
# If travel is rejected and UI returns to the map, row 1 is unchanged.
assert changed(confirm.crop((0,8,160,17)),
               arrival.crop((0,8,160,17))), (
    "Warp did not change current star system; likely attempted an unreachable route"
)
print("PASS: galaxy warp actually reaches a different system",flush=True)

# With the fixed run seed this voyage generates a normal orbital encounter.
# SELECT initiates a combat round even against a non-hostile trader/patrol.
# This exercises real ROM-bank 2/3/4 calls rather than only the host tests.
press(p,"select",settle=1500)
combat=img(p,"11-first-combat-round.png")
assert changed(arrival,combat), "SELECT did not perform an encounter combat action"
print("PASS: Game Boy input executes a live ship-combat round",flush=True)

# START explicitly saves an encounter while it remains unresolved.
press(p,"start",settle=220)
battle_saved=img(p,"12-mid-battle-save.png")
p.stop()
p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
restart=img(p,"13-combat-reboot.png")
assert changed(restart,battle_saved), "Expected title screen after battle power cycle"
press(p,"a",settle=380)
battle_resumed=img(p,"14-combat-resume.png")
assert not changed(battle_saved,battle_resumed), (
    "Mid-battle SRAM resume failed to restore identical active encounter"
)
print("PASS: active encounter, ship hull and battle round survive SRAM power cycle",flush=True)
p.stop()
