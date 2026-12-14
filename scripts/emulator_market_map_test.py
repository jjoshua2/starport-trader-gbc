#!/usr/bin/env python3
"""Check native commodity art, market quantities and Navigator route telemetry."""
from pathlib import Path
from math import isqrt
import os
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from emulator_clock_policy import assert_speed
from emulator_defeat_test import boot, open_hub_option, press, screen_lines, HUB_FOOTERS


def market_attributes(p):
    return tuple(bytes(p.memory[1,0x9800+32*y:0x9800+32*y+20]) for y in range(18))

def check_market(emulator, out):
    # Compare the actual dock attribute plane before/after market browsing.
    hub_attrs=market_attributes(emulator)
    open_hub_option(emulator, "MARKET")
    rows = screen_lines(emulator)
    assert rows[0] == "MARKET  HOLD 0/15", rows
    assert rows[3].split() == ["GOODS", "PRICE", "STOCK"] and rows[4].startswith(">"), rows
    assert all(re.search(rf"{label} +(?:\d+|--) +\d+$", rows[row])
               for row, label in ((9, "Blasters"), (10, "Medicine"), (11, "Machines"))), rows
    price, stock = map(int, rows[4].split()[-2:])
    assert 0 < price <= 1000 and stock > 0, rows
    image = emulator.screen.image.convert("RGB")
    icons = [image.crop((8, row * 8, 16, (row + 1) * 8)) for row in range(4, 14)]
    assert all(len(icon.getcolors()) >= 3 for icon in icons), "Commodity art has missing palette pixels"
    assert len({icon.tobytes() for icon in icons}) == 10, "Commodity icons were missing or reused"
    assert len({frozenset(color for _, color in icon.getcolors()) for icon in icons}) >= 5
    image.save(out / "market-commodity-icons.png")
    buy_header=image.getpixel((159,23))
    attrs=market_attributes(emulator)
    assert attrs[0]==attrs[2]==attrs[3]==attrs[14]==bytes([1])*20
    assert attrs[16] in (bytes([7])*20,bytes(20))
    assert max(image.getpixel((159,8)))<100, "Inventory background is not dark"
    assert attrs[4][2:10]==bytes([1])*8 and attrs[4][15:]==bytes([1])*5
    assert attrs[5][2:10]==bytes(8) and attrs[5][15:]==bytes(5)
    assert [attrs[y][1] for y in range(4,14)]==[2,3,3,3,2,4,5,4,6,4]

    press(emulator, "a")
    attrs=market_attributes(emulator)
    # The hybrid quantity panel intentionally owns distinct palette slots:
    # bright command banner, portrait/rule, quantity and total cards.
    assert attrs[1]==bytes([1])*20 and attrs[3]==bytes([5])*20
    assert attrs[2]==attrs[13]==attrs[16]==bytes([2])*20
    assert all(attrs[y][:4]==bytes([3])*4 and attrs[y][4]==2
               and attrs[y][5:]==bytes(15) for y in range(5,9))
    assert all(emulator.memory[0,0x9800+32*y+4]==209 for y in range(5,9))
    assert not any(attrs[0]) and not any(attrs[14]) and not any(attrs[15]),"Market attributes leaked into confirmation"
    assert attrs[10]==attrs[11]==bytes([1])*10+bytes([2])+bytes([6])*9
    assert all(emulator.memory[0,0x9800+32*y+10]==209 for y in (10,11))
    assert attrs[17]==bytes([4])*20
    emulator.screen.image.save(out / "market-dark-buy-quantity.png")
    quantity = screen_lines(emulator)
    quote = re.match(r"Price: (\d+)", quantity[5])
    assert quote is not None and int(quote[1]) == price, quantity
    press(emulator, "a", settle=520)
    assert int(screen_lines(emulator)[4].split()[-1]) == stock - 1, "Buy did not update market stock"
    press(emulator, "right")
    rows = screen_lines(emulator)
    assert rows[2].startswith("SELL") and rows[3].split() == ["GOODS", "PRICE", "OWNED"], rows
    assert int(rows[4].split()[-1]) == 1, "Purchased cargo did not appear in the Owned column"
    assert rows[0] == "MARKET  HOLD 1/15", rows
    assert emulator.screen.image.convert("RGB").getpixel((159,23))!=buy_header
    press(emulator, "down")
    attrs=market_attributes(emulator)
    assert attrs[4][2:10]==bytes(8) and attrs[4][15:]==bytes(5)
    assert attrs[5][2:10]==bytes([1])*8 and attrs[5][15:]==bytes([1])*5
    assert [attrs[y][1] for y in range(4,14)]==[2,3,3,3,2,4,5,4,6,4]
    partial=emulator.screen.image.convert("RGB").tobytes()
    emulator.screen.image.save(out / "market-sell-color.png")
    remembered = screen_lines(emulator)
    assert remembered[14].split("!")[0] == "Furs", remembered
    press(emulator, "b")
    open_hub_option(emulator, "MARKET")
    assert screen_lines(emulator) == remembered, "Market cursor/tab lost on reopen"
    assert market_attributes(emulator)==attrs and emulator.screen.image.convert("RGB").tobytes()==partial
    press(emulator, "b")
    assert market_attributes(emulator)==hub_attrs,"Market colors leaked into hub"


def check_local_event(rom,planner,directory):
    local=directory/"market-local-event.gbc"
    shutil.copyfile(rom,local)
    local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--market-local-event"]))
    p=boot(local)
    try:
        press(p,"a",settle=1200)
        snapshot=bytes(p.memory[0,0xA000:0xBFFF])+bytes([p.memory[0,0xBFFF]])
        hub_attrs=market_attributes(p)
        open_hub_option(p,"MARKET")
        rows=screen_lines(p)
        attrs=market_attributes(p)
        assert rows[6].startswith("!") and "Food" in rows[6],rows
        assert attrs[6][10:15]==bytes([7])*5 and attrs[4][10:15]==bytes([1])*5
        assert rows[4].split()[-2]=="2",rows
        press(p,"down");press(p,"down")
        assert screen_lines(p)[14]=="Food!Crop failure",screen_lines(p)
        assert market_attributes(p)[6][10:15]==bytes([7])*5
        assert market_attributes(p)[6][15:]==bytes([1])*5
        p.screen.image.save("build/smoke/market-crop-failure.png")
        colors=p.screen.image.convert("RGB").crop((80,48,120,56)).getcolors()
        assert any(r>g+35 and r>b+35 for _,(r,g,b) in colors),colors
        press(p,"up")
        assert screen_lines(p)[6].startswith("!")
        press(p,"down")
        partial=market_attributes(p)
        pixels=p.screen.image.convert("RGB").tobytes()
        press(p,"b");open_hub_option(p,"MARKET")
        assert market_attributes(p)==partial and p.screen.image.convert("RGB").tobytes()==pixels
        press(p,"right")
        assert market_attributes(p)[6][10:15]==bytes([7])*5
        press(p,"b")
        assert market_attributes(p)==hub_attrs,"Event colors leaked into styled hub"
        assert bytes(p.memory[0,0xA000:0xBFFF])+bytes([p.memory[0,0xBFFF]])==snapshot
    finally:p.stop(save=False)
    print("PASS: visible crop failure highlights Food, not unusually cheap Water; both tabs, selection, color cleanup and no writes")

def region(emulator, x, y, w, h):
    return [list(emulator.memory[0x9800 + (y + row) * 32 + x:
                                 0x9800 + (y + row) * 32 + x + w])
            for row in range(h)]


def read_map_layout(emulator, planner):
    if planner is None:
        return None
    snapshot = bytes(emulator.memory[0, 0xA000:0xBFFF]) + bytes([emulator.memory[0, 0xBFFF]])
    lines = subprocess.check_output([planner.resolve(), "--map-layout"], input=snapshot).decode().splitlines()
    layout = {}
    for line in lines:
        name, col, row, reachable, wormhole = line.split()
        layout[name] = (int(col) - 1, int(row) - 4, int(reachable), int(wormhole))
    assert len(layout) == 120
    return layout


