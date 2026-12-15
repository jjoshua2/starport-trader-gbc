#!/usr/bin/env python3
"""Real controller, read-only quote, affordable combined service and save semantics."""
from pathlib import Path
from emulator_resource_track import check_track
from tempfile import TemporaryDirectory
import shutil, subprocess, sys
from emulator_clock_policy import assert_speed, speed_matches
from emulator_defeat_test import boot, press, screen_lines, open_hub_option, terminal_data, terminal_label, terminal_hud, read_hub_fuel, terminal_ship_name, dock_nameplate_data, terminal_scene_data, title_state, open_title_menu
from emulator_autosave_test import raw
from emulator_latency_test import market_ready

def complete_map(p):
    return tuple(bytes(p.memory[bank,0x9800+32*y:0x9800+32*y+20])
                 for bank in (0,1) for y in range(18))

def dock_art(p,row):
    hub=row==7
    if hub and p.memory[1,0x9800+14*32]&8:
        # Check the actual map, attributes and uploaded art bytes.
        m,attrs,signs,selected,patterns=terminal_scene_data(p)
        states=[terminal_label(p,i) for i in range(8)]
        assert None not in states and states.count(True)==1,states
        focus=states.index(True)
        sx,sy,sw=signs[focus]
        unsigned=bool(p.memory[0xff40]&0x10)
        def tile(v):
            addr=0x8000+v*16 if unsigned else 0x9000+16*(v if v<128 else v-256)
            return tuple(p.memory[1,addr:addr+16])
        result=[]
        hud=terminal_hud(p)
        assert hud is not None,hud
        for y in range(14):
            for x in range(20):
                i=y*20+x;pos=0x9800+32*(y+3)+x
                attr=p.memory[1,pos]
                if y==3 and not p.memory[1,0x9800+6*32]&8:
                    assert attr==4,(x,y,attr)
                    continue
                active=y==sy and sx<=x<sx+sw
                want=selected[focus] if active and x==sx else m[i]
                assert p.memory[0,pos]==want,(x,y,want,p.memory[0,pos])
                assert attr==(14 if active else attrs[i]),(x,y,attr)
                if want!=255 and not 224<=want<=250:
                    k=want if want<91 else want-6
                    assert tile(want)==patterns[16*k:16*(k+1)],(x,y,want)
                if not any(y==r and a<=x<a+w for a,r,w in signs):
                    result.append(m[i])
        assert p.memory[0,0x9800+10*32+19]==255
        assert [v for v in result if 224<=v<=241]==list(range(224,242))
        assert [v for v in result if 242<=v<=250]==list(range(242,251))
        return tuple(result)
    x,w,h=(12,8,9) if hub else (15,5,6)
    data=[]
    for y in range(row,row+h):
        pos=0x9800+32*y+x
        assert bytes(p.memory[1,pos:pos+w])==bytes([15])*w
        data.extend(p.memory[0,pos:pos+w])
    assert [v for v in data if 91<=v<=96]==list(range(91,97)),data
    assert all(91<=v<=96 or 100<=v<=(166 if hub else 123) for v in data),data
    if hub:
        assert data[34:37]==[91,92,93] and data[42:45]==[94,95,96]
        assert data[47]==166
    else:
        assert data[11:14]==[91,92,93] and data[16:19]==[94,95,96]
    return tuple(data)

def check_native_berth(p,ship_type,state=0):
    import re
    header=(Path(__file__).resolve().parents[1]/"src/dock_hull_tiles.h").read_text()
    data=bytes(int(v,16) for v in re.findall(r"0x([0-9a-f]{2})",header))
    stride=18*16
    assert len(data)==10*4*stride
    assert len({data[i:i+stride] for i in range(0,len(data),stride)})==40
    assert [p.memory[0,0x9800+32*y+x] for y in range(12,15) for x in range(6,12)]==list(range(224,242))
    assert all(p.memory[1,0x9800+32*y+x]==15 for y in range(12,15) for x in range(6,12))
    start=0x8000+224*16
    offset=(ship_type*4+state)*stride
    assert bytes(p.memory[1,start:start+stride])==data[offset:offset+stride],"Wrong native owned hull/condition"
    assert terminal_ship_name(p)==list(dock_nameplate_data())[ship_type],"Wrong outlined owned ship label"
