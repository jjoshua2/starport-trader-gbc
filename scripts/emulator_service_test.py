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
if __name__=="__main__":check(Path(sys.argv[1]),Path(sys.argv[2]))
