#!/usr/bin/env python3
"""Real controller tests for fast, RAM-only continuous combat."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import re
import subprocess
import sys
from emulator_defeat_test import open_title_menu, story_tile_bytes
from emulator_encounter_actions import boot, press, screen_lines
from emulator_autosave_test import raw
from emulator_interrupted_save import newest

def wait_for(p,predicate,budget=180):
    for frame in range(1,budget+1):
        p.tick(1,render=False)
        if predicate():return frame
    raise AssertionError(screen_lines(p))

def gauge_colors(p,x,expected):
    # Native 4px-high track, with two blank rows on either side.
    # Sample the semantic track even when the shield is depleted.
    image=p.screen.image.convert("RGB")
    background=image.getpixel((x,16))
    for y in (16,17,22,23):
        assert all(image.getpixel((px,y))==background for px in range(x,x+40)),(x,y,"thick gauge")
    r,g,b=image.getpixel((x,18))
    if expected=="green":assert g>r+30 and g>b+30,(r,g,b)
    elif expected=="amber":assert r>g+30 and g>b+30,(r,g,b)
    elif expected=="red":assert r>g+50 and r>b+50,(r,g,b)
    elif expected=="cyan":assert b>g+30 and g>r+30,(r,g,b)
    else:assert max(r,g,b)-min(r,g,b)<40,(r,g,b)

def check(rom,planner,mode,button,label,target):
    with TemporaryDirectory(prefix="starport-ram-combat-") as tmp:
        local=Path(tmp)/"combat.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            assert "Battle round: 0" in screen_lines(p)
            initial=raw(p)
            size=14+int.from_bytes(initial[6:8],"little")
            _,seq=newest(initial,size)
            foreign=[raw(p,i) for i in range(1,4)]
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            if mode=="low-hull":
                p.tick(300,render=False)
                assert "Battle round: 1" in screen_lines(p) and "A: Stop B: Stop" not in screen_lines(p)
                assert "PAUSED: LOW HULL" in screen_lines(p),screen_lines(p)
                p.tick(1,render=True)
                gauge_colors(p,32,"red")
                p.screen.image.save("build/smoke/combat-low-hull-color.png")
                assert raw(p)==initial
                return
            wait_for(p,lambda: label in screen_lines(p) and "Hold Right: Fast" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            assert "Battle round: 1" in screen_lines(p)
            assert raw(p)==initial
            periods=[]
            for n in (2,3):
                for elapsed in range(1,target+8):
                    p.tick(1,render=False)
                    assert raw(p)==initial,"Ordinary auto combat wrote SRAM"
                    if f"Battle round: {n}" in screen_lines(p):
                        periods.append(elapsed)
                        assert target-2<=elapsed<=target+3,(mode,elapsed,target)
                        break
                else:raise AssertionError((mode,screen_lines(p)))
            print(f"{mode}: visible intervals {periods}f ({[round(x*70224/4194304*1000,1) for x in periods]} ms), zero SRAM writes",flush=True)
            # Interrupt close to the next scheduled action. A new button
            # is consumed, never reused to launch another attack.
            p.tick(max(0,target-4),render=False)
            p.button_press("a");p.tick(100,render=False);p.button_release("a")
            p.tick(100,render=False)
            assert "Battle round: 3" in screen_lines(p) and "A: Stop B: Stop" not in screen_lines(p),screen_lines(p)
            assert raw(p)==initial
            hulls=screen_lines(p)[7:10]
            press(p,"start",120)
            committed=raw(p)
            assert newest(committed,size)[1]==seq+1
            assert [raw(p,i) for i in range(1,4)]==foreign
            p.stop();p=boot(local);press(p,"a",1200)
            assert screen_lines(p)[7:10]==hulls
            assert raw(p)==committed
            p.tick(180,render=False)
            assert "Battle round: 3" in screen_lines(p) and "A: Stop B: Stop" not in screen_lines(p)
        finally:p.stop(save=False)

def check_boost(rom,planner,mode,button,label,base_period):
    with TemporaryDirectory(prefix="starport-boost-") as tmp:
        local=Path(tmp)/"boost.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            initial=raw(p)
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            wait_for(p,lambda: label in screen_lines(p) and "Hold Right: Fast" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            assert "Battle round: 1" in screen_lines(p)
            assert "Hold Right: Fast" in screen_lines(p)
            p.button_press("right")
            fast=[]
            for n in (2,3):
                elapsed=wait_for(p,lambda: f"Battle round: {n}" in screen_lines(p))
                assert 12<=elapsed<=18,(mode,elapsed)
                assert raw(p)==initial
                fast.append(elapsed)
            p.button_release("right")
            normal=wait_for(p,lambda: "Battle round: 4" in screen_lines(p))
            assert base_period-2<=normal<=base_period+4,(mode,normal)
            assert raw(p)==initial
            # Boost plus a stop key must stop rather than execute a turn.
            p.button_press("right")
            p.tick(8,render=False)
            p.button_press("a")
            p.tick(2,render=False);p.button_release("a")
            p.tick(100,render=False);p.button_release("right")
            p.tick(100,render=False)
            assert "Battle round: 4" in screen_lines(p) and "A: Stop B: Stop" not in screen_lines(p),screen_lines(p)
            assert raw(p)==initial
            print(f"{mode}: hold Right {fast}f, release {normal}f, chord stops with no extra turn",flush=True)
        finally:p.stop(save=False)

def check_cancel(rom,planner,when):
    # Compare the complete saved payload to a host-generated one-round
    # reference, not merely the visible hull. This includes the RNG,
    # universe, all quest state and every encounter-session byte.
    with TemporaryDirectory(prefix="starport-cancel-") as tmp:
        local=Path(tmp)/"cancel.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-attack"]))
        expected=subprocess.check_output([str(planner.resolve()),"--continuous-expected"])
        p=boot(local)
        try:
            press(p,"a",1200)
            initial=raw(p)
            size=14+int.from_bytes(initial[6:8],"little")
            p.button_press("select");p.tick(2,render=False);p.button_release("select")
            wait_for(p,lambda: "AUTO ATTACK" in screen_lines(p) and "Hold Right: Fast" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            assert "Battle round: 1" in screen_lines(p)
            p.tick(when,render=False)
            p.button_press("b");p.tick(2,render=False);p.button_release("b")
            p.tick(150,render=False)
            assert "Battle round: 1" in screen_lines(p) and "A: Stop B: Stop" not in screen_lines(p),screen_lines(p)
            assert raw(p)==initial
            press(p,"start",120)
            bank=raw(p);idx,seq=newest(bank,size)
            assert seq==2
            assert bank[idx*size+14:(idx+1)*size]==expected[14:size],(when,"rollback did not restore full game")
            print(f"cancel frame {when}: exact full host state restored, no intermediate SRAM write",flush=True)
        finally:p.stop(save=False)

def check_orbit(p,header):
    def asset(name):
        section=header.split(name+"[",1)[1].split("};",1)[0]
        return bytes(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{2})",section))

    tiles=asset("orbit_tiles")
    count=len(tiles)//16
    assert 9+count<=128 and story_tile_bytes(p,1,9,count)==tiles
    for bank,name in enumerate(("orbit_map","orbit_attrs")):
        expected=asset(name)
        assert len(expected)==220
        for row in range(11):
            # First twelve cells of the first row hold the contact name.
            skip=12 if row==0 else 0
            addr=0x9800+32*(row+3)
            actual=bytes(p.memory[bank,addr+skip:addr+20])
            assert actual==expected[row*20+skip:row*20+20],(name,row)
    assert not p.memory[0xff4f]&1, "Wide scene left VBK on attributes"
    # Sample both corners outside the moving hulls and shield arcs.
    image=p.screen.image.convert("RGB")
    for box in ((0,32,56,56),(112,80,160,112)):
        assert len(image.crop(box).getcolors())>=4,("Missing orbital art",box)


def check_art(rom,planner,mode,button,label):
    # Native VRAM artwork and OAM demonstrate different motions on actual
    # controller rounds, not an external mockup or a speculative outcome.
    with TemporaryDirectory(prefix="starport-combat-art-") as tmp:
        local=Path(tmp)/"art.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            assert "Termite" in screen_lines(p),screen_lines(p)
            patterns=Path("src/battle_tiles.h").read_text().split("battle_fleet",1)[1].split("battle_special",1)[0]
            tiles=bytes(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{2})",patterns))
            expected=tiles[8*288:9*288] # fixture's native 48x24 Termite
            start=0x8000+192*16
            assert len(expected)==288 and bytes(p.memory[1,start:start+288])==expected,"Incorrect opponent hull artwork"
            sprite=lambda n: tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert all(sprite(n)[0] for n in range(36))
            for y in range(144):
                assert sum(0<=y-(sprite(n)[0]-16)<8 for n in range(40))<=10
            p.tick(1,render=True)
            im=p.screen.image.convert("RGB")
            assert len(im.crop((8,48,56,72)).getcolors())>=3
            assert len(im.crop((108,24,156,48)).getcolors())>=3
            im.save("build/smoke/combat-asymmetric-staging.png")
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            entry=2+wait_for(p,lambda: label in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            assert entry<=24,(mode,entry,"wide scene entry exceeded 24 frames")
            print(f"{mode}: wide scene entry {entry}f",flush=True)
            wait_for(p,lambda: "Battle round: 2" in screen_lines(p))
            p.tick(2,render=True)
            sprite=lambda n: tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert p.memory[0xff40]&4, "Wide scene must use 8x16 sprites"
            header=Path("src/wide_battle_tiles.h").read_text()
            check_orbit(p,header)
            expected=header.split("wide_hulls[10][448u]={",1)[1].split("};",1)[0]
            payload=bytes(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{2})",expected))
            assert len(payload)==4480
            assert bytes(p.memory[1,0x8000+128*16:0x8000+156*16])==payload[448:896]
            assert bytes(p.memory[1,0x8000+156*16:0x8000+184*16])==payload[8*448:9*448]
            for row in range(2):
                for col in range(7):
                    assert sprite(14+row*7+col)==(40+row*16,104+col*8,156+2*(row*7+6-col),0x2b)
            if mode=="flee":
                assert sprite(0)[3]&0x20,"Retreat did not turn the ship away"
                assert sprite(28)[0] and not sprite(29)[0],(mode,sprite(28),sprite(29))
            else:
                assert not sprite(0)[3]&0x20
                assert not sprite(28)[0] and sprite(29)[0],(mode,sprite(28),sprite(29))
                assert sprite(29)[2]==184, "Starting pulse laser must use its own paired projectile"
            assert not sprite(30)[0] and not sprite(36)[0], "Unarmed opponent cannot cause a hit or return shot"
            assert all(not(sprite(n)[2]&1) for n in range(40) if sprite(n)[0])
            assert sum(bool(sprite(n)[0]) for n in range(40))<=32
            for y in range(144):
                assert sum(bool(sprite(n)[0]) and 0<=y-(sprite(n)[0]-16)<16 for n in range(40))<=10
            rows=screen_lines(p)
            assert rows[0]==label and rows[1].startswith("Enemy hull:") and rows[2]=="Battle round: 2"
            assert rows[3].startswith("Termite") and rows[14].startswith("Your hull:") and rows[15].startswith("S ")
            assert rows[16:18]==["Hold Right: Fast","A: Stop B: Stop"]
            im=p.screen.image.convert("RGB")
            assert len(im.crop((8,80,64,112)).getcolors())>=3 and len(im.crop((96,24,152,56)).getcolors())>=3
            Path("build/smoke").mkdir(parents=True,exist_ok=True)
            p.screen.image.save(f"build/smoke/combat-{mode}-motion.png")
            if mode=="flee":
                plume=set()
                for elapsed in range(48):
                    assert all(sprite(n)[3]&0x20 for n in range(14)),("Retreat reversed",elapsed)
                    plume.add(sprite(28)[2] if sprite(28)[0] else 0)
                    if elapsed==20:
                        p.screen.image.save("build/smoke/combat-retreat-coast.png")
                    p.tick(1,render=True)
                assert plume=={0,204,206},plume
                assert "Battle round: 3" in screen_lines(p)
            print(f"{mode}: actual 56x32 Termite silhouette, 8x16 OAM, compact live HUD and distinct motion",flush=True)
            press(p,"a",120)
            assert not(p.memory[0xff40]&4) and "A: Stop B: Stop" not in screen_lines(p)
            assert "SPACE ENCOUNTER" in screen_lines(p) and all(sprite(n)[0] and sprite(n)[2]<210 for n in range(31,36)), "Wide sprite or menu state leaked"
        finally:p.stop(save=False)

def check_one_round(rom,planner):
    with TemporaryDirectory(prefix="starport-one-round-") as tmp:
        local=Path(tmp)/"once.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-attack"]))
        p=boot(local)
        try:
            press(p,"a",1200)
            assert "> ATTACK" in screen_lines(p),screen_lines(p)
            initial=raw(p)
            offsets=set()
            plume=False
            for _ in range(136):
                p.tick(1,render=True)
                oam=bytes(p.memory[0xfe00:0xfea0])
                offsets.add(oam[1])
                plume |= oam[144]!=0 and oam[146] in (248,249)
                for y in range(16,160):
                    assert sum(top<=y<top+8 for top in oam[::4])<=10, (y,oam)
            assert offsets=={16,17,18} and plume, (offsets,plume)
            assert raw(p)==initial
            press(p,"a",180)
            assert "Battle round: 1" in screen_lines(p)
            assert "A: Stop B: Stop" not in screen_lines(p)
            assert "S 0/0 H-0" in screen_lines(p),screen_lines(p)
            assert raw(p)==initial
            # Own hull & shield bars are native CGB tiles, not characters.
            assert p.memory[1,0x9800+2*32+4]==0x09
            assert p.memory[1,0x9800+2*32+14]==0x0a
            addr=0x9800+2*32
            assert bytes(p.memory[0,addr:addr+4])==b"HULL".translate(bytes((i-32)&255 for i in range(256)))
            assert bytes(p.memory[0,addr+10:addr+14])==b"SHLD".translate(bytes((i-32)&255 for i in range(256)))
            assert bytes(p.memory[0,addr+4:addr+9])==bytes([8]*5)
            assert bytes(p.memory[0,addr+14:addr+19])==bytes(5)
            assert p.memory[1,addr+9]==0 and p.memory[1,addr+19]==0
            assert p.memory[0,addr+9]==0 and p.memory[0,addr+19]==0
            image=p.screen.image.convert("RGB")
            assert all(image.getpixel((x,19))!=image.getpixel((x,16)) for x in range(32,72))
            assert all(image.getpixel((x,19))==image.getpixel((x,16)) for x in range(112,152))
            gauge_colors(p,32,"green")
            gauge_colors(p,112,"neutral")
            p.screen.image.save("build/smoke/combat-gauges.png")
            print("PASS: A performs one round despite enabled automation; native gauges and observed shield/damage HUD")
        finally:p.stop(save=False)

def check_amber_hull(rom,planner):
    with TemporaryDirectory(prefix="starport-amber-hull-") as tmp:
        local=Path(tmp)/"amber.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-amber-hull"]))
        p=boot(local)
        try:
            before=raw(p)
            press(p,"a",1200)
            assert "Battle round: 0" in screen_lines(p)
            gauge_colors(p,32,"amber")
            p.screen.image.save("build/smoke/combat-amber-hull-color.png")
            assert raw(p)==before
        finally:p.stop(save=False)

def check_manual_retreat(rom,planner):
    with TemporaryDirectory(prefix="starport-manual-retreat-") as tmp:
        local=Path(tmp)/"retreat.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-flee"]))
        p=boot(local)
        try:
            press(p,"a",1200)
            initial=raw(p)
            baseline=screen_lines(p)
            press(p,"down")
            rows=screen_lines(p)
            assert "> FLEE" in rows and rows[:10]==baseline[:10],rows
            assert raw(p)==initial
            press(p,"a",180)
            rows=screen_lines(p)
            assert rows[9]=="Battle round: 1" and "> FLEE" in rows,rows
            assert "A: Stop B: Stop" not in rows
            assert all(p.memory[0xfe03+4*i]&0x20 for i in range(18)), "Manual retreat reversed"
            assert not p.memory[0xfe00+4*36], "Exhaust stayed on after coasting"
            press(p,"up")
            assert "> ATTACK" in screen_lines(p) and screen_lines(p)[10]==rows[10]
            press(p,"down")
            assert screen_lines(p)==rows,"Menu redraw changed revealed damage or action content"
            press(p,"a",180)
            rows=screen_lines(p)
            assert rows[9]=="Battle round: 2" and "> FLEE" in rows,rows
            assert raw(p)==initial,"Manual retreat changed RAM-only save policy"
            print("PASS: manual retreat remains selected, browsing retains last revealed damage, no extra rounds")
        finally:p.stop(save=False)

def check_safety_while_boosting(rom,planner,kind,reason):
    with TemporaryDirectory(prefix="starport-boost-safety-") as tmp:
        local=Path(tmp)/"safety.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+kind+"-stop"]))
        p=boot(local)
        try:
            press(p,"a",1200)
            initial=raw(p)
            p.button_press("select");p.tick(2,render=False);p.button_release("select")
            wait_for(p,lambda: "AUTO ATTACK" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            assert "Battle round: 1" in screen_lines(p),screen_lines(p)
            sprite=lambda n:tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            if kind=="shield":
                assert all(sprite(n)[0] and sprite(n)[2]==214 for n in range(32,36))
                p.tick(1,render=True)
                p.screen.image.save("build/smoke/combat-wide-shield-weak.png")
            p.button_press("right")
            wait_for(p,lambda: "Battle round: 2" in screen_lines(p) and reason in screen_lines(p))
            p.tick(1,render=True)
            rows=screen_lines(p)
            assert rows[9]=="Battle round: 2" and reason in rows and "A: Stop B: Stop" not in rows,rows
            assert not(p.memory[0xff40]&4) and all(sprite(n)[0] and sprite(n)[2]<210 for n in range(31,36))
            impact=tuple(p.memory[0xfe00+4*38:0xfe00+4*39])
            loss=int(rows[10].rsplit("H-",1)[1])
            assert impact[0] and impact[2]==(220 if loss else 255),(kind,rows,impact)
            p.screen.image.save(f"build/smoke/combat-{kind}-revealed-impact.png")
            if kind=="shield":
                assert rows[10].startswith("S 0/100 H-"),rows
                assert bytes(p.memory[0,0x9800+2*32+14:0x9800+2*32+19])==bytes(5)
                # Both numeric and graphic status must reflect the same
                # revealed hull. Compare every 8px fill tile.
                value=int(rows[7].split()[2].split("/")[0])
                maximum=int(rows[7].split()[2].split("/")[1])
                fill=value*40//maximum
                expected=bytes(max(0,min(8,fill-i*8)) for i in range(5))
                assert bytes(p.memory[0,0x9800+2*32+4:0x9800+2*32+9])==expected
            p.button_release("right");p.tick(120,render=False)
            assert screen_lines(p)==rows and raw(p)==initial
            if kind=="shield":
                p.tick(1,render=True)
                gauge_colors(p,112,"red")
            p.screen.image.save(f"build/smoke/combat-{kind}-pause.png")
            print(f"PASS: real {kind} damage pauses after reveal despite held Right",flush=True)
        finally:p.stop(save=False)

def check_shield_only(rom,planner,reduced):
    with TemporaryDirectory(prefix="starport-shield-fx-") as tmp:
        local=Path(tmp)/"shields.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-shield-only"]))
        p=boot(local)
        try:
            if reduced:
                open_title_menu(p)
                press(p,"right");press(p,"a");press(p,"b")
            press(p,"a",1200)
            initial=raw(p)
            assert "Battle round: 0" in screen_lines(p)
            sprite=lambda n:tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert not sprite(38)[0] and not sprite(39)[0]
            p.button_press("a");p.tick(2,render=False);p.button_release("a")
            wait_for(p,lambda: "Battle round: 1" in screen_lines(p) and
                screen_lines(p)[10].endswith("H-0") and "> ATTACK" in screen_lines(p))
            p.tick(1,render=True)
            rows=screen_lines(p)
            shield=int(rows[10].split()[1].split("/")[0])
            assert 0<shield<100 and "Your hull: 100/100" in rows and "Enemy hull: 200" in rows,rows
            assert sprite(38)[:3]==(72,24,219) and sprite(39)[:3]==(48,120,219),(sprite(38),sprite(39))
            for y in range(144):
                assert sum(bool(sprite(n)[0]) and 0<=y-(sprite(n)[0]-16)<8 for n in range(40))<=10
            if reduced:
                assert not sprite(36)[0] and not sprite(37)[0]
                p.tick(32,render=True)
                assert sprite(38)[0] and sprite(39)[0],"Reduced motion lost static impact"
            p.screen.image.save("build/smoke/combat-shield-only-"+("static" if reduced else "motion")+".png")
            assert raw(p)==initial,"Visual effect wrote SRAM"
            print(f"PASS: mutual shield-only impact; {'static reduced motion' if reduced else 'normal motion'}",flush=True)
        finally:p.stop(save=False)

def check_wide_aura_motion(rom,planner,mode,tile,reduced=False):
    with TemporaryDirectory(prefix="starport-wide-aura-") as tmp:
        local=Path(tmp)/"aura.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            if reduced:
                open_title_menu(p)
                press(p,"right");press(p,"a");press(p,"b")
            press(p,"a",1200)
            initial=raw(p)
            p.button_press("select");p.tick(2,render=False);p.button_release("select")
            wait_for(p,lambda: "AUTO ATTACK" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
            sprite=lambda n:tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert all(sprite(n)[0] and sprite(n)[2]==tile for n in range(32,36)),(mode,[sprite(n) for n in range(32,36)])
            assert [sprite(n)[3] for n in range(32,36)]==[0x0a,0x2a,0x4a,0x6a]
            assert "Battle round: 1" in screen_lines(p)
            base=tuple(sprite(n)[1] for n in (0,14))
            positions=set()
            launch=set()
            enemy_arc=False
            for _ in range(13):
                p.tick(1,render=True)
                assert "Battle round: 1" in screen_lines(p),"Animation advanced a round"
                assert sprite(32)[1]==sprite(0)[1]-8
                assert sprite(33)[1]==sprite(0)[1]+56
                assert sprite(34)[1]==sprite(32)[1] and sprite(35)[1]==sprite(33)[1]
                assert sum(bool(sprite(n)[0]) for n in range(40))<=40
                if sprite(29)[0]:
                    assert not reduced and sprite(36)[0] and sprite(36)[3]&0x20
                    assert not sprite(30)[0] and not sprite(31)[0]
                    assert not any(sprite(n)[0] for n in (37,38,39))
                    launch.add((sprite(29)[1],sprite(36)[1]))
                    if mode=="shield-only":
                        p.screen.image.save("build/smoke/combat-wide-volley-crossing.png")
                if sprite(37)[0]:
                    assert all(sprite(n)[0] and sprite(n)[2]==208 for n in range(36,40))
                    assert not sprite(29)[0] and sprite(30)[0] and not sprite(31)[0]
                    assert [sprite(n)[3] for n in range(36,40)]==[0x0a,0x2a,0x4a,0x6a]
                    assert sprite(36)[1]==sprite(14)[1]-8 and sprite(37)[1]==sprite(14)[1]+56
                    enemy_arc=True
                    if mode=="shield-only":
                        p.screen.image.save("build/smoke/combat-wide-enemy-absorption"+("-static" if reduced else "")+".png")
                for y in range(144):
                    assert sum(bool(sprite(n)[0]) and 0<=y-(sprite(n)[0]-16)<16 for n in range(40))<=10
                positions.add((sprite(0)[1],sprite(14)[1]))
                if (sprite(0)[1],sprite(14)[1])!=(16,104) or reduced:
                    p.screen.image.save("build/smoke/combat-wide-aura-"+mode+("-static" if reduced else "")+".png")
            if reduced:
                assert positions=={(16,104)},positions
                assert not sprite(28)[0] and not sprite(29)[0] and not launch
            else:
                # Firefly is size 1 (four pixels); Termite size 4 (one).
                assert (20,103) in positions and (16,104) in positions,positions
                assert len(launch)>=1,launch
            assert enemy_arc,"Actual absorbed enemy hit did not show the temporary arc"
            assert raw(p)==initial
            press(p,"a",120)
            assert not(p.memory[0xff40]&4) and all(sprite(n)[0] and sprite(n)[2]<210 for n in range(31,36))
            assert "Battle round: 1" in screen_lines(p) and raw(p)==initial
            print(f"PASS: {mode} native wide shield corners, class-dependent motion, scanline budget and immediate stop",flush=True)
        finally:p.stop(save=False)

def check_equipment_style(rom,planner,mode,shot_tile,ring_tile):
    with TemporaryDirectory(prefix="starport-equipment-fx-") as tmp:
        local=Path(tmp)/"style.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-style-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            before=raw(p)
            sprite=lambda n:tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert not sprite(37)[0] and not sprite(38)[0] and not sprite(39)[0]
            p.button_press("a");p.tick(2,render=False);p.button_release("a")
            wait_for(p,lambda: "Battle round: 1" in screen_lines(p) and
                sprite(37)[0] and sprite(37)[2]==shot_tile and not sprite(37)[3]&0x20)
            assert sprite(38)[2]==ring_tile and sprite(38)[0] and sprite(39)[2]==219
            p.tick(1,render=True)
            p.screen.image.save("build/smoke/combat-style-"+mode+".png")
            wait_for(p,lambda: sprite(37)[0] and sprite(37)[3]&0x20,12)
            assert sprite(37)[2]==221,"Observed opponent pulse volley must differ from our weapon"
            p.tick(20,render=True)
            assert not sprite(37)[0] and raw(p)==before
            print(f"PASS: actual {mode} volley and shield style, observed enemy pulse",flush=True)
        finally:p.stop(save=False)

def check_wear(rom,planner):
    with TemporaryDirectory(prefix="starport-wear-") as tmp:
        local=Path(tmp)/"wear.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-style-wear"]))
        p=boot(local)
        try:
            press(p,"a",1200);p.tick(1,render=True)
            initial=raw(p)
            assert "Your hull: 51/100" in screen_lines(p) and "Enemy hull: 101" in screen_lines(p)
            boxes=((8,48,56,72),(108,24,156,48))
            pixels=lambda:[p.screen.image.convert("RGB").crop(b).tobytes() for b in boxes]
            healthy=pixels()
            p.screen.image.save("build/smoke/combat-wear-before.png")
            press(p,"a",180)
            rows=screen_lines(p)
            assert "Battle round: 1" in rows and 25<int(rows[7].split()[2].split("/")[0])<=50 and 50<int(rows[8].split()[2])<=100,rows
            damaged=pixels()
            assert all(a!=b for a,b in zip(healthy,damaged)), "Both real hull bands should visibly change"
            p.screen.image.save("build/smoke/combat-wear-after.png")
            press(p,"start",120);p.stop();p=boot(local);press(p,"a",1200);p.tick(1,render=True)
            assert pixels()==damaged,"Reload must reconstruct wear from actual hull values"
            assert raw(p)!=initial
            print("PASS: both hulls visibly darken on crossing 50%; cold resume reconstructs condition",flush=True)
        finally:p.stop(save=False)

def check_wreck(rom,planner,mode):
    # A real production-rule kill, never a UI-injected terminal outcome.
    with TemporaryDirectory(prefix="starport-wreck-fx-") as tmp:
        local=Path(tmp)/"wreck.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-wreck"+("-"+mode if mode in ("auto","small","medium") else "")]))
        p=boot(local)
        try:
            if mode=="reduced":
                open_title_menu(p)
                press(p,"right");press(p,"a");press(p,"b")
            press(p,"a",1200)
            initial=raw(p);foreign=[raw(p,i) for i in range(1,4)]
            sprite=lambda n:tuple(p.memory[0xfe00+4*n:0xfe00+4*n+4])
            assert "Battle round: 0" in screen_lines(p) and "Enemy hull: 1" in screen_lines(p)
            button="select" if mode=="auto" else "a"
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            if mode=="auto":
                wait_for(p,lambda: "AUTO ATTACK" in screen_lines(p) and "Battle round: 1" in screen_lines(p) and "A: Stop B: Stop" in screen_lines(p))
                assert p.memory[0xff40]&4 and sprite(14)[2]==168 and raw(p)==initial
            bounty="Bounty +%u cr" % ({"small":25,"medium":150}.get(mode,450))
            wait_for(p,lambda: bounty in screen_lines(p) and
                "> PASS" in screen_lines(p) and "SALVAGE HOLD" in screen_lines(p))
            p.tick(1,render=True)
            rows=screen_lines(p)
            assert "Enemy hull: 0" in rows and "Battle round: "+("2" if mode=="auto" else "1") in rows,rows
            assert not any(sprite(n)[0] for n in range(36,40))
            assert raw(p)==initial,"Wreck animation must not change SRAM"
            if mode!="reduced":
                assert sprite(18)[2]==207,(mode,sprite(18))
                p.screen.image.save("build/smoke/combat-wreck-"+mode+"-burst.png")
                wait_for(p,lambda:sprite(18)[2]==219,12)
                p.tick(1,render=True)
                p.screen.image.save("build/smoke/combat-wreck-"+mode+"-scatter.png")
                wait_for(p,lambda:sprite(18)[2]==231,12)
            else:
                assert sprite(18)[2]==231
            p.tick(20,render=True)
            final=p.screen.image.convert("RGB").crop((120,24,152,48)).tobytes()
            for y in range(3):
                for x in range(4):
                    assert sprite(18+y*4+x)==(40+y*8,128+x*8,231+y*4+x,15)
            assert screen_lines(p)==rows and raw(p)==initial
            p.screen.image.save("build/smoke/combat-wreck-"+mode+"-settled.png")
            # Manual checkpoint and cold resume retain the actual wreck,
            # not a replayed explosion or a restored intact ship.
            press(p,"start",120);committed=raw(p)
            assert committed!=initial and [raw(p,i) for i in range(1,4)]==foreign
            p.stop();p=boot(local);press(p,"a",1200)
            assert sprite(18)[2]==231 and "Enemy hull: 0" in screen_lines(p)
            assert p.screen.image.convert("RGB").crop((120,24,152,48)).tobytes()==final
            assert raw(p)==committed
            press(p,"down")
            assert "> SALVAGE HOLD" in screen_lines(p)
            press(p,"a",1200)
            assert "SPACE ENCOUNTER" not in screen_lines(p) and raw(p)!=committed
            assert [raw(p,i) for i in range(1,4)]==foreign
            print(f"PASS: {mode} real wreck burst/debris, unchanged checkpoint policy and cold resume/salvage",flush=True)
            return final
        finally:p.stop(save=False)

def check_skip_wreck(rom,planner):
    # A pass can be accepted while the first burst is visible. The art
    # does not introduce an input gate or a second confirmation step.
    with TemporaryDirectory(prefix="starport-wreck-skip-") as tmp:
        local=Path(tmp)/"skip.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-wreck"]))
        p=boot(local)
        try:
            press(p,"a",1200)
            p.button_press("a");p.tick(2,render=False);p.button_release("a")
            wait_for(p,lambda: "Bounty +450 cr" in screen_lines(p) and "> PASS" in screen_lines(p))
            assert p.memory[0xfe00+4*18+2]==207
            press(p,"b",1200)
            assert "SPACE ENCOUNTER" not in screen_lines(p),"Pass was swallowed by explosion"
        finally:p.stop(save=False)

if __name__=="__main__":
    rom,planner=map(Path,sys.argv[1:3])
    for mode,button,label,target in (
        ("attack","select","AUTO ATTACK",30),("flee","b","AUTO RETREAT",30),
        ("fast","select","AUTO ATTACK",14),("slow","select","AUTO ATTACK",45),
        ("low-hull","select","AUTO ATTACK",30)):
        check(rom,planner,mode,button,label,target)
    check_boost(rom,planner,"attack","select","AUTO ATTACK",30)
    check_boost(rom,planner,"slow","select","AUTO ATTACK",45)
    check_boost(rom,planner,"flee","b","AUTO RETREAT",30)
    check_art(rom,planner,"attack","select","AUTO ATTACK")
    check_art(rom,planner,"flee","b","AUTO RETREAT")
    check_one_round(rom,planner)
    check_amber_hull(rom,planner)
    check_manual_retreat(rom,planner)
    check_safety_while_boosting(rom,planner,"shield","PAUSED: SHIELDS DOWN")
    check_safety_while_boosting(rom,planner,"heavy","PAUSED: HEAVY HIT")
    check_shield_only(rom,planner,False)
    check_shield_only(rom,planner,True)
    for mode,tile in (("shield-only",208),("style-beam",210),("style-military",212),("style-morgan",214)):
        check_wide_aura_motion(rom,planner,mode,tile)
    check_wide_aura_motion(rom,planner,"shield-only",208,True)
    for mode,shot_tile,ring_tile in (("beam",250,252),("military",222,253),("morgan",223,254)):
        check_equipment_style(rom,planner,mode,shot_tile,ring_tile)
    check_wear(rom,planner)
    debris=[check_wreck(rom,planner,mode) for mode in ("manual","auto","reduced","small","medium")]
    assert debris[0]==debris[1]==debris[2] and len({debris[0],debris[3],debris[4]})==3
    check_skip_wreck(rom,planner)
    for when in (2,16,28):
        check_cancel(rom,planner,when)
    print("PASS: RAM-only combat, hold-fast/release, cancel during preparation and near reveal, exact rollback, timed speeds, save/resume and bank isolation")
