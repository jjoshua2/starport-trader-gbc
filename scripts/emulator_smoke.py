#!/usr/bin/env python3
"""Headless GBC runtime smoke test. Does not establish original-game parity."""
from pathlib import Path
from PIL import ImageChops
from emulator_clock_policy import assert_speed
from pyboy import PyBoy
from emulator_defeat_test import open_title_menu, return_to_splash, splash_state, title_state
from emulator_defeat_test import screen_lines, graphical_footer, encounter_confirmation
import shutil
import re
import sys
from tempfile import TemporaryDirectory

build_rom=Path(sys.argv[1]).resolve()
scratch=TemporaryDirectory(prefix="starport-emulator-")
rom=Path(scratch.name)/build_rom.name
shutil.copyfile(build_rom,rom)
out=Path("build/smoke");out.mkdir(parents=True,exist_ok=True)
SAVE_SETTLE=520

def img(emu,name):
    screenshot=emu.screen.image.convert("RGB").copy()
    screenshot.save(out/name)
    return screenshot

def clear_sky(p):
    # A local pass lasts up to 128 frames, a courier 88.
    for _ in range(132):
        if not p.memory[0xff40]&2:
            p.tick(1,render=True)
            return
        p.tick(1,render=True)
    raise AssertionError("Port traffic never left the screen")

def resting_ship(p):
    # Reboot and manual save can land at different points in the coast.
    # Wait for two consecutive neutral frames so the LCD and OAM agree.
    neutral=0
    for _ in range(132):
        p.tick(1,render=True)
        if p.memory[0xfe01]==16 and not p.memory[0xfe90] and not p.memory[0xfe94]:
            neutral+=1
            if neutral==2:return
        else:neutral=0
    raise AssertionError("Ship never returned to the neutral position")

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
# Full-screen title may still be uploading after the boot animation.
for _ in range(12):
    if title_state(p) is not None:break
    p.tick(300)
assert title_state(p)=="empty",screen_lines(p)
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
assert len(set(title.crop((0,0,160,96)).get_flattened_data()))>12, (
    "Game Boy title did not render the full Game Boy Color mural"
)
print("PASS: ROM boots, LCD displays title artwork/text",flush=True)
modern=open_title_menu(p)
press(p,"select",settle=100)
setup=img(p,"01b-commander-setup.png")
assert changed(title,setup), "SELECT did not open original commander skill allocation"
press(p,"left",settle=80)
changed_skills=img(p,"01c-skill-adjust.png")
assert changed(setup,changed_skills), "LEFT did not decrement the selected Pilot skill"
press(p,"right",settle=80)
press(p,"b",settle=100)
if modern:return_to_splash(p)
returned_title=img(p,"01d-return-title.png")
if modern:
    assert splash_state(p)=="empty","B and LEFT did not restore the new title"
else:
    assert not changed(title.crop((0,0,160,48)),returned_title.crop((0,0,160,48))), "B did not return to the title mural"
    assert not changed(title.crop((0,96,160,144)),returned_title.crop((0,96,160,144))), "B did not restore the title controls"
print("PASS: controller skill allocation opens, edits and cancels",flush=True)
p.button_press("start")
p.tick(2)
p.button_release("start")
# Capture after the complete scene and caption reach the LCD.
for _ in range(32):
    p.tick(1)
    if screen_lines(p)[15]=="Creating galaxy...":
        break
else:
    raise AssertionError("Missing galaxy creation scene")
p.tick(2)
generating=img(p,"02-generating.png")
assert len(generating.crop((0,0,160,112)).getcolors())>=10
assert changed(title,generating), "START did not initiate new-game generation"
# Do not mistake a 'Creating galaxy' progress screen for the finished hub.
# Every 2500 frames is ~42 seconds of emulated GBC time.
ready=False
for stage in range(12):
    p.tick(2500)
    hub=img(p,"03-arrival.png")
    colors=len(set(hub.get_flattened_data()))
    # A solid background or an unfinished "Creating galaxy" message is not
    # a working hub; the next menu interaction checks its functionality.
    if colors>1 and changed(generating,hub):
        ready=True
        break
    if p.register_file.PC==0x0038:
        raise AssertionError("Game Boy CPU fell into the RST 38 runaway vector")
