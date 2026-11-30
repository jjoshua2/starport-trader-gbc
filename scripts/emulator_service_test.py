#!/usr/bin/env python3
"""Real controller, read-only quote, affordable combined service and save semantics."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil, subprocess, sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option
from emulator_autosave_test import raw

def check(rom,planner):
    with TemporaryDirectory(prefix="starport-quick-service-") as tmp:
        local=Path(tmp)/"service.gbc";shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--quick-service"]))
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            before=raw(p)
            open_hub_option(p,"SERVICE SHIP")
            rows=screen_lines(p)
            assert rows[3]=="SERVICE SHIP" and rows[10]=="> FUEL + REPAIR",rows
            assert rows[12:15]==["Fuel +5: 10 cr","Hull +15: 15 cr","Total: 25 cr"],rows
            press(p,"up")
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
            assert rows[15]=="Service complete" and "A: CONFIRM SERVICE" not in rows,rows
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
def check_tips(rom,planner):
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
            assert p.memory[1,0x9800+3*32]==5 and p.memory[1,0x9800+11*32]==7
            assert p.memory[0,0x9800+5*32+1]==200
            p.tick(1,render=True)
            Path("build/smoke").mkdir(parents=True,exist_ok=True)
            p.screen.image.save("build/smoke/service-tip-fuel.png")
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
            press(p,"down")
            assert screen_lines(p)[12]=="> NO"
            press(p,"up")
            assert screen_lines(p)[11]=="> YES"
            p.tick(1,render=True)
            p.screen.image.save("build/smoke/service-tip-repair.png")
            press(p,"a")
            rows=screen_lines(p)
            assert rows[3]=="Credits: 970" and "Fuel 14/14" in rows[4],rows
            assert p.memory[1,0x9800+3*32]==0 and p.memory[1,0x9800+11*32]==0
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
            assert rows[3]=="Credits: 160" and "Fuel 0/" not in rows[4],rows
            assert "Fuel 14/14" not in rows[4],rows
            press(p,"left")
            press(p,"a")
            assert screen_lines(p)[10]=="Quantity: 1 / 8",screen_lines(p)
            press(p,"b")
            press(p,"b")
            press(p,"right")
            assert screen_lines(p)[14]!="NO ROUTES IN RANGE"
            print("PASS: auto arrival buys minimum departure fuel and preserves eight cargo units of trading cash")
        finally:p.stop(save=False)

if __name__=="__main__":
    rom,planner=map(Path,sys.argv[1:3])
    check(rom,planner)
    check_tips(rom,planner)
    check_smart_service(rom,planner)