def assert_route_overlay(emulator, layout):
    """Reconstruct the original full-render ordering from the saved galaxy."""
    if layout is None:
        return
    assert emulator.memory[0xFF42] == emulator.memory[0xFF43] == 0, "Map must be stationary"
    rows = screen_lines(emulator)
    actual = region(emulator, 1, 4, 18, 9)
    base = [[0] * 18 for _ in range(9)]
    home = layout[rows[1]][:2]
    tx, ty, reachable, wormhole = layout[rows[14]]
    target = tx, ty
    for name, (x, y, _, _) in layout.items():
        if name != rows[1] and name != rows[14]:
            base[y][x] = 208
    x, y = home
    dx, dy = abs(tx - x), abs(ty - y)
    sx, sy = (1 if tx >= x else -1), (1 if ty >= y else -1)
    error = dx - dy
    while (x, y) != target:
        twice = 2 * error
        horizontal, vertical = twice > -dy, twice < dx
        if horizontal:
            x += sx
            error -= dy
        if vertical:
            y += sy
            error += dx
        if (x, y) == target:
            break
        base[y][x] = (219 if sx == sy else 220) if horizontal and vertical else (217 if horizontal else 218)
    for name, (x, y, reachable, _) in layout.items():
        if reachable and name != rows[14]:
            base[y][x] = 209
    base[home[1]][home[0]] = 211
    base[ty][tx] = 224 if home == target else 223 if wormhole else 210
    # Only empty and far cells receive dust. In each pair the second
    # tile carries the actual world. No decorative ink may use index 3.
    source=(Path(__file__).resolve().parents[1]/"src/navigator_plate.h").read_text()
    dust=list(map(int,source.split("dust_map[162]={")[1].split("}")[0].split(",")))
    for y,row in enumerate(base):
        for x,tile in enumerate(row):
            if tile in (0,208):row[x]=dust[18*y+x]+(tile==208)
    for tile in range(97,127):
        addr=(0x8000 if emulator.memory[0xff40]&0x10 else 0x9000)+16*tile
        raw=emulator.memory[0,addr:addr+16]
        assert [a&b for a,b in zip(raw[::2],raw[1::2])]==([0,0,0,24,24,0,0,0] if tile%2==0 else [0]*8)
    assert actual == base, (rows[14], home, target,
        [(x, y, actual[y][x], base[y][x]) for y in range(9) for x in range(18)
         if actual[y][x] != base[y][x]])


def map_attributes(p,x=0,y=0,w=20,h=18):
    return tuple(bytes(p.memory[1,0x9800+(y+row)*32+x:0x9800+(y+row)*32+x+w])
                 for row in range(h))

def assert_chart_colors(p):
    palette={208:1,209:2,210:3,211:4,217:5,218:5,219:5,220:5,
             223:6,224:3,225:7,ord("Q")-32:7,0:0}
    chart=region(p,1,4,18,9)
    palette.update(dict.fromkeys(range(97,127),1))
    expected=tuple(bytes(palette[tile] for tile in row) for row in chart)
    assert map_attributes(p,1,4,18,9)==expected
    assert [map_attributes(p)[3][x] for x in (0,6,13)]==[4,2,3]

def measure_map_move(emulator, expected, attrs):
    """Measure the whole completed 20x18 tilemap, not the first changed row."""
    emulator.button_press("down")
    for frame in range(1, 31):
        emulator.tick(1, render=False)
        if frame == 2:
            emulator.button_release("down")
        assert_speed(emulator)
        if region(emulator, 0, 0, 20, 18) == expected and map_attributes(emulator)==attrs:
            emulator.button_release("down")
            emulator.tick(3, render=False)
            return frame
    emulator.button_release("down")
    raise AssertionError("Complete map cursor redraw exceeded 30 frames")


def check_map(emulator, out, planner):
    layout = read_map_layout(emulator, planner)
    open_hub_option(emulator, "GALAXY MAP")
    rows = screen_lines(emulator)
    assert rows[2] == "GALAXY MAP SEL: View" and all(
        label in rows[3] for label in ("Here", "Range", "Target")
    ), rows
    assert bytes(emulator.memory[0,0x9800:0x9814]) == bytes(range(181,201))
    assert map_attributes(emulator)[17] == bytes(20)
    metrics = re.fullmatch(r"Routes:(\d+)  F:(\d+)/(\d+)", rows[13])
    assert metrics is not None, rows
    routes, fuel, tank = map(int, metrics.groups())
    assert routes > 0 and 0 < fuel <= tank, rows
    assert_route_overlay(emulator, layout)
    assert_chart_colors(emulator)
    if routes > 1:
        first = region(emulator, 0, 0, 20, 18)
        press(emulator, "down")
        remembered = screen_lines(emulator)
        assert remembered[14] != rows[14], remembered
        assert_route_overlay(emulator, layout)
        expected = region(emulator, 0, 0, 20, 18)
        attrs=map_attributes(emulator)
        assert_chart_colors(emulator)
        partial_pixels = emulator.screen.image.convert("RGB").tobytes()
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        assert region(emulator, 0, 0, 20, 18) == expected, "Partial/full tile maps differ"
        assert map_attributes(emulator)==attrs,"Partial/full attributes differ"
        assert emulator.screen.image.convert("RGB").tobytes() == partial_pixels, "Partial/full pixels differ"
        press(emulator, "up")
        assert region(emulator, 0, 0, 20, 18) == first
        frames = measure_map_move(emulator, expected, attrs)
        print(f"Complete normal-speed map cursor redraw: {frames} frames", flush=True)
        assert frames <= 12, frames
        for _ in range(min(routes, 8)):
            assert_route_overlay(emulator, layout)
            press(emulator, "down")
    for _ in range(routes):
        rows = screen_lines(emulator)
        if rows[15].startswith("Fuel:"):
            cost, remaining = map(int, re.findall(r"\d+", rows[15]))
            assert 0 < cost <= fuel and remaining == fuel - cost, rows
            break
        assert re.fullmatch(r"Wormhole: \d+ cr", rows[15]), rows
        press(emulator, "down")
    else:
        raise AssertionError("Fresh galaxy had no direct route to exercise fuel telemetry")
    emulator.screen.image.save(out / "navigator-route-instrument.png")
    press(emulator, "a")
    assert f"Fuel cost: {cost}" in screen_lines(emulator), "Navigator differs from warp fuel cost"
    warp_attrs=map_attributes(emulator)
    assert warp_attrs[0]==warp_attrs[3]==warp_attrs[10]==bytes([1])*20
    assert warp_attrs[2]==warp_attrs[11]==bytes([2])*20
    assert warp_attrs[8]==bytes([2])*15+bytes([6])*5
    assert warp_attrs[17]==bytes([7])*20
    assert all(212<=t<=220 for t in region(emulator,15,8,5,1)[0]),"Fuel gauge missing"
    assert screen_lines(emulator)[17]=="A: Warp B: Back"
    emulator.screen.image.save(out / "navigator-voyage-instrument.png")
    press(emulator, "select")
    rows = screen_lines(emulator)
    assert rows[2].startswith("AVG: ") and rows[3] == "Resources unknown" and rows[4] == "Average price (est.)", rows
    assert "Water" in rows[5] and "Robots" in rows[14], rows
    average_attrs=map_attributes(emulator)
    assert average_attrs[2]==bytes([1])*20 and average_attrs[4]==average_attrs[15]==bytes([2])*20
    assert all(not any(average_attrs[y][1:]) for y in range(5,15)),"Estimates must stay neutral"
    assert [a[0] for a in average_attrs[5:15]]==[2,3,3,3,2,4,5,4,6,4]
    assert [r[0] for r in region(emulator,0,5,1,10)]==list(range(226,236))
    assert rows[17]=="A: Compare B: Back" and average_attrs[17]==bytes([7])*20
    emulator.screen.image.save(out / "destination-average-prices.png")
    press(emulator, "a")
    assert "Vs local buy (est.)" in screen_lines(emulator)
    press(emulator, "b")
    assert f"Fuel cost: {cost}" in screen_lines(emulator)
    assert map_attributes(emulator)==warp_attrs,"Average Prices leaked attributes into warp confirmation"