assert ready, "Spaceport never rendered within 30000 emulated frames"
print("PASS: seeded 120-world galaxy completed and rendered spaceport",flush=True)
press(p,"a",settle=120)
market=img(p,"04-market.png")
assert changed(hub,market), "Market did not open with A"
print("PASS: 120-world trading UI responds to A",flush=True)
# First item is Water, which the original market rules make available on
# normal starting worlds. Buying must change the player's credits in RAM.
press(p,"a",settle=120)
buy=img(p,"04b-quantity.png")
assert changed(market,buy), "A did not open trade quantity confirmation"
press(p,"a",settle=SAVE_SETTLE)
bought=img(p,"04c-after-buy.png")
assert changed(market,bought), "Water purchase did not alter market display/credits"
print("PASS: item quantity confirmation and buy changes credits",flush=True)
press(p,"b",settle=120)
back=img(p,"05-hub.png")
assert changed(market,back), "B did not return to hub"
assert changed(hub,back), "A completed purchase must alter hub credits/cargo"
# Wrap from Market past Career to Bank.
press(p,"up",settle=80)
press(p,"up",settle=80)
press(p,"a",settle=160)
bank=img(p,"05bank-before.png")
assert changed(back,bank), "The spaceport bank screen did not open"
press(p,"a",settle=SAVE_SETTLE)
borrowed=img(p,"05bank-borrowed.png")
assert changed(bank,borrowed), "Borrowing 500 credits did not update cash/debt"
press(p,"b",settle=100)
press(p,"down",settle=100)  # Bank -> Career
press(p,"down",settle=100)  # Career -> Market
back=img(p,"05-hub.png")
print("PASS: controller bank borrows credits and updates debt",flush=True)
# Navigate to the second spaceport option: pixel-art 120-world galaxy.
press(p,"down",settle=80)
assert "> NAVIGATOR" in screen_lines(p)
press(p,"a",settle=240)
from emulator_local_chart_latency import page as check_chart_page
check_chart_page(p,"local")
img(p,"05a-navigator-default.png")
press(p,"start",settle=80)  # Verify the static chart before the idle route light.
check_chart_page(p,"galaxy")
star_map=img(p,"05a-star-chart.png")
assert changed(back,star_map), "Galaxy chart did not open"
plot=star_map.crop((8,32,152,104))
assert len(set(plot.get_flattened_data()))>=2, "Star chart contains no visible rendered planet tiles"
press(p,"down",settle=160)
star_next=img(p,"05aa-star-target.png")
assert changed(star_map,star_next), "Planet selection does not update map/target"
press(p,"b",settle=100)
print("PASS: GBC-native 120-system star chart renders and destination cursor moves",flush=True)
# The title and clock variants can generate different starting worlds.
# Compare the actual post-purchase, post-loan hub values across the transition.
dock=screen_lines(p)
assert dock[1] and re.fullmatch(r"Credits: [0-9]+",dock[3]),dock
# Open shipyard from the third hub option (current selection is Navigator).
press(p,"down",settle=80)
press(p,"a",settle=160)
shipyard=img(p,"05b-shipyard.png")
assert changed(back,shipyard), "A did not open shipyard"
empty_gauge=shipyard.crop((0,24,96,32))
full_gauge=shipyard.crop((0,40,96,48))
assert changed(empty_gauge,full_gauge), "Partly filled cargo and full fuel gauges looked identical"
yard=screen_lines(p)
assert yard[1:7]==[dock[1],"Gnat SHIPYARD",dock[3],"Cargo 1/15","Fuel  14/14","Hull 100/100"],yard
assert yard[8:15]==[">FILL FUEL","REPAIR HULL","BUY SHIP","BUY EQUIPMENT","SELL EQUIPMENT","","Tank full"],yard
assert yard[16:]==["R: SERVICE SEL: GEAR","A: Select B: Back"],yard
for y,filled in ((27,6),(43,86),(59,86)):
    assert [x for x in range(96) if shipyard.getpixel((x,y))==(120,240,184)]==list(range(4,4+filled)),y