def check_condition_gauge(p,x,row,role,fill):
    off=0x9800+32*row+x
    assert tuple(p.memory[1,off:off+5])==(role,)*5
    assert tuple(p.memory[0,off:off+5])==tuple(204+min(8,max(0,fill-8*i)) for i in range(5))
    image=p.screen.image.convert("RGB")
    x*=8;y=row*8
    bg=image.getpixel((x,y))
    for j in (0,1,6,7):
        assert all(image.getpixel((i,y+j))==bg for i in range(x,x+40))
    r,g,b=image.getpixel((x,y+2))
    if role==3:assert g>r+30 and g>b+30,(r,g,b)
    elif role==4:assert r>g+30 and g>b+30,(r,g,b)
    elif role==5:assert r>g+50 and r>b+50,(r,g,b)
    assert sum(image.getpixel((i,y+3))!=bg for i in range(x,x+40))==fill

def ui_font_bytes(p):
    # Both builds retain the 95 printable ASCII glyphs in bank 0.
    address=0x8000 if p.memory[0xff40]&0x10 else 0x9000
    return bytes(p.memory[0,address:address+95*16])

def check_ui_font(p,expected):
    assert ui_font_bytes(p)==expected,"Console font overwritten"

def check_dock_visuals(p):
    before=raw(p)
    out=Path("build/smoke");out.mkdir(parents=True,exist_ok=True)
    art=dock_art(p,7)
    p.tick(1,render=True)
    p.screen.image.save(out/"dock-hub.png")
    scene=terminal_hud(p) is not None
    if scene:
        check_condition_gauge(p,4,2,4,9*40//14)
        check_condition_gauge(p,14,2,3,32)
        check_native_berth(p,1,1)
        assert terminal_label(p,0) is True and terminal_label(p,1) is False
    else:
        check_condition_gauge(p,1,2,4,9*40//14)
        check_condition_gauge(p,8,2,3,32)
        assert p.memory[1,0x9800+7*32]==6
    assert len(p.screen.image.convert("RGB").crop((96,56,160,128)).getcolors())>=3
    first=complete_map(p)
    press(p,"down")
    second=complete_map(p)
    if scene:
        assert terminal_label(p,1) is True and terminal_label(p,0) is False
    else:
        assert p.memory[1,0x9800+9*32]==6 and p.memory[1,0x9800+7*32]==0
    assert dock_art(p,7)==art
    press(p,"up")
    assert complete_map(p)==first
    p.button_press("down")
    for elapsed in range(1,5):
        p.tick(1,render=False)
        if elapsed==2:p.button_release("down")
        assert_speed(p)
        if complete_map(p)==second:break
    else:raise AssertionError("Complete dock cursor redraw exceeded 4 frames")
    p.button_release("down");p.tick(3,render=False)
    assert complete_map(p)==second
    press(p,"a");press(p,"b")
    assert complete_map(p)==second,"Partial/full dock redraw differs"
    press(p,"up")
    assert raw(p)==before
    print(f"PASS: native dock viewport and full cursor redraw {elapsed}f, no SRAM mutation")

def check(rom,planner):
    with TemporaryDirectory(prefix="starport-quick-service-") as tmp:
        local=Path(tmp)/"service.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--quick-service"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=raw(p)
            check_dock_visuals(p)
            open_hub_option(p,"SERVICE SHIP")
            rows=screen_lines(p)
            assert rows[3]=="SERVICE SHIP" and rows[10]=="> FUEL + REPAIR",rows
            dock_art(p,5)
            assert p.memory[1,0x9800+10*32]==6
            p.tick(1,render=True)
            p.screen.image.save("build/smoke/dock-service.png")
            check_track(p,1,7,204,6,9,14,14)
            check_track(p,8,7,209,6,80,95,100)
            assert rows[12:15]==["Fuel +5: 10 cr","Hull +15: 15 cr","Total: 25 cr"],rows
            assert rows[15]=="Fuel, then repairs",rows
            press(p,"up")
            check_track(p,1,7,204,6,9,9,14)
            check_track(p,8,7,209,6,80,100,100)
            assert screen_lines(p)[12:15]==["Fuel +0: 0 cr","Hull +20: 20 cr","Total: 20 cr"]
            press(p,"up")
            assert screen_lines(p)[12:15]==["Fuel +5: 10 cr","Hull +0: 0 cr","Total: 10 cr"]
            press(p,"b")
            assert raw(p)==before and screen_lines(p)[3]=="Credits: 25"
            open_hub_option(p,"SERVICE SHIP")
            p.button_press("a");p.tick(120,render=False);p.button_release("a")
            p.tick(60,render=False)
            rows=screen_lines(p)
            assert rows[4:7]==["Credits: 0","Fuel: 14/14","Hull: 95/100"],rows
            check_track(p,1,7,204,6,14,14,14)
            check_track(p,8,7,209,6,95,95,100)
            assert rows[15]=="Partial service" and rows[17]=="B: Back" and rows[16]=="Cannot afford repair",rows
            assert rows[11]=="Bank: Borrow",rows
            assert raw(p)==before,"Service committed before idle port checkpoint"
            p.tick(520,render=False)
            assert raw(p)!=before,"Confirmed service did not autosave"
            press(p,"b")
            open_hub_option(p,"SHIPYARD")
            press(p,"right")
            assert screen_lines(p)[3]=="SERVICE SHIP"
            press(p,"b")
            assert screen_lines(p)[2].endswith("SHIPYARD")
            print("PASS: exact and affordable service quotes, cancellation, one confirmed payment, idle save, shipyard shortcut")
        finally:p.stop(save=False)
def check_tips(rom,planner,output=Path("build/smoke")):
    with TemporaryDirectory(prefix="starport-service-tips-") as tmp:
        local=Path(tmp)/"tips.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--service-tips"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            open_hub_option(p,"SERVICE SHIP")
            before=raw(p)
            press(p,"b")
            assert raw(p)==before
            open_hub_option(p,"SERVICE SHIP")
            p.button_press("a");p.tick(120,render=False);p.button_release("a")
            p.tick(30,render=False)
            rows=screen_lines(p)
            assert rows[3]=="FLIGHT TIP" and "3 manual fills" in rows[5] and rows[11]=="> YES",rows
            assert rows[14:16]==["Change later in", "Flight Options."],rows
            assert p.memory[1,0x9800+3*32]==5 and p.memory[1,0x9800+11*32]==7
            assert p.memory[0,0x9800+5*32+1]==200
            p.tick(1,render=True)
            output.mkdir(parents=True,exist_ok=True)
            p.screen.image.save(output/"service-tip-fuel.png")
            assert raw(p)==before,"Unexpected immediate service save"
            p.tick(520,render=False)
            assert raw(p)!=before
            # Pending offer survives the normal port checkpoint and reboot.
            p.stop();p=boot(local)
            press(p,"a",settle=1200)
            assert "3 manual fills" in screen_lines(p)[5]
            press(p,"b")
            rows=screen_lines(p)
            assert "3 hull repairs" in rows[5] and rows[11]=="> YES",rows
            assert rows[14:16]==["Change later in", "Flight Options."],rows
            press(p,"down")
            assert screen_lines(p)[12]=="> NO"
            press(p,"up")
            assert screen_lines(p)[11]=="> YES"
            p.tick(1,render=True)
            p.screen.image.save(output/"service-tip-repair.png")
            press(p,"a")
            rows=screen_lines(p)
            assert rows[3]=="Credits: 970" and read_hub_fuel(p)=="14/14",rows
            # Returned to the styled hub, not a blank attribute plane.
            if terminal_hud(p) is None:
                assert p.memory[1,0x9800+3*32]==2 and p.memory[1,0x9800+11*32]==0
            else:
                assert terminal_label(p,0) is not None
                check_native_berth(p,1)
            dock_art(p,7)
            press(p,"select");press(p,"up")
            rows=screen_lines(p)
            assert rows[4].endswith("OFF") and rows[5].endswith("ON"),rows
            # Manual settings remain available without further prompts.
            press(p,"a");press(p,"a")
            assert screen_lines(p)[4].endswith("OFF")
            press(p,"b");press(p,"b")
            press(p,"start",settle=120)
            p.stop();p=boot(local);press(p,"a",settle=1200)
            assert screen_lines(p)[3]=="Credits: 970"
            open_hub_option(p,"SERVICE SHIP")
            press(p,"a")
            assert screen_lines(p)[3]=="SERVICE SHIP","A no-op repeated a tutorial"
            print("PASS: third manual uses, no held-A opt-in, pending save, B decline, default yes with explicit confirmation, no extra charge, no repeat")
        finally:p.stop(save=False)

def check_smart_service(rom,planner):
    with TemporaryDirectory(prefix="starport-smart-service-") as tmp:
        local=Path(tmp)/"smart.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--smart-service"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            assert "SPACE ENCOUNTER" in screen_lines(p)
            press(p,"b",settle=1200)
            rows=screen_lines(p)
            assert rows[3]=="Credits: 160",rows
            current,maximum=map(int,read_hub_fuel(p).split("/"))
            assert 0<current<maximum,(current,maximum)
            press(p,"left")
            press(p,"a")
            assert screen_lines(p)[10]=="Quantity: 1 / 8",screen_lines(p)
            press(p,"b")
            press(p,"b")
            press(p,"right")
            rows=screen_lines(p)
            assert rows[17]=="A: Route B: Back" and rows[15].startswith(("Fuel:","Wormhole:")),rows
            print("PASS: auto arrival buys minimum departure fuel and preserves eight cargo units of trading cash")
        finally:p.stop(save=False)

def check_tech_docks(rom,planner):
    """All eight generated tech levels retain static port art and real hull."""
    from emulator_interrupted_save import cartridge
    out=Path("build/smoke");out.mkdir(parents=True,exist_ok=True)
    landscapes=set()
    ship=None
    for tech in range(8):
        with TemporaryDirectory(prefix="starport-tech-dock-") as tmp:
            local=Path(tmp)/"dock.gbc";shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),f"--dock-tech-{tech}"]))
            p=boot(local)
            try:
                font_at_title=ui_font_bytes(p)
                press(p,"a",settle=1200)
                before=cartridge(p)
                art=dock_art(p,7)
                unsigned=bool(p.memory[0xff40]&0x10)
                def tile(v):
                    addr=0x8000+v*16 if unsigned else 0x9000+16*(v if v<128 else v-256)
                    return bytes(p.memory[1,addr:addr+16])
                is_scene=terminal_hud(p) is not None
                if is_scene:
                    assert terminal_scene_data(p)==terminal_data(tech=tech)
                else:
                    assert tech!=7,"Missing mandatory high-tech terminal"
                scenery=b"".join(tile(v) for v in art if (not 224<=v<=241 if is_scene else v>=100))
                hull=b"".join(tile(v) for v in art if 91<=v<=96)
                assert len(set(scenery[i:i+16] for i in range(0,len(scenery),16)))>=8
                assert scenery not in landscapes,"Tech levels share landscape geometry"
                landscapes.add(scenery)
                if is_scene:
                    check_native_berth(p,1) # actual starting Gnat
                elif ship is None:ship=hull
                else:assert ship==hull,"Planet art changed actual hull patterns"
                p.tick(1,render=True)
                img=p.screen.image.convert("RGB")
                if is_scene:
                    assert len(img.crop((0,48,160,128)).getcolors())>=8
                    check_condition_gauge(p,4,2,3,40)
                    check_condition_gauge(p,14,2,3,40)
                    assert terminal_hud(p)[1:]==('0','1000','0/15','Gnat'),terminal_hud(p)
                    assert screen_lines(p)[17]=='SELECT: PORT INFO'
                    assert screen_lines(p)[4]=='Day 0'
                    img.save(out/f"dock-tech-{tech}.png")
                    check_ui_font(p,font_at_title)
                    assert screen_lines(p)[0]!="STARPORT TRADER"
                    assert all(p.memory[1,0x9800+3*32+x]&8 for x in range(20))
                    assert all(p.memory[1,0x9800+16*32+x]&8 for x in range(20))
                    assert len(set(art))>=30
                    assert screen_lines(p)[7]=="> MARKET"
                    assert screen_lines(p)[8]=="B:LOCAL MAP"
                    assert screen_lines(p)[16]=="HOLD START:TITLE"
                    assert tuple(terminal_scene_data(p)[2][6:])==((0,13,8),(9,13,11))
                    assert screen_lines(p)[9]=="NAVIGATOR"
                    first=complete_map(p)
                    press(p,"down")
                    second=complete_map(p)
                    assert screen_lines(p)[9]=="> NAVIGATOR"
                    assert dock_art(p,7)==art
                    press(p,"up")
                    assert complete_map(p)==first
                    p.button_press("down")
                    for elapsed in range(1,5):
                        p.tick(1,render=False)
                        if elapsed==2:p.button_release("down")
                        assert_speed(p)
                        if complete_map(p)==second:break
                    else:raise AssertionError("Port cursor redraw exceeded 4 frames")
                    p.button_release("down");p.tick(3,render=False)
                    assert complete_map(p)==second
                    press(p,"up")
                    assert complete_map(p)==first
                    for label in ("MARKET","NAVIGATOR","SHIPYARD","SERVICE SHIP","BANK","CAREER"):
                        open_hub_option(p,label)
                        check_ui_font(p,font_at_title)
                        press(p,"b")
                        check_ui_font(p,font_at_title)
                        assert dock_art(p,7)==art
                    press(p,"down") # Career wraps to Market.
                    assert complete_map(p)==first
                    # Existing direct shortcuts must work with the spatial signs.
                    press(p,"left");assert market_ready(screen_lines(p)),screen_lines(p)
                    press(p,"b")
                    press(p,"right");assert screen_lines(p)[2]=="GALAXY MAP SEL: View"
                    press(p,"b")
                    assert dock_art(p,7)==art
                    p.tick(1,render=True)
                    img=p.screen.image.convert("RGB")
                    img.save(out/f"dock-tech-{tech}.png") # retain genuine visual evidence even if latency fails
                    # Complete T7 return and cold-resume frames, including art,
                    # signs and normal CPU speed. The map includes both banks.
                    press(p,"up") # Right shortcut selects Galaxy Map.
                    assert complete_map(p)==first
                    press(p,"select")
                    p.button_press("b")
                    for returned in range(1,13):
                        p.tick(1,render=False)
                        if returned==2:p.button_release("b")
                        if complete_map(p)==first and speed_matches(p):break
                    else:raise AssertionError(("Port full return exceeded 12 frames",
                        screen_lines(p),hex(p.register_file.PC),
                        [(i,sum(a!=b for a,b in zip(x,y))) for i,(x,y) in enumerate(zip(complete_map(p),first)) if x!=y]))
                    p.button_release("b");p.tick(3,render=False)
                    assert complete_map(p)==first
                    assert dock_art(p,7)==art
                    check_native_berth(p,1)
                    assert cartridge(p)==before
                    # A visit to the mercenary roster must invalidate the
                    # direct-report optimization: other pages may replace
                    # bank-1 tile patterns. Verify the full rebuilt scene.
                    press(p,"select")
                    press(p,"left")
                    press(p,"b")
                    assert screen_lines(p)[0]=="PORT REPORT"
                    press(p,"b")
                    assert complete_map(p)==first and dock_art(p,7)==art
                    check_native_berth(p,1)
                    check_ui_font(p,font_at_title)
                    assert cartridge(p)==before
                    p.stop(save=False)
                    p=boot(local) # true cold resume without an explicit save
                    p.button_press("a")
                    for resumed in range(1,13):
                        p.tick(1,render=False)
                        if resumed==2:p.button_release("a")
                        if complete_map(p)==first and speed_matches(p):break
                    else:raise AssertionError("Port resume exceeded 12 frames")
                    p.button_release("a");p.tick(3,render=False)
                    check_native_berth(p,1)
                    print(f"PASS: complete T{tech} return {returned}f, resume {resumed}f")
                    p.tick(1,render=True)
                    img=p.screen.image.convert("RGB")
                else:
                    assert len(img.crop((96,56,160,128)).getcolors())==4
                img.save(out/f"dock-tech-{tech}.png")
                press(p,"select")
                assert screen_lines(p)[6].startswith(f"Tech {tech}:")
                press(p,"b")
                assert dock_art(p,7)==art
                assert b"".join(tile(v) for v in art if (not 224<=v<=241 if is_scene else v>=100))==scenery
                open_hub_option(p,"SERVICE SHIP")
                service_art=dock_art(p,5)
                service_hull=b"".join(tile(v) for v in service_art if 91<=v<=96)
                assert len(service_hull)==6*16
                if ship is None:ship=service_hull
                else:assert service_hull==ship,"Service view changed actual hull across tech levels"
                press(p,"b")
                assert dock_art(p,7)==art
                assert b"".join(tile(v) for v in art if (not 224<=v<=241 if is_scene else v>=100))==scenery
                assert cartridge(p)==before,"Browsing local artwork changed the save"
                if is_scene:
                    from emulator_autosave_test import sequence
                    # B enters the local chart without changing the selected
                    # destination sign or saving. Return must restore the
                    # exact banked scene, owned hull, text and original focus.
                    prior_map=complete_map(p)
                    press(p,"b")
                    def local_title():
                        tiles=p.memory[0,0x9800:0x9814]
                        return "".join(chr(t-191+65) if 191<=t<217 else
                                       chr(t-96+32) if 96<=t<191 else
                                       chr(t+32) for t in tiles).startswith("NAV / LOCAL")
                    assert local_title(),screen_lines(p)
                    press(p,"b")
                    assert complete_map(p)==prior_map
                    assert dock_art(p,7)==art
                    check_native_berth(p,1)
                    assert cartridge(p)==before
                    # Actual full port -> local chart -> deliberate save/exit.
                    # Releasing too soon would switch scale, so hold must
                    # keep the local chart in place until the threshold.
                    press(p,"b")
                    assert local_title()
                    p.button_press("start");p.tick(110,render=False)
                    assert local_title() and cartridge(p)==before
                    p.tick(100)
                    assert title_state(p)=="active",screen_lines(p)
                    after=cartridge(p)
                    assert sequence(after[:8192])==sequence(before[:8192])+1
                    assert after[8192:]==before[8192:]
                    p.tick(90)
                    assert title_state(p)=="active" and cartridge(p)==after
                    p.button_release("start");p.tick(30)
                    press(p,"a",settle=120)
                    assert complete_map(p)==first and dock_art(p,7)==art
                    check_native_berth(p,1)
                    check_ui_font(p,font_at_title)
                    assert cartridge(p)==after
                    print(f"PASS: T{tech} direct B-map return, hold START, exact artwork and one same-slot save",flush=True)
            finally:p.stop(save=False)
    assert len(landscapes)==8
    print("PASS: eight distinct native persistent dock landscapes, actual ship, report/service return and unchanged SRAM")