def check_tech_view(rom,planner,directory):
    local=directory/"navigator-tech.gbc"
    shutil.copyfile(rom,local)
    p=boot(local)
    try:
        press(p,"start",settle=6000)
        snapshot=bytes(p.memory[0,0xA000:0xBFFF])+bytes([p.memory[0,0xBFFF]])
        layout=[]
        for line in subprocess.check_output([planner.resolve(),"--map-tech"],input=snapshot).decode().splitlines():
            name,x,y,near,tech=line.split()
            layout.append((name,int(x)-1,int(y)-4,int(near),int(tech)))
        open_hub_option(p,"GALAXY MAP")
        original=screen_lines(p)
        assert original[2]=="GALAXY MAP SEL: View"
        press(p,"select")
        assert screen_lines(p)[2]=="TECH LEVEL SEL: View"
        legend=region(p,0,3,18,1)[0]
        assert [legend[2*i+1] for i in range(8)]==[ord(str(i))-32 for i in range(8)]
        assert [legend[2*i] for i in range(8)]==[206+i%2 for i in range(8)]
        assert [map_attributes(p)[3][2*i] for i in range(8)]==[1+i//2 for i in range(8)]
        assert len({p.screen.image.convert("RGB").getpixel((16*i+3,26)) for i in range(8)})==8
        for _ in range(2):
            chart=region(p,1,4,18,9)
            colors=map_attributes(p,1,4,18,9)
            known=mixed=far=0
            for y,row in enumerate(chart):
                for x,tile in enumerate(row):
                    if tile not in (208,209,204,205,206,207):continue
                    near=tile in (209,206,207)
                    levels={e[4] for e in layout if e[1:3]==(x,y) and e[3]==near}
                    assert levels,(x,y,tile)
                    if len(levels)==1:
                        tech=next(iter(levels))
                        assert colors[y][x]==1+tech//2 and tile==204+2*near+tech%2,(x,y,tile,levels)
                        known+=1;far+=not near
                    else:
                        assert colors[y][x]==5 and tile==(209 if near else 208),(x,y,tile,levels)
                        mixed+=1
            assert known and far and mixed,(known,far,mixed)
            press(p,"down")
        p.screen.image.save("build/smoke/navigator-tech-eight-colors.png")
        tiles=region(p,0,0,20,18)
        attrs=map_attributes(p)
        pixels=p.screen.image.convert("RGB").tobytes()
        press(p,"a")
        assert screen_lines(p)[3].startswith("Target:")
        press(p,"b")
        assert region(p,0,0,20,18)==tiles and map_attributes(p)==attrs
        assert p.screen.image.convert("RGB").tobytes()==pixels
        press(p,"select")
        assert screen_lines(p)[2]==original[2]
        assert_chart_colors(p)
        press(p,"select");press(p,"b");open_hub_option(p,"GALAXY MAP")
        assert screen_lines(p)[2]==original[2]
        press(p,"b")
        assert bytes(p.memory[0,0xA000:0xBFFF])+bytes([p.memory[0,0xBFFF]])==snapshot
    finally:p.stop(save=False)
    print("PASS: all eight public technology levels, distant worlds, mixed cells, route reset, exact full/partial redraw and no save mutation")

def check_quest_navigation(build_rom,planner,directory):
    rom=directory/"quest-navigator.gbc"
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--quest-navigator"]))
    emulator=boot(rom)
    try:
        press(emulator,"a",settle=1200)
        layout=read_map_layout(emulator,planner)
        snapshot=bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])
        open_hub_option(emulator,"GALAXY MAP")
        assert screen_lines(emulator)[16]=="U/D All  L/R Quest"
        press(emulator,"right")
        first=screen_lines(emulator)
        assert first[14] in ("Japori","Utopia") and first[17]=="A: Warp Quest B: Back",first
        chart=region(emulator,1,4,18,9)
        dx,dy,reachable,_=layout["Daled"]
        assert not reachable and chart[dy][dx]==ord("Q")-32,chart
        assert_chart_colors(emulator)
        assert map_attributes(emulator,1,4,18,9)[dy][dx]==7
        assert map_attributes(emulator)[14]==bytes([7])*20
        assert map_attributes(emulator)[17] == bytes(7)+bytes([7])*5+bytes(8)
        emulator.screen.image.save("build/smoke/navigator-quest-colors.png")
        marks={(x,y) for y,row in enumerate(chart) for x,tile in enumerate(row) if tile==ord("Q")-32}
        assert marks <= {layout[name][:2] for name in ("Japori","Utopia","Daled")},marks
        press(emulator,"right")
        second=screen_lines(emulator)
        assert {first[14],second[14]}=={"Japori","Utopia"},second
        press(emulator,"left")
        assert screen_lines(emulator)==first
        partial=region(emulator,0,0,20,18)
        colors=map_attributes(emulator)
        pixels=emulator.screen.image.convert("RGB").tobytes()
        press(emulator,"b")
        open_hub_option(emulator,"GALAXY MAP")
        assert region(emulator,0,0,20,18)==partial
        assert map_attributes(emulator)==colors and emulator.screen.image.convert("RGB").tobytes()==pixels
        press(emulator,"a")
        rows=screen_lines(emulator)
        assert rows[10 if rows[5]=="Police/Pirates base" else 6]=="KNOWN QUEST TARGET"
        press(emulator,"b")
        press(emulator,"b")
        assert bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])==snapshot
    finally:
        emulator.stop(save=False)
    print("PASS: only known quest markers, reachable quest shortcuts, distant marker, full/partial equality, no mutation")


def check_voyage_fees(build_rom,planner,directory):
    rom=directory/"voyage-fees.gbc"
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--voyage-fee-preview"]))
    emulator=boot(rom)
    try:
        press(emulator,"a",settle=1200)
        snapshot=bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])
        open_hub_option(emulator,"GALAXY MAP")
        assert screen_lines(emulator)[15]=="Wormhole: 50 cr"
        press(emulator,"a")
        rows=screen_lines(emulator)
        assert rows[11]=="Cash charge: 56" and rows[9]=="Wormhole: 50 cr",rows
        assert rows[13]=="Interest: 10" and rows[14]=="Debt added: 4",rows
        assert map_attributes(emulator)[13]==map_attributes(emulator)[14]==bytes([4])*20
        assert region(emulator,15,8,5,1)==[[212]*5]
        assert rows[17]=="A: Warp B: Back"
        emulator.screen.image.save("build/smoke/navigator-wormhole-fees.png")
        press(emulator,"select")
        press(emulator,"b")
        assert screen_lines(emulator)==rows
        press(emulator,"b")
        press(emulator,"b")
        assert screen_lines(emulator)[3]=="Credits: 56"
        assert bytes(emulator.memory[0,0xA000:0xBFFF])+bytes([emulator.memory[0,0xBFFF]])==snapshot
    finally:
        emulator.stop(save=False)
    print("PASS: known wormhole fee, cash charge, interest, debt growth and read-only navigation")


def check_blocked_voyage(build_rom,planner,directory,fixture,warning,hint):
    rom=directory/(fixture[2:]+".gbc")
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output([planner.resolve(),fixture]))
    p=boot(rom)
    try:
        press(p,"a",settle=1200)
        from emulator_interrupted_save import cartridge
        before=cartridge(p)
        open_hub_option(p,"GALAXY MAP")
        press(p,"a")
        rows=screen_lines(p)
        assert rows[13]==warning and rows[17]=="B: Back",rows
        assert rows[11]=="Need cash: 50" and rows[14]==hint,rows
        assert map_attributes(p)[13]==bytes([5])*20
        p.screen.image.save("build/smoke/"+fixture[2:]+".png")
        press(p,"a",settle=1200)
        assert screen_lines(p)==rows and cartridge(p)==before
    finally:
        p.stop(save=False)


def check_known_resource(build_rom, planner, directory):
    rom=directory/"known-resource.gbc"
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(
        subprocess.check_output([planner.resolve(),"--average-resource"])
    )
    emulator=boot(rom)
    try:
        press(emulator,"a",settle=1200)
        press(emulator,"select")
        assert screen_lines(emulator)[9]=="R: Sweetwater oceans",screen_lines(emulator)
        press(emulator,"b")
        open_hub_option(emulator,"GALAXY MAP")
        press(emulator,"a")
        press(emulator,"select")
        rows=screen_lines(emulator)
        assert rows[3]=="R: Sweetwater oceans" and rows[4]=="Average price (est.)",rows
        assert rows[16:]==["Free bays: 12","A: Compare B: Back"],rows
        average=rows
        press(emulator,"a")
        rows=screen_lines(emulator)
        assert rows[3]=="R: Sweetwater oceans" and rows[4]=="Vs local buy (est.)",rows
        assert rows[16:]==["Free bays: 12","A: Compare B: Back"],rows
        # Rapid toggles must erase old signs and digits in every row.
        for key,expected in (("left",average),("right",rows),("a",average)):
            press(emulator,key,settle=3)
            assert screen_lines(emulator)==expected,("price toggle",key,screen_lines(emulator))
    finally:
        emulator.stop(save=False)
    print("PASS: explored resources named in both price modes and port report; unknown targets covered separately")