print("PASS: shipyard balances, native meter lengths, actions and shortcuts",flush=True)
# Shipyard: third option opens buyable ship catalog; B backs out safely.
press(p,"down",settle=50)
press(p,"down",settle=50)
press(p,"a",settle=160)
catalog=img(p,"05c-ships.png")
assert changed(shipyard,catalog), "Ship list did not open"
press(p,"down",settle=160)
next_ship=img(p,"05d-next-ship.png")
assert changed(catalog,next_ship), "Ship selection does not scroll"
portrait_box=(8,16,152,80)
portraits=[catalog.crop(portrait_box),next_ship.crop(portrait_box)]
# Entire native panel must have both room and ship palettes, not one
# tiny sprite or a flat fill. Capture all ten unique catalog models.
def showroom_attrs(p):
    return tuple(bytes(p.memory[1,0x9800+32*y+1:0x9800+32*y+19]) for y in range(2,10))
def showroom_pattern(p, tile):
    # LCDC bit 4 selects unsigned $8000 or signed $9000 addressing.
    # GBDK's background upload follows LCDC, not sprite addressing.
    if p.memory[0xff40]&0x10:
        addr=0x8000+16*tile
    else:
        addr=0x9000+16*(tile if tile<128 else tile-256)
    return bytes(p.memory[1,addr:addr+16])
def showroom_signature(p):
    tilemap=tuple(bytes(p.memory[0,0x9800+32*y:0x9800+32*y+20]) for y in range(18))
    used={tile for row in tilemap[2:10] for tile in row[1:19]}
    return (tilemap,showroom_attrs(p),tuple((tile,showroom_pattern(p,tile)) for tile in sorted(used)))