def dock_fire_state(p):
    return tuple(tuple(p.memory[0xfe00+4*i:0xfe00+4*i+4]) for i in (38,39))

def check_fire(p,state,reduced=False):
    p.tick(2,render=True)
    count=0 if state<2 else state-1
    initial=dock_fire_state(p)
    assert sum(bool(s[0]) for s in initial)==count,initial
    if count:
        assert p.memory[0xff40]&2 and not p.memory[0xff40]&4
        assert not any(p.memory[0xfe00+4*i] for i in range(38))
        for i in range(count):
            y,x,tile,attr=initial[i]
            assert 106<=y<=129 and 53<=x<=100 and 251<=tile<=254 and attr==15,initial
        before=complete_map(p)
        # The BG hull, nine-tile nameplate and government plaque share
        # VRAM bank 1 with OBJ graphics. Protect their actual pattern
        # bytes, not just the map indices, throughout the animation.
        static_art=bytes(p.memory[1,0x8000+224*16:0x8000+251*16])
        plaque=bytes(p.memory[1,0x8000+255*16:0x9000])
        name=terminal_ship_name(p)
        assert name==terminal_hud(p)[-1],name
        positions=tuple(s[:2] for s in initial)
        seen=set()
        frames=[]
        for _ in range(8):
            p.tick(8,render=True)
            sample=dock_fire_state(p)
            assert tuple(s[:2] for s in sample)==positions
            assert complete_map(p)==before
            assert bytes(p.memory[1,0x8000+224*16:0x8000+251*16])==static_art
            assert bytes(p.memory[1,0x8000+255*16:0x9000])==plaque
            assert terminal_ship_name(p)==name
            seen.add(tuple(s[2] for s in sample))
            frames.append(p.screen.image.copy().convert("RGB"))
        assert len(seen)==(1 if reduced else 4),(reduced,seen)
        # Still native PNG evidence plus a loop of real rendered frames.
        name=f"dock-fire-{state}"+("-static" if reduced else "")
        for i,im in enumerate(frames[:4]):im.save(f"build/smoke/{name}-{i}.png")
        frames[0].save(f"build/smoke/{name}.gif",save_all=True,
            append_images=frames[1:],duration=134,loop=0)
    else:
        assert not p.memory[0xff40]&2