def check_unquoted_sale(build_rom, planner, directory):
    rom = directory / "unquoted-sale.gbc"
    shutil.copyfile(build_rom, rom)
    rom.with_suffix(".gbc.ram").write_bytes(
        subprocess.check_output([planner.resolve(), "--market-unquoted-good"])
    )
    emulator = boot(rom)
    try:
        press(emulator, "a", settle=520)
        open_hub_option(emulator, "MARKET")
        press(emulator, "right")
        press(emulator, "up")
        before = screen_lines(emulator)
        assert before[2].startswith("SELL") and before[13].startswith(">"), before
        assert re.search(r"Robots +-- +1$", before[13]), before
        press(emulator, "a")
        after = screen_lines(emulator)
        assert after == before, "A opened a quantity screen for unquoted Robots"
        assert after[16] == "No local quote", after
        credits = int(after[2].split(":")[-1])
        press(emulator, "select")
        assert screen_lines(emulator)[3] == "Dump: Robots"
        assert re.match(r"^Price: 15\b", screen_lines(emulator)[5]), screen_lines(emulator)
        press(emulator, "b")
        assert screen_lines(emulator) == after
        press(emulator, "select")
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert int(rows[2].split(":")[-1]) == credits - 15, rows
        assert re.search(r"Robots +-- +0$", rows[13]), rows

        press(emulator, "down")
        rows = screen_lines(emulator)
        credits = int(rows[2].split(":")[-1])
        price, owned = map(int, rows[4].split()[-2:])
        assert price > 0 and owned == 1, rows
        press(emulator, "a")
        assert screen_lines(emulator)[3] == "Sell: Water"
        press(emulator, "a", settle=520)
        rows = screen_lines(emulator)
        assert int(rows[2].split(":")[-1]) == credits + price, rows
        assert int(rows[4].split()[-1]) == 0, rows
    finally:
        emulator.stop(save=False)
    print("PASS: unquoted sale blocked, paid disposal and quoted sale succeed")


def check_wreck_jettison(build_rom, planner, directory):
    rom = directory / "wreck-jettison.gbc"
    shutil.copyfile(build_rom, rom)
    rom.with_suffix(".gbc.ram").write_bytes(
        subprocess.check_output([planner.resolve(), "--wreck-jettison"])
    )
    emulator = boot(rom)
    try:
        press(emulator, "a", settle=1200)
        assert "SPACE ENCOUNTER" in screen_lines(emulator)
        wreck=screen_lines(emulator)
        press(emulator,"select")
        assert screen_lines(emulator)==wreck,"Attack shortcut accepted when not offered"
        press(emulator, "down")
        press(emulator, "down")
        assert "> JETTISON CARGO" in screen_lines(emulator)
        press(emulator, "a")
        assert "Jettison: Furs" in screen_lines(emulator)
        press(emulator, "b")
        assert "> JETTISON CARGO" in screen_lines(emulator)
        press(emulator, "a")
        assert "Owned: 15" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert any(x in rows for x in ("Cargo jettisoned", "Caught littering")), rows
        press(emulator, "up")
        assert "> SALVAGE HOLD" in screen_lines(emulator)
        assert "Water" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        rows = screen_lines(emulator)
        assert "Gnat 15/15 bays" in rows and "Credits: 1000" in rows, rows
        open_hub_option(emulator, "MARKET")
        press(emulator, "right")
        rows = screen_lines(emulator)
        assert int(rows[4].split()[-1]) == 1 and int(rows[5].split()[-1]) == 14, rows
        assert rows[14].split("!")[0] == "Water", "Encounter cargo selection leaked into market cursor"
    finally:
        emulator.stop(save=False)
    print("PASS: full-hold wreck jettison, cancel, salvage and cargo counts")


def check_boarding(build_rom, planner, directory):
    rom = directory / "boarding-full.gbc"
    shutil.copyfile(build_rom, rom)
    rom.with_suffix(".gbc.ram").write_bytes(
        subprocess.check_output([planner.resolve(), "--boarding-full"])
    )
    emulator = boot(rom)
    try:
        press(emulator, "a", settle=1200)
        press(emulator, "down")
        press(emulator, "down")
        assert "> BOARD FOR CARGO" in screen_lines(emulator)
        press(emulator, "a")
        assert any("JETTISON CARGO" in x for x in screen_lines(emulator))
        press(emulator, "down")
        press(emulator, "a")
        assert "Jettison: Furs" in screen_lines(emulator)
        press(emulator, "up")
        press(emulator, "a", settle=1200)
        # When the hold gains room, the plunder action appears above jettison.
        rows = screen_lines(emulator)
        assert "> TAKE CARGO" in rows, rows
        # The pirate has Water and Blasters. With space available, we
        # must still be able to select either of our own goods to dump.
        press(emulator, "down")
        press(emulator, "right")
        press(emulator, "a")
        assert "Jettison: Food" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "up")
        press(emulator, "a")
        assert "Take: Blasters" in screen_lines(emulator), screen_lines(emulator)
        press(emulator, "right")
        press(emulator, "a", settle=1200)
        # Mid-voyage progress remains in RAM until an arrival or explicit save.
        press(emulator, "start", settle=1200)
        emulator.stop(save=True)
        emulator = boot(rom)
        press(emulator, "a", settle=1200)
        press(emulator, "b", settle=1200)
        rows = screen_lines(emulator)
        assert "Gnat 15/15 bays" in rows and "Credits: 1000" in rows, rows
        open_hub_option(emulator, "MARKET")
        press(emulator, "right")
        rows = screen_lines(emulator)
        assert [int(rows[i].split()[-1]) for i in (5, 6, 9)] == [12, 1, 2], rows
    finally:
        emulator.stop(save=False)
    print("PASS: full-hold boarding, jettison, selected plunder, and cold resume")


def check_singularity_skip(build_rom, planner, directory):
    rom = directory / "singularity-skip.gbc"
    shutil.copyfile(build_rom, rom)
    rom.with_suffix(".gbc.ram").write_bytes(
        subprocess.check_output([planner.resolve(), "--campaign-experiment-reward"])
    )
    emulator = boot(rom)
    try:
        press(emulator, "a", settle=1200)
        press(emulator, "select")
        press(emulator, "a")
        assert "EXPERIMENT STOPPED" in screen_lines(emulator)
        press(emulator, "a", settle=1200)
        assert "Event completed" in screen_lines(emulator)
        press(emulator, "b")
        press(emulator, "b")
        open_hub_option(emulator, "GALAXY MAP")
        press(emulator, "select")
        first = screen_lines(emulator)
        layout = read_map_layout(emulator, planner)
        assert first[16] == "U/D: 1    L/R: 10" and first[17] == "A: Jump B: Back", first
        assert_route_overlay(emulator, layout)
        press(emulator, "right")
        tenth = screen_lines(emulator)
        assert_route_overlay(emulator, layout)
        assert tenth[14] != first[14]
        press(emulator, "left")
        assert screen_lines(emulator) == first
        for _ in range(10):
            press(emulator, "down")
        assert screen_lines(emulator) == tenth
        # Reversibility also holds after many skips across the world-index wrap.
        for _ in range(12):
            press(emulator, "right")
            assert_route_overlay(emulator, layout)
        for _ in range(12):
            press(emulator, "left")
            assert_route_overlay(emulator, layout)
        assert screen_lines(emulator) == tenth
        press(emulator, "a")
        assert "Use singularity?" in screen_lines(emulator)
        press(emulator, "b")
        assert screen_lines(emulator) == tenth
    finally:
        emulator.stop(save=False)
    print("PASS: singularity skips ten legal destinations without committing travel")