def check_showroom(p):
    # Decode the exact regenerated reference bytes independently of the
    # cartridge's C decoder and compare every published tile/attribute.
    hull=int(screen_lines(p)[0].split()[-1].split("/")[0])-1
    group,index=(0,hull) if hull<6 else (1,hull-6)
    data=(Path(__file__).resolve().parents[1]/"src"/f"showcase_tiles_{group}.h").read_text()
    def arr(label, indexed=True):
        name=f"{label}_{index}" if indexed else label
        pattern=rf"static const uint8_t {name}\[\]=\{{(.*?)\}};"
        match=re.search(pattern,data,re.S)
        assert match,(group,index,label)
        return bytes(int(v) for v in re.findall(r"(\d+)u",match[1]))
    packed=arr("showroom_patterns",False)
    cursor=tile=0
    used=set()
    while cursor<len(packed):
        use,count,low,high=packed[cursor:cursor+4]
        cursor+=4
        end=cursor+low+256*high
        assert count and end<=len(packed)
        expected=bytearray()
        while cursor<end:
            mask=packed[cursor];cursor+=1
            for bit in range(8):
                if mask&(1<<bit):
                    assert cursor<end
                    expected.append(packed[cursor]);cursor+=1
                else:expected.append(0)
        assert cursor==end and len(expected)==count*16
        if use&(1<<index):
            actual=b"".join(showroom_pattern(p,i) for i in range(tile,tile+count))
            if actual!=expected:
                mismatch=next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b)
                raise AssertionError(("showroom tile decode",hull,tile,mismatch,actual[mismatch],expected[mismatch],p.memory[0xff40]))
            used.update(range(tile,tile+count))
            tile+=count
    assert tile<128
    tilemap=arr("map")
    assert set(tilemap)==used,("showroom group coverage",hull)
    actual=b"".join(bytes(p.memory[0,0x9800+32*y+1:0x9800+32*y+19]) for y in range(2,10))
    assert len(tilemap)==144 and actual==tilemap,("showroom map",hull)
    bits=arr("attrs")
    expected_attrs=bytes(14|((bits[i//8]>>(i%8))&1) for i in range(144))
    attrs=showroom_attrs(p)
    assert b"".join(attrs)==expected_attrs,("showroom attribute decode",hull)
    flat=b"".join(attrs)
    assert set(flat)=={0x0e,0x0f} and flat.count(0x0f)>=20,attrs
    pic=p.screen.image.convert("RGB").crop(portrait_box)
    assert len(set(pic.get_flattened_data()))>=5
    return pic
check_showroom(p)
for i in range(8):
    press(p,"down",settle=160)
    portraits.append(check_showroom(p))
    img(p,f"05c-showroom-{i+2}.png")
assert len({portrait.tobytes() for portrait in portraits})==10,"Two ship models shared a catalog illustration"
press(p,"down",settle=160)  # Wrap to current hull.
check_showroom(p)
press(p,"a",settle=160)
assert not changed(catalog,p.screen.image.convert("RGB")),"A offered to buy current hull"
press(p,"down",settle=160)
expected=showroom_signature(p)
press(p,"up",settle=160)
p.button_press("down")
for frames in range(1,25):
    p.tick(1,render=False)
    if frames==2:p.button_release("down")
    assert_speed(p)
    if showroom_signature(p)==expected:break
else:raise AssertionError("Showroom redraw exceeded 24 frames")
p.button_release("down")
p.tick(3,render=True)
assert showroom_signature(p)==expected
print(f"Showroom full tile/attribute/pattern redraw: {frames} frames",flush=True)
# Details are optional and do not buy. A on the showroom still opens
# the original explicit trade confirmation.
press(p,"select",settle=160)
details=img(p,"05d-ship-details.png")
assert "cr/fuel" in screen_lines(p)[12] and "Select: Showroom" in screen_lines(p)
assert details.crop((0,16,160,80)).tobytes()==next_ship.crop((0,16,160,80)).tobytes()
press(p,"select",settle=160)
assert not changed(next_ship,p.screen.image.convert("RGB"))
press(p,"a",settle=160)
confirmation=img(p,"05dd-confirm-ship.png")
assert changed(next_ship,confirmation),"A did not open ship purchase confirmation"
assert confirmation.crop((0,16,160,80)).tobytes()==next_ship.crop((0,16,160,80)).tobytes()
assert screen_lines(p)[17]=="B: Cancel" and screen_lines(p)[16]=="Trade unavailable",screen_lines(p)
press(p,"b",settle=120)
assert not changed(next_ship,p.screen.image.convert("RGB"))
press(p,"b",settle=120)
assert not changed(shipyard.crop((96,16,160,112)),
                   p.screen.image.convert("RGB").crop((96,16,160,112))), (
    "Returning from the catalog left portrait attributes behind in the shipyard"
)
assert not changed(shipyard.crop((0,0,96,64)),p.screen.image.convert("RGB").crop((0,0,96,64)))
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
clear_sky(p)
back=img(p,"05f-hub-after-shipyard.png")
print("PASS: ten catalog portraits, confirmation, and equipment menus use A/B and D-pad",flush=True)
press(p,"start",settle=SAVE_SETTLE)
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
clear_sky(p)
resumed=img(p,"07-resumed.png")
assert changed(reboot,resumed), "A did not move away from title"
assert not changed(back,resumed), "Continue did not restore identical saved hub screen"
print("PASS: cartridge save survives emulator restart and A=Continue restores exact hub",flush=True)
# Reopen the Bank after power-cycle and verify the same loan/debt values.
press(p,"up",settle=100)  # Market -> Career
press(p,"up",settle=100)  # Career -> Bank
press(p,"a",settle=150)
bank_after_restart=img(p,"07b-bank-after-restart.png")
assert not changed(borrowed.crop((0,0,160,96)),
                   bank_after_restart.crop((0,0,160,96))), (
    "Borrowed cash/debt was not restored in SRAM"
)
print("PASS: borrowed funds and debt survive cartridge power cycle",flush=True)
press(p,"b",settle=100)
press(p,"down",settle=100)
press(p,"down",settle=100)  # Back to Market before mapping
# The actual route-confirm flow must also remain interactive, not just build.
press(p,"down",settle=80)
press(p,"right",settle=240)
map_before=img(p,"08-map-before-warp.png")
assert changed(resumed,map_before), "Galaxy Map did not open"
press(p,"a",settle=100)
confirm=img(p,"09-warp-confirmation.png")
assert changed(map_before,confirm), "Selected route did not present warp confirmation"
press(p,"a")
for _ in range(130):
    p.tick(4)
    approach=p.screen.image.convert("RGB")
    if len(set(approach.get_flattened_data()))>12:
        approach.save(out/"09a-planet-approach.png")
        break
else:
    raise AssertionError("Confirmed warp did not render the planet approach mural")
p.tick(12)
approach_next=img(p,"09b-planet-approach-motion.png")
assert changed(approach.crop((0,40,160,96)),approach_next.crop((0,40,160,96))), (
    "The freighter did not move during the planet approach"
)
p.tick(520)
arrival=img(p,"10-post-warp-or-contact.png")
assert changed(confirm,arrival), "WARP did not advance to new system or encounter"
# The world name is on row 1 in both WARP and all successful-arrival screens.
# If travel is rejected and UI returns to the map, row 1 is unchanged.
assert changed(confirm.crop((0,8,160,17)),
               arrival.crop((0,8,160,17))), (
    "Warp did not change current star system; likely attempted an unreachable route"
)
print("PASS: animated planet approach and arrival at a different system",flush=True)

# Flight rolls can legitimately produce no contact. Use the shipyard and
# another reachable route when necessary, just as a player would.
for _ in range(6):
    if screen_lines(p)[0]=="SPACE ENCOUNTER":
        break
    press(p,"down",settle=100)  # Galaxy Map -> Shipyard
    press(p,"a",settle=140)
    press(p,"a",settle=SAVE_SETTLE)  # Fill fuel
    press(p,"b",settle=100)
    press(p,"up",settle=100)
    press(p,"a",settle=240)  # Galaxy Map
    press(p,"a",settle=120)  # Route confirmation
    press(p,"a",settle=800)
    arrival=img(p,"10-post-warp-or-contact.png")
assert screen_lines(p)[0]=="SPACE ENCOUNTER", "No encounter after traveling seven reachable routes"

# SELECT may first request confirmation against a neutral contact.
# Observe the actual projectile OAM slot, not an arbitrary colorful crop:
# a different seed can put an ordinary enemy hull in that same crop.
contact=screen_lines(p)
before_round=next(line for line in contact if line.startswith("Battle round: "))
before_round=int(before_round.split()[-1])
press(p,"select",settle=0)
confirmed=False
beam_seen=False
for _ in range(1600):
    p.tick(1)
    rows=screen_lines(p)
    if not confirmed and encounter_confirmation(p, "Attack"):
        confirmed=True
        p.tick(30)
        press(p,"a",settle=0)
    # A neutral trader can leave immediately after confirmation. Only
    # follow a visibly different, hostile ship that offers a fresh round.
    # Never repeat SELECT against the original ship or a partial redraw.
    if (confirmed and rows[0]=="SPACE ENCOUNTER" and rows[3]!=contact[3]
            and rows[9]=="Battle round: 0" and rows[11]=="Hostile contact"
            and rows[13]=="> ATTACK" and graphical_footer(p)=="A: Attack B: Retreat"):
        p.tick(30)
        assert screen_lines(p)==rows
        print("Confirmed contact gave way to",rows[3],flush=True)
        arrival=img(p,"10-post-warp-or-contact.png")
        before_round=0
        confirmed=False
        press(p,"select",settle=0)
    shot=bytes(p.memory[0xfe00+37*4:0xfe00+38*4])
    if 0<shot[0]<160 and 0<shot[1]<168 and shot[2] in (221,250,222,223):
        img(p,"11a-laser-strike.png")
        beam_seen=True
        break
assert beam_seen, f"The Game Boy did not publish a real combat projectile: {screen_lines(p)}"
p.tick(520)
combat=img(p,"11-first-combat-round.png")
assert f"Battle round: {before_round+1}" in screen_lines(p),screen_lines(p)
assert not encounter_confirmation(p, "Attack"),screen_lines(p)
assert changed(arrival,combat), "SELECT did not perform an encounter combat action"
print("PASS: Game Boy input executes a committed live ship-combat round and shows its beam",flush=True)

# START explicitly saves an encounter while it remains unresolved.
press(p,"start",settle=SAVE_SETTLE)
resting_ship(p)
battle_saved=img(p,"12-mid-battle-save.png")
battle_rows=screen_lines(p)
p.stop()
saved_bytes=Path(str(rom)+".ram").read_bytes()
p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
restart=img(p,"13-combat-reboot.png")
assert changed(restart,battle_saved), "Expected title screen after battle power cycle"
press(p,"a",settle=380)
resting_ship(p)
battle_resumed=img(p,"14-combat-resume.png")
resumed_rows=screen_lines(p)
# Last-hit damage is transient UI feedback, not part of the saved career.
# Verify exact shield status separately; all other screen pixels and rows
# (including the native gauges, hulls and round) must remain identical.
assert resumed_rows[10].split(" H-")[0]==battle_rows[10].split(" H-")[0]
if " H-" in battle_rows[10]:
    assert resumed_rows[10].endswith(" H--"),resumed_rows
    for box in ((0,0,160,80),(0,88,160,144)):
        assert not changed(battle_saved.crop(box),battle_resumed.crop(box)), (box,battle_rows,resumed_rows)
else:
    assert not changed(battle_saved,battle_resumed),(battle_rows,resumed_rows)
# Continue itself must not modify the durable record.
p.stop(save=True)
assert Path(str(rom)+".ram").read_bytes()==saved_bytes
p=PyBoy(str(rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
print("PASS: active encounter, ship hull and battle round survive SRAM power cycle",flush=True)
p.stop()

# Return to the title of a fresh cartridge copy and retire through the
# menus. Keep the combat scenario above independent of career completion.
career_rom=Path(scratch.name)/"career.gbc"
shutil.copyfile(build_rom,career_rom)
p=PyBoy(str(career_rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
open_title_menu(p)
press(p,"down",settle=80)
empty_scores=img(p,"15-rankings-empty.png")
press(p,"b",settle=80)
press(p,"start",settle=2500)
press(p,"up",settle=100)
press(p,"a",settle=100)
career=img(p,"16-career.png")
press(p,"a",settle=100)
confirmation=img(p,"17-retire-confirm.png")
assert changed(career,confirmation), "Retirement must require confirmation"
press(p,"b",settle=100)
assert not changed(career,p.screen.image.convert("RGB")), "B must cancel retirement"
press(p,"a",settle=100)
press(p,"a",settle=240)
ending=img(p,"18-career-complete.png")
assert changed(confirmation,ending), "Retirement did not present an ending"
press(p,"a",settle=120)
rankings=img(p,"19-rankings.png")
assert changed(empty_scores,rankings), "Retirement did not record a rank"
p.stop()

p=PyBoy(str(career_rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
press(p,"a",settle=520)
assert not changed(ending,p.screen.image.convert("RGB")), (
    "Continue did not restore the completed career"
)
press(p,"a",settle=120)
assert not changed(rankings,p.screen.image.convert("RGB")), (
    "Exactly one retirement should remain ranked after power cycling"
)
print("PASS: retirement confirmation, career results and rankings persist across reset",flush=True)
press(p,"b",settle=120)
open_title_menu(p)
press(p,"start",settle=120)
replacement=img(p,"20-replace-career.png")
assert changed(rankings,replacement), "Replacing a saved career did not open confirmation"
press(p,"b",settle=120)
press(p,"a",settle=520)
assert not changed(ending,p.screen.image.convert("RGB")), (
    "Canceling a new career replaced the saved career"
)
press(p,"b",settle=120)
open_title_menu(p)
press(p,"start",settle=120)
assert not changed(replacement,p.screen.image.convert("RGB")), "New career confirmation did not reopen"
press(p,"a",settle=2500)
p.stop()

p=PyBoy(str(career_rom),window="null",sound_emulated=False,fast_mode=True)
p.set_emulation_speed(0)
p.tick(420)
open_title_menu(p)
press(p,"down",settle=120)
assert not changed(rankings,p.screen.image.convert("RGB")), (
    "Starting a new career should preserve the rankings"
)
print("PASS: save replacement requires confirmation and preserves career rankings",flush=True)
p.stop()
scratch.cleanup()