def check_dock_damage(rom,planner):
    from emulator_interrupted_save import cartridge
    out=Path("build/smoke")
    with TemporaryDirectory(prefix="dock-damage-") as temp:
        for hp,state,reduced in ((99,1,False),(51,1,False),(50,2,False),(26,2,False),
                                 (25,3,False),(1,3,False),(25,3,True)):
            local=Path(temp)/f"damage-{hp}-{int(reduced)}.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),f"--dock-damage-{hp}"]))
            p=boot(local)
            try:
                if reduced:
                    open_title_menu(p)
                    press(p,"right");press(p,"a");press(p,"b")
                press(p,"a",settle=1200)
                before=cartridge(p)
                art=dock_art(p,7)
                check_native_berth(p,1,state)
                check_fire(p,state,reduced)
                check_native_berth(p,1,state)
                assert cartridge(p)==before
                p.tick(1,render=True)
                p.screen.image.save(out/f"dock-damage-{hp}.png")
                press(p,"select")
                assert not p.memory[0xff40]&2 and not any(s[0] for s in dock_fire_state(p))
                press(p,"b")
                assert dock_art(p,7)==art
                check_native_berth(p,1,state)
                check_fire(p,state,reduced)
                check_native_berth(p,1,state)
                assert cartridge(p)==before
                open_hub_option(p,"SERVICE SHIP")
                assert not p.memory[0xff40]&2 and not any(s[0] for s in dock_fire_state(p))
                assert screen_lines(p)[6]==f"Hull: {hp}/100",screen_lines(p)
                press(p,"a")
                assert screen_lines(p)[6]=="Hull: 100/100",screen_lines(p)
                press(p,"b")
                check_native_berth(p,1,0)
                check_fire(p,0)
                p.tick(1,render=True)
                p.screen.image.save(out/f"dock-repaired-{hp}.png")
            finally:p.stop(save=False)
    print("PASS: native damage at 99/51/50/26/25/1, direct report return, actual service restores pristine art")