def check_map_header_width(build_rom,planner,directory):
    """Exercise the legal worst case without inventing a trackable world."""
    rom=directory/"map-header-width.gbc"
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--map-header-width"]))
    p=boot(rom)

    def banks():
        return tuple(bytes(p.memory[b,0xa000:0xbfff])+bytes([p.memory[b,0xbfff]])
                     for b in range(4))

    def galaxy_header(view):
        rows=screen_lines(p)
        assert rows[1]=="T: Gemulon".ljust(14)+f"{distance} pc" and rows[2]==view,rows
        assert map_attributes(p)[1]==bytes([7])*20

    try:
        press(p,"a",settle=1200)
        initial=banks()
        coords=subprocess.check_output([planner.resolve(),"--quest-coordinates"],
                                       input=initial[0]).decode().splitlines()
        assert len(coords)==2 and coords[0].startswith("HOME ") and coords[1].startswith("Gemulon "),coords
        hx,hy=map(int,coords[0].split()[1:])
        gx,gy=map(int,coords[1].split()[1:])
        sq=(hx-gx)**2+(hy-gy)**2
        distance=isqrt(sq)
        distance+=sq>distance*(distance+1)
        assert 100<=distance<=187,distance
        press(p,"select");press(p,"right");press(p,"select")
        assert "TRACK DESTINATION" in screen_lines(p)
        for _ in range(9):
            if "> Gemulon" in screen_lines(p):break
            press(p,"down")
        else:raise AssertionError(screen_lines(p))
        press(p,"a")
        assert "QUEST LOG" in screen_lines(p)
        press(p,"b");press(p,"b")
        open_hub_option(p,"GALAXY MAP")
        for mode,view in (("route","GALAXY MAP SEL: View"),("tech","TECH LEVEL SEL: View")):
            if mode=="tech":press(p,"select")
            galaxy_header(view)
            p.screen.image.save(f"build/smoke/navigator-header-width-{mode}.png")
            press(p,"down")
            galaxy_header(view)
            before=(region(p,0,0,20,18),map_attributes(p),p.screen.image.convert("RGB").tobytes())
            press(p,"start")
            # The full goal and independent distance use the thin font.
            # Columns 10..13 are normal blank tiles from the row clear,
            # not thin-font spaces within either text run.
            expected="T: Gemulon".ljust(14)+f"{distance} pc"
            assert len(expected)==20 and expected[10:14]=="    "
            thin_base=0 if os.environ.get("ST_LOCAL_RESIDENT_FONT_TEST")=="1" else 96
            tiles=[thin_base+ord(c)-32 for c in expected]
            tiles[10:14]=[0]*4
            actual=region(p,0,1,20,1)
            assert actual==[tiles],(expected,tiles,actual)
            assert map_attributes(p)[1]==bytes([4])*20
            p.screen.image.save(f"build/smoke/navigator-header-width-local-{mode}.png")
            press(p,"start")
            galaxy_header(view)
            assert (region(p,0,0,20,18),map_attributes(p),p.screen.image.convert("RGB").tobytes())==before
            assert not p.memory[0xff40]&2
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert not p.memory[0xff40]&2 and banks()==initial
    finally:p.stop(save=False)
    print("PASS: longest legal chart headers, three-digit distance, both views, no SRAM writes",flush=True)