def check_dock_upgrade(rom,planner):
    from emulator_crew_test import select_shipyard
    from emulator_interrupted_save import cartridge
    out=Path("build/smoke")
    with TemporaryDirectory(prefix="dock-upgrade-") as temp:
        local=Path(temp)/"upgrade.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--dock-upgrade"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=cartridge(p)
            world=terminal_hud(p)[0]
            check_native_berth(p,1)
            p.tick(1,render=True)
            p.screen.image.save(out/"dock-upgrade-gnat.png")
            open_hub_option(p,"SHIPYARD")
            select_shipyard(p,"BUY SHIP")
            assert "CURRENT SHIP" in screen_lines(p)
            for _ in range(7):
                if screen_lines(p)[1]=="Termite":break
                press(p,"down")
            assert screen_lines(p)[1]=="Termite",screen_lines(p)
            assert screen_lines(p)[13].startswith("Cost:"),screen_lines(p)
            p.tick(1,render=True)
            p.screen.image.save(out/"dock-upgrade-showroom.png")
            assert cartridge(p)==before
            press(p,"a")
            assert "A: Confirm B: Cancel" in screen_lines(p)
            press(p,"a",settle=1200)
            assert "Termite SHIPYARD" in screen_lines(p),screen_lines(p)
            press(p,"b")
            assert terminal_hud(p)[0]==world and terminal_hud(p)[-1]=="Termite"
            check_native_berth(p,8)
            check_fire(p,0)
            p.tick(1,render=True)
            p.screen.image.save(out/"dock-upgrade-termite.png")
            assert cartridge(p)!=before
        finally:p.stop(save=False)
    print("PASS: actual shipyard trade changes Gnat to larger Termite on same spaceport")

def check_yard_reserve(rom,planner):
    from emulator_crew_test import select_shipyard
    from emulator_interrupted_save import cartridge
    for case in ("ship","exact","gear"):
        with TemporaryDirectory(prefix="yard-reserve-") as temp:
            local=Path(temp)/"reserve.gbc"
            shutil.copyfile(rom,local)
            local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
                [str(planner.resolve()),"--reserve-"+case]))
            p=boot(local)
            try:
                press(p,"a",settle=1200)
                before=cartridge(p)
                open_hub_option(p,"SHIPYARD")
                if case=="gear":
                    select_shipyard(p,"BUY EQUIPMENT")
                    press(p,"left")
                    press(p,"up")
                    rows=screen_lines(p)
                    assert rows[4]=="Cloaking device" and rows[6]=="Cost: 95000",rows
                    assert rows[15]=="FEES RESERVED",rows
                    press(p,"a")
                    assert screen_lines(p)==rows and cartridge(p)==before
                    continue
                select_shipyard(p,"BUY SHIP")
                press(p,"down")
                rows=screen_lines(p)
                assert rows[1]=="Firefly" and rows[13].split()==["Cost:","14750"],rows
                assert rows[15]==("FEES RESERVED" if case=="ship" else ""),rows
                press(p,"a")
                confirm=screen_lines(p)
                assert confirm[13]==rows[13] and confirm[15]==rows[15],confirm
                assert cartridge(p)==before
                press(p,"a",settle=800)
                if case=="ship":
                    assert screen_lines(p)==rows and cartridge(p)==before
                else:
                    assert screen_lines(p)[2:4]==["Firefly SHIPYARD","Credits: 46"],screen_lines(p)
                    assert cartridge(p)!=before
            finally:p.stop(save=False)
    print("PASS: new insurance reserve, one-credit shortfalls preserve SRAM, exact Firefly payment")

if __name__=="__main__":
    rom,planner=map(Path,sys.argv[1:3])
    check(rom,planner)
    check_tips(rom,planner)
    check_smart_service(rom,planner)
    check_tech_docks(rom,planner)
    check_dock_damage(rom,planner)
    check_dock_upgrade(rom,planner)
    check_yard_reserve(rom,planner)