def check_local_chart(build_rom,planner,directory):
    rom=directory/"local-chart.gbc"
    shutil.copyfile(build_rom,rom)
    rom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--quest-navigator"]))
    p=boot(rom)
    def banks():
        return tuple(bytes(p.memory[b,0xa000:0xbfff])+bytes([p.memory[b,0xbfff]]) for b in range(4))
    def snapshot():
        p.tick(1)
        return (region(p,0,0,20,18),map_attributes(p),p.screen.image.convert("RGB").tobytes())
    def local_rows():
        def decode(tile):
            if 191<=tile<217:return chr(ord("A")+tile-191)
            if 96<=tile<191:return chr(32+tile-96)
            if 217<=tile<225:return str(tile-217)
            return chr(tile+32)
        return ["".join(decode(tile) for tile in row).strip()
                for row in region(p,0,0,20,18)]
    def local_entry():
        p.button_press("start")
        for frames in range(1,61):
            p.tick(1,render=False)
            if frames==2:p.button_release("start")
            assert_speed(p)
            rows=local_rows()
            if rows[0].startswith("NAV / LOCAL") and rows[17] in ("U/D Pick A:Go B:Port","B: PORT"):
                p.button_release("start");p.tick(4)
                return frames
        p.button_release("start")
        raise AssertionError(("local chart entry exceeded 60 frames",screen_lines(p)))
    try:
        press(p,"a",settle=1200)
        initial=banks()
        data=subprocess.check_output([planner.resolve(),"--local-coordinates"],input=initial[0]).decode().splitlines()
        _,home,hx,hy,fuel,tank=data[0].split()
        hx,hy,fuel,tank=map(int,(hx,hy,fuel,tank))
        scale=3 if tank<=14 else 2
        assert tank==14 and scale==3
        points={}
        metadata={}
        def decode_points(rows,hx,hy,scale):
            points,metadata={},{}
            for item in rows[1:]:
                name,x,y,near,tech,gov=item.split(maxsplit=5)
                points[name]=(72+scale*(int(x)-hx),52+scale*(int(y)-hy),int(near))
                metadata[name]=(int(tech),gov)
            return points,metadata
        points,metadata=decode_points(data,hx,hy,scale)
        assert len(points)==120
        press(p,"select");press(p,"right");press(p,"select")
        assert "TRACK DESTINATION" in screen_lines(p)
        assert any("Utopia" in s for s in screen_lines(p))
        for _ in range(9):
            if "> Daled" in screen_lines(p):break
            press(p,"down")
        else:raise AssertionError(screen_lines(p))
        press(p,"a")
        assert "QUEST LOG" in screen_lines(p)
        press(p,"b");press(p,"b")
        open_hub_option(p,"GALAXY MAP")
        assert screen_lines(p)[2]=="GALAXY MAP SEL: View",screen_lines(p)
        assert screen_lines(p)[1]=="T: Daled".ljust(15)+"97 pc",screen_lines(p)
        layout=read_map_layout(p,planner)
        dx,dy,_,_=layout["Daled"]
        assert region(p,1,4,18,9)[dy][dx]==225
        assert map_attributes(p,1,4,18,9)[dy][dx]==7
        original=snapshot()
        frames=local_entry()
        assert local_rows()[1]=="T: Daled".ljust(15)+"97 pc",local_rows()
        attrs=map_attributes(p,1,2,18,13)
        assert all(row==bytes([14])*18 for row in attrs),attrs
        img=p.screen.image.convert("RGB")
        # All actual rendered RGB centers, OBJ palette families and
        # admission priorities are checked against the independent save
        # planner. One slot/scanline is reserved for the white reticle.
        def verify_markers():
            used=[0]*104
            expected=[]
            for group in range(3):
                for name,(x,y,reachable) in points.items():
                    priority=0 if name==home else 1 if reachable else 2
                    if priority!=group or len(expected)==39:continue
                    if not (4<=x<140 and 4<=y<100):continue
                    if any(v>=9 for v in used[y-4:y+4]):continue
                    for yy in range(y-4,y+4):used[yy]+=1
                    tech,gov=metadata[name]
                    tile=242+tech%2 if name==home else 240+tech%2 if reachable else 244
                    expected.append((name,bytes([y+28,x+12,tile,tech//2])))
            visible=[bytes(p.memory[0xfe00+i*4:0xfe04+i*4]) for i in range(1,40)
                     if 8<p.memory[0xfe00+i*4]<160 and 0<p.memory[0xfe01+i*4]<168]
            assert visible==[v for _,v in expected],(visible,expected)
            assert max(used)<=9
            hues=(((24,15,9),(31,23,19),(12,7,5)),
                  ((13,24,14),(22,31,21),(6,12,7)),
                  ((9,21,28),(21,28,31),(5,10,14)),
                  ((24,14,29),(31,24,31),(12,7,15)))
            image=p.screen.image.convert("RGB")
            for name,_ in expected:
                x,y,reachable=points[name]
                tech,_=metadata[name]
                expected_rgb=tuple(v*8 for v in hues[tech//2][tech%2 if reachable or name==home else 2])
                assert image.getpixel((x+8,y+16))==expected_rgb,(name,tech,expected_rgb,image.getpixel((x+8,y+16)))
                if not reachable and name!=home:
                    # No asymmetric bottom/right pixels in the far dot.
                    # No two generated world coordinates are adjacent.
                    actual={(dx,dy) for dx in (-1,0,1) for dy in (-1,0,1)
                            if image.getpixel((x+8+dx,y+16+dy))==expected_rgb}
                    assert actual=={(0,0)},(name,actual)
            # Every reachable world within the safe chart is admitted
            # for these fixtures, independent of the current selection.
            assert all(any(name==n for n,_ in expected) for name,(x,y,near) in points.items()
                       if near and 4<=x<140 and 4<=y<100)
            selected=local_rows()[15].split()[0].lstrip("*")
            if selected in points:
                x,y,reachable=points[selected]
                assert reachable
                tech,gov=metadata[selected]
                assert local_rows()[16]==f"T{tech} {gov}",local_rows()
                if 4<=x<140 and 4<=y<100:
                    quest=local_rows()[15].startswith("*")
                    assert bytes(p.memory[0xfe00:0xfe04])==bytes([y+28,x+12,254 if quest else 255,15])
                    # Both selections have centered white L corners.
                    # A selected quest also keeps two gold pixels in
                    # each cardinal direction, separated by dark gaps.
                    expected_white={(sx*3,sy*3) for sx in (-1,1) for sy in (-1,1)}
                    expected_white|={(sx*2,sy*3) for sx in (-1,1) for sy in (-1,1)}
                    expected_white|={(sx*3,sy*2) for sx in (-1,1) for sy in (-1,1)}
                    actual_white={(dx,dy) for dy in range(-4,5) for dx in range(-4,5)
                                  if image.getpixel((x+8+dx,y+16+dy))==(248,248,232)}
                    assert actual_white==expected_white,(selected,actual_white,expected_white)
                    if quest:
                        gaps={(sx*3,sy) for sx in (-1,1) for sy in (-1,1)}
                        gaps|={(sx,sy*3) for sx in (-1,1) for sy in (-1,1)}
                        gaps|={(sx*2,sy*2) for sx in (-1,1) for sy in (-1,1)}
                        for dx,dy in gaps:
                            assert image.getpixel((x+8+dx,y+16+dy))==(8,32,72),(selected,dx,dy)
                        expected_gold={(dx,dy) for radius in (3,4)
                                       for dx,dy in ((-radius,0),(radius,0),(0,-radius),(0,radius))}
                        actual_gold={(dx,dy) for dy in range(-4,5) for dx in range(-4,5)
                                     if image.getpixel((x+8+dx,y+16+dy))==(248,208,72)}
                        assert actual_gold==expected_gold,(selected,actual_gold,expected_gold)
                else:assert p.memory[0xfe00]==0
            assert bytes(p.memory[1,0x8fe0:0x9000])==bytes([
                0,0,119,99,99,65,65,0,0,0,65,0,99,65,119,99,
                0,0,99,99,65,65,0,0,0,0,0,0,65,65,99,99])
            assert bytes(p.memory[0,0x8f40:0x8f50])==bytes([0]*8+[8,8]+[0]*6)
            return expected
        verify_markers()
        x,y,_=points["Japori"]
        gold=(248,208,72)
        assert img.getpixel((x+8-4,y+16))==gold
        # Inspect the actual background bits as the cursor may cover a
        # corner. BG pattern address follows LCDC's signed/unsigned mode.
        def pixel_index(x,y):
            tile=p.memory[0,0x9800+(2+y//8)*32+1+x//8]
            if p.memory[0xff40]&0x10:
                addr=0x8000+tile*16
            else:
                addr=0x9000+(tile if tile<128 else tile-256)*16
            lo,hi=p.memory[1,addr+2*(y%8):addr+2*(y%8)+2]
            bit=7-x%8
            return ((lo>>bit)&1)|(((hi>>bit)&1)<<1)
        for name in ("Japori","Utopia"):
            x,y,reachable=points[name]
            assert 4<=x<140 and 4<=y<100 and reachable
            assert pixel_index(x,y)==2,(name,x,y)
            assert all(pixel_index(x+dx,y+dy)==3 for dx in (-3,3) for dy in (-3,3)),name
            assert all(pixel_index(x+dx,y+dy)==3 for dx,dy in ((-2,-3),(2,-3),(-3,2),(3,2))),name
            assert all(pixel_index(x+dx,y+dy)==3 for dx,dy in ((-4,0),(4,0),(0,-4),(0,4),(-2,-2),(2,2))),name
        ids=region(p,1,2,18,13)
        assert sum(row.count(234) for row in ids)>30,"Sparse raster did not use shared blank tile"
        assert bytes(p.memory[1,0x9800+12:0x9800+20])==bytes([2])*8
        assert all(p.memory[0,0x9800+(2+y)*32]==235 and p.memory[0,0x9800+(2+y)*32+19]==235 for y in range(13))
        # Use the canonical source, independently of the packed C atlas.
        # Check both actual HUD VRAM patterns and proportional chart labels.
        import json
        source=(Path(__file__).resolve().parent/"ui_glyphs.mjs").read_text()
        def glyphs(name):
            start=source.index("{",source.index("export const "+name))
            end=source.index("\n};",start)
            return json.loads(source[start:end+2])
        font=glyphs("CONSOLE_GLYPHS")
        headings=glyphs("HEADING_GLYPHS")
        # Audit all packed names, not just the handful visible in this
        # fixture, independently from the JS generator and C renderer.
        import re
        packed_source=(Path(__file__).resolve().parent.parent/"src/local_chart_font.h").read_text()
        def table(name):
            start=packed_source.index("{",packed_source.index(name+"["))
            end=packed_source.index("};",start)
            return [int(v) for v in re.findall(r"\d+",re.sub(r"/\*.*?\*/","",packed_source[start+1:end]))]
        widths=table("label_widths")
        offsets=table("label_offsets")
        masks=table("label_pixels")
        assert len(widths)==len(offsets)==120
        end=0
        for index,name in enumerate(points):
            width=sum(len(font[ch][0])+1 for ch in name)-1
            stride=(width+7)//8
            expected=[0]*(stride*7)
            x=0
            for ch in name:
                for y,line in enumerate(font[ch]):
                    for k,bit in enumerate(line):
                        if bit=="1":expected[y*stride+(x+k)//8]|=128>>((x+k)%8)
                x+=len(font[ch][0])+1
            assert widths[index]==width and offsets[index]==end,name
            assert masks[end:end+len(expected)]==expected,name
            end+=len(expected)
        assert end==len(masks)
        def read_pattern(tile):
            addr=0x8000+tile*16 if p.memory[0xff40]&0x10 else 0x9000+(tile if tile<128 else tile-256)*16
            return bytes(p.memory[0,addr:addr+16])
        def expected_pattern(rows,yoffset):
            data=[]
            for y in range(8):
                line=rows[y-yoffset] if 0<=y-yoffset<len(rows) else ""
                value=int(line,2)<<(8-len(line)-(8-len(line))//2) if line else 0
                data.extend((value,value))
            return bytes(data)
        thin_base=0 if os.environ.get("ST_LOCAL_RESIDENT_FONT_TEST")=="1" else 96
        for ch,rows in font.items():
            assert read_pattern(thin_base+ord(ch)-32)==expected_pattern(rows,1),ch
        # The slash is thin, unlike its neighboring heading letters.
        assert region(p,4,0,1,1)[0][0]==thin_base+ord("/")-32
        for ch in "ABCDEFGHIJKLMNOPQRSTUVWXYZ":
            assert read_pattern(191+ord(ch)-65)==expected_pattern(headings[ch],0),ch
        top=region(p,0,0,20,1)[0]
        assert top[0:3]==[204,191,212],top
        def verify_tech_key(known):
            assert region(p,5,1,8,1)[0]==list(range(217,225))
            expected=bytes([2]*5+[0,0,3,3,5,5,7,7]+[2]+[4 if known else 2]*6)
            assert map_attributes(p)[1]==expected
            hues=((24,15,9),(31,23,19),(13,24,14),(22,31,21),
                  (9,21,28),(21,28,31),(24,14,29),(31,24,31))
            image=p.screen.image.convert("RGB")
            for n,hue in enumerate(hues):
                pattern=expected_pattern(font[str(n)],1)
                packed=bytes(value if (i%2)==(n%2) else 0 for i,value in enumerate(pattern))
                assert read_pattern(217+n)==packed
                expected_rgb=tuple(value*8 for value in hue)
                for y in range(8):
                    for x in range(8):
                        if pattern[2*y]&(128>>x):
                            assert image.getpixel((40+n*8+x,8+y))==expected_rgb,(n,x,y)
        def has_label(name,ink):
            x,y,_=points[name]
            width=sum(len(font[ch][0])+1 for ch in name)-1
            positions=((x+7,y-3),(x-width-6,y-3),(x-width//2,y-13),(x-width//2,y+7))
            for lx,ly in positions:
                if lx<2 or ly<2 or lx+width>142 or ly+7>102:continue
                offset=0
                good=True
                for ch in name:
                    for ry,line in enumerate(font[ch]):
                        for k,bit in enumerate(line):
                            if bit=="1" and pixel_index(lx+offset+k,ly+ry)!=ink:
                                good=False
                    offset+=len(font[ch][0])+1
                if good:return True
            return False
        assert has_label(home,2),"Current system name missing from local raster"
        assert has_label("Japori",3) and has_label("Utopia",3),"Known nearby objective names missing"
        assert any(has_label(name,2) for name,(_,_,reachable) in points.items()
                   if reachable and name not in ("Japori","Utopia")), "No labeled ordinary destination"
        # Ring geometry is retained independently of the color overlays.
        if fuel:assert pixel_index(72+scale*fuel,52) in (1,2,3)
        assert sum(1 for y in range(16,120) for x in range(8,152)
                   if img.getpixel((x,y))==gold)>9
        p.screen.image.save("build/smoke/navigator-local-tracked.png")
        first=snapshot()
        press(p,"down")
        second=snapshot()
        assert second!=first,"No selectable local target change"
        press(p,"up")
        assert snapshot()==first
        p.button_press("down")
        for move in range(1,9):
            p.tick(1,render=False)
            if move==2:p.button_release("down")
            if region(p,0,0,20,18)==second[0] and map_attributes(p)==second[1]:
                p.button_release("down");p.tick(4)
                assert snapshot()==second
                break
        else:raise AssertionError("Local cursor exceeded eight frames")
        press(p,"up")
        assert snapshot()==first
        press(p,"a")
        assert screen_lines(p)[3].startswith("Target:")
        assert not p.memory[0xff40]&2,"Local sprite leaked into warp confirmation"
        press(p,"b")
        assert snapshot()==first
        press(p,"start")
        assert snapshot()==original and not p.memory[0xff40]&2
        press(p,"b")
        hub=screen_lines(p)
        assert hub[17] in HUB_FOOTERS,hub
        press(p,"b")
        assert snapshot()==first,"Direct B local entry differs from START map scale"
        press(p,"b")
        assert screen_lines(p)==hub and not p.memory[0xff40]&2
        assert banks()==initial,"Map browsing changed a career"
        press(p,"select");press(p,"right");press(p,"select")
        for _ in range(9):
            if "> Utopia" in screen_lines(p):break
            press(p,"down")
        else:raise AssertionError(screen_lines(p))
        press(p,"a");press(p,"b");press(p,"b")
        open_hub_option(p,"GALAXY MAP");local_entry()
        assert local_rows()[1].startswith("T: Utopia ") and local_rows()[1].endswith("pc")
        x,y,_=points["Utopia"]
        assert all(pixel_index(x+dx,y+dy)==3 for dx,dy in ((-5,0),(5,0),(0,-5),(0,5)))
        verify_markers()
        p.screen.image.save("build/smoke/navigator-local-objective.png")
        # Track and select the same nearby goal. The selected mask
        # must not erase the four extra tracked tips at radius five.
        for _ in range(3):
            if local_rows()[15].split()[0]=="*Utopia":break
            press(p,"right")
        else:raise AssertionError(("Tracked Utopia was not selectable",local_rows()))
        verify_markers()
        ux,uy,_=points["Utopia"]
        image=p.screen.image.convert("RGB")
        assert all(image.getpixel((8+ux+dx,16+uy+dy))==(248,208,72)
                   for dx,dy in ((-5,0),(5,0),(0,-5),(0,5)))
        selected_image=snapshot()
        press(p,"down")
        assert local_rows()[15].split()[0]!="*Utopia"
        # Leaving the goal restores the original gold square/diamond
        # without a stale white pixel or dark selection gap.
        image=p.screen.image.convert("RGB")
        for dy in range(-5,6):
            for dx in range(-5,6):
                if (max(abs(dx),abs(dy))==3 or abs(dx)+abs(dy)==4 or
                    (abs(dx)+abs(dy)==5 and (dx==0 or dy==0))):
                    assert image.getpixel((8+ux+dx,16+uy+dy))==(248,208,72),(dx,dy)
        press(p,"up")
        assert snapshot()==selected_image
        p.screen.image.save("build/smoke/navigator-local-tracked-selected.png")
        press(p,"b");press(p,"select");press(p,"right");press(p,"select");press(p,"select")
        press(p,"b");press(p,"b")
        open_hub_option(p,"GALAXY MAP");local_entry()
        assert local_rows()[1]=="Tech 01234567 *Quest"
        verify_tech_key(True)
        p.screen.image.save("build/smoke/navigator-local-clear.png")
        # A reachable quest is simultaneously gold and selected white.
        # The background star remains intact; the white/gold overlay
        # separates the colors with space pixels without a redraw.
        for _ in range(3):
            press(p,"right")
            selected=local_rows()[15].split()[0].lstrip("*")
            if selected in ("Utopia","Japori"):break
        else:raise AssertionError(("Quest shortcut did not select a nearby objective",local_rows()))
        assert local_rows()[15].startswith("*"+selected)
        x,y,reachable=points[selected]
        assert reachable
        verify_markers()
        image=p.screen.image.convert("RGB")
        for dx,dy in ((-3,-3),(3,-3),(-3,3),(3,3)):
            assert image.getpixel((8+x+dx,16+y+dy))==(248,248,232),"White quest corner missing"
        for dx,dy in ((-4,0),(4,0),(0,-4),(0,4)):
            assert image.getpixel((8+x+dx,16+y+dy))==(248,208,72),"Gold star tip hidden"
        assert pixel_index(x+3,y+3)==3
        p.screen.image.save("build/smoke/navigator-local-selected-quest.png")
        press(p,"a")
        assert "Target: "+selected==screen_lines(p)[3]
        press(p,"b")
        assert p.screen.image.convert("RGB").tobytes()==image.tobytes()
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert banks()==initial,"Local chart or tracking wrote SRAM"
        print(f"LOCAL_CHART entry {frames}f; cursor {move}f; exact relative coordinates, tracking, confirmation, no SRAM writes",flush=True)
    finally:p.stop(save=False)
    # Compare the same generated galaxy and starting tank without any
    # active missions. This is the ordinary trading map, not a cleared
    # tracker on a save that still has three active objectives.
    normalrom=directory/"local-trade-chart.gbc"
    shutil.copyfile(build_rom,normalrom)
    normalrom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--local-trade-chart"]))
    p=boot(normalrom)
    try:
        press(p,"a",settle=1200)
        initial=banks()
        q=subprocess.check_output([planner.resolve(),"--quest-coordinates"],input=initial[0]).decode().splitlines()
        assert len(q)==1 and q[0].startswith("HOME "),q
        data2=subprocess.check_output([planner.resolve(),"--local-coordinates"],input=initial[0]).decode().splitlines()
        assert data2==data,"Ordinary-trading comparison must preserve exact geometry and tank"
        open_hub_option(p,"GALAXY MAP")
        ordinaryframes=local_entry()
        assert local_rows()[1]=="Tech 01234567 + Warp"
        assert local_rows()[17]=="U/D Pick A:Go B:Port"
        verify_tech_key(False)
        # No hidden or artificially activated quest art anywhere in the
        # background. Every actual star still uses the true range color.
        assert all(pixel_index(x,y)!=3 for y in range(104) for x in range(144))
        for name,(x,y,reachable) in points.items():
            if 0<=x<144 and 0<=y<104:
                assert pixel_index(x,y)==(2 if reachable or name==home else 1),(name,x,y)
        verify_markers()
        p.screen.image.save("build/smoke/navigator-local-trading.png")
        first=snapshot()
        press(p,"down")
        verify_markers()
        assert snapshot()!=first
        p.screen.image.save("build/smoke/navigator-local-trading-next.png")
        press(p,"up")
        verify_markers()
        assert snapshot()==first
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert not p.memory[0xff40]&2 and banks()==initial
        print(f"LOCAL_CHART ordinary trading entry {ordinaryframes}f, technology hues, one cursor, no quest art or SRAM writes",flush=True)
    finally:p.stop(save=False)
    # Same galaxy and tank, less remaining fuel: gold goals outside
    # the ring stay visible. Neither U/D nor the quest shortcut may
    # select an unaffordable-by-fuel normal hop. Wormholes retain their
    # independent eligibility rule.
    lowrom=directory/"local-low-fuel-quest.gbc"
    shutil.copyfile(build_rom,lowrom)
    lowrom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--local-low-fuel-quest"]))
    p=boot(lowrom)
    try:
        press(p,"a",settle=1200)
        initial=banks()
        lowdata=subprocess.check_output([planner.resolve(),"--local-coordinates"],input=initial[0]).decode().splitlines()
        _,lowhome,lhx,lhy,lfuel,ltank=lowdata[0].split()
        assert (lowhome,int(lhx),int(lhy),int(lfuel),int(ltank))==(home,hx,hy,8,14)
        lowpoints,lowmeta=decode_points(lowdata,hx,hy,3)
        assert lowmeta==metadata and all(lowpoints[n][:2]==xy[:2] for n,xy in points.items())
        points=lowpoints
        out=[name for name in ("Utopia","Japori") if not points[name][2]]
        assert out,"Expected an ordinary quest beyond the reduced fuel radius"
        open_hub_option(p,"GALAXY MAP")
        local_entry()
        assert local_rows()[0].endswith("8/14pc")
        assert local_rows()[1]=="Tech 01234567 *Quest"
        verify_tech_key(True)
        for name in out:
            x,y,_=points[name]
            assert 4<=x<140 and 4<=y<100
            assert (x-72)**2+(y-52)**2>24**2
            assert pixel_index(x,y)==1
            assert all(pixel_index(x+dx,y+dy)==3 for dx,dy in ((-4,0),(4,0),(0,-4),(0,4)))
        p.screen.image.save("build/smoke/navigator-local-out-of-range-quest.png")
        # Walk a complete reachable-world cycle and exercise both
        # quest shortcuts. No travel is committed.
        for _ in range(sum(v[2] for v in points.values())+1):
            selected=local_rows()[15].split()[0].lstrip("*")
            assert selected not in out and points[selected][2],local_rows()
            press(p,"down")
        for key in ("left","right"):
            press(p,key)
            assert local_rows()[15].split()[0].lstrip("*") not in out
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert banks()==initial
        print("PASS: distant visible quests remain gold without becoming selectable warps",flush=True)
    finally:p.stop(save=False)
    # Same quest galaxy at the boundary: Utopia costs 12pc and
    # Japori 13pc. Select Utopia while Japori is just beyond the
    # circle. This is an actual controller-driven native capture.
    edgerom=directory/"local-edge-quest.gbc"
    shutil.copyfile(build_rom,edgerom)
    edgerom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--local-edge-quest"]))
    p=boot(edgerom)
    try:
        press(p,"a",settle=1200)
        initial=banks()
        edgedata=subprocess.check_output([planner.resolve(),"--local-coordinates"],input=initial[0]).decode().splitlines()
        _,edgehome,ehx,ehy,efuel,etank=edgedata[0].split()
        assert (edgehome,int(ehx),int(ehy),int(efuel),int(etank))==(home,hx,hy,12,14)
        edgepoints,edgemeta=decode_points(edgedata,hx,hy,3)
        assert edgemeta==metadata and all(edgepoints[n][:2]==xy[:2] for n,xy in points.items())
        points=edgepoints
        assert points["Utopia"][2] and not points["Japori"][2]
        x,y,_=points["Japori"]
        assert 36**2<(x-72)**2+(y-52)**2<=39**2
        open_hub_option(p,"GALAXY MAP")
        local_entry()
        assert local_rows()[0].endswith("12/14pc")
        press(p,"right")
        assert local_rows()[15].startswith("*Utopia"),local_rows()
        verify_markers()
        assert pixel_index(x,y)==1
        for dx,dy in ((-4,0),(4,0),(0,-4),(0,4)):
            assert pixel_index(x+dx,y+dy)==3
        ux,uy,_=points["Utopia"]
        image=p.screen.image.convert("RGB")
        for dx,dy in ((-3,-3),(3,-3),(-3,3),(3,3)):
            assert image.getpixel((8+ux+dx,16+uy+dy))==(248,248,232)
        for dx,dy in ((-4,0),(4,0),(0,-4),(0,4)):
            assert image.getpixel((8+ux+dx,16+uy+dy))==(248,208,72)
        p.screen.image.save("build/smoke/navigator-local-edge-quest.png")
        press(p,"right")
        assert local_rows()[15].startswith("*Utopia"),"Unreachable Japori selected"
        press(p,"a")
        assert screen_lines(p)[3]=="Target: Utopia"
        press(p,"b")
        assert p.screen.image.convert("RGB").tobytes()==image.tobytes()
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert banks()==initial
        print("PASS: one centered white/gold selected goal and one gold goal just beyond fuel range",flush=True)
    finally:p.stop(save=False)
    # A real fitted compactor keeps the wider view.
    longrom=directory/"local-long-range.gbc"
    shutil.copyfile(build_rom,longrom)
    longrom.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
        [planner.resolve(),"--equipment-overview"]))
    p=boot(longrom)
    try:
        press(p,"a",settle=1200)
        initial=banks()
        data=subprocess.check_output([planner.resolve(),"--local-coordinates"],input=initial[0]).decode().splitlines()
        _,home,hx,hy,fuel,tank=data[0].split()
        hx,hy,fuel,tank=map(int,(hx,hy,fuel,tank))
        assert tank==18
        open_hub_option(p,"GALAXY MAP")
        longframes=local_entry()
        assert local_rows()[0].endswith(f"{fuel}/{tank}pc") and local_rows()[1]=="Tech 01234567 + Warp"
        verify_tech_key(False)
        points,metadata=decode_points(data,hx,hy,2)
        verify_markers()
        for name,(x,y,near) in points.items():
            if name!=home and 0<=x<144 and 0<=y<104:
                assert pixel_index(x,y)==(2 if near else 1),(name,x,y,near)
        p.screen.image.save("build/smoke/navigator-local-long-range.png")
        press(p,"b")
        assert screen_lines(p)[17] in HUB_FOOTERS
        assert not p.memory[0xff40]&2 and banks()==initial
        print(f"LOCAL_CHART long-range entry {longframes}f, stable 2px/pc capacity scale",flush=True)
    finally:p.stop(save=False)


def main(build_rom, planner=None):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-instruments-") as temp:
        rom = Path(temp) / "instruments.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        try:
            press(emulator, "start", settle=6000)
            check_market(emulator, out)
            check_map(emulator, out, planner)
        finally:
            emulator.stop(save=False)
        if planner is not None:
            check_local_event(build_rom,planner,Path(temp))
            check_tech_view(build_rom,planner,Path(temp))
            check_known_resource(build_rom, planner, Path(temp))
            check_voyage_fees(build_rom, planner, Path(temp))
            check_blocked_voyage(build_rom,planner,Path(temp),"--voyage-fee-blocked","CANT PAY TRIP COSTS","Bank: Borrow")
            check_blocked_voyage(build_rom,planner,Path(temp),"--voyage-debt-blocked","DEBT LIMIT: NO WARP","Bank: Repay debt")
            check_quest_navigation(build_rom, planner, Path(temp))
            check_local_chart(build_rom, planner, Path(temp))
            check_map_header_width(build_rom, planner, Path(temp))
            check_unquoted_sale(build_rom, planner, Path(temp))
            check_wreck_jettison(build_rom, planner, Path(temp))
            check_boarding(build_rom, planner, Path(temp))
            check_singularity_skip(build_rom, planner, Path(temp))
    print("PASS: ten native market icons, stock and inventory columns, and Navigator fuel telemetry")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else None)
