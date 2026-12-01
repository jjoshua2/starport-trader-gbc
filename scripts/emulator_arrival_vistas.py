#!/usr/bin/env python3
"""Verify four cosmetic approach variants through ordinary legal travel."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option
from emulator_market_map_test import read_map_layout


def capture(rom,planner,kind,out):
    with TemporaryDirectory(prefix="starport-arrival-vista-") as temp:
        local=Path(temp)/"vista.gbc"
        shutil.copyfile(rom,local)
        saved=subprocess.check_output([planner.resolve(),f"--arrival-vista-{kind}"])
        local.with_suffix(".gbc.ram").write_bytes(saved)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            layout=read_map_layout(p,planner)
            targets={name for index,(name,entry) in enumerate(layout.items())
                     if index%4==kind and entry[2]}
            assert targets,layout
            open_hub_option(p,"GALAXY MAP")
            for _ in range(120):
                target=screen_lines(p)[14]
                if target in targets:break
                press(p,"down",settle=30)
            else:raise AssertionError("reachable variant missing")
            press(p,"a")
            assert f"Target: {target}" in screen_lines(p)
            p.button_press("a")
            for frames in range(1,121):
                p.tick(1,render=False)
                if frames==2:p.button_release("a")
                rows=screen_lines(p)
                attrs=bytes(v for y in range(14)
                            for v in p.memory[1,0x9800+32*y:0x9800+32*y+20])
                if rows[14]=="ARRIVING AT" and rows[15]==target and all(v&8 for v in attrs):
                    p.button_release("a")
                    p.tick(2,render=True)
                    break
            else:raise AssertionError((kind,target,"approach not published",rows))
            pixels=p.screen.image.convert("RGB")
            assert len(pixels.crop((0,0,160,112)).getcolors())>12
            pixels.save(out/f"arrival-vista-{kind}.png")
            # Check actual background geometry, not the moving ship sprite.
            unsigned=bool(p.memory[0xff40]&0x10)
            cells=bytes(v for y in range(14)
                        for v in p.memory[0,0x9800+32*y:0x9800+32*y+20])
            def tile(v):
                addr=0x8000+v*16 if unsigned else 0x9000+16*(v if v<128 else v-256)
                return bytes(p.memory[1,addr:addr+16])
            geometry=b"".join(tile(v) for v in cells)
            assert len(set(geometry[i:i+16] for i in range(0,len(geometry),16)))>30
            press(p,"b",settle=120)
            rows=screen_lines(p)
            assert rows[14]!="ARRIVING AT" and target in rows,rows
            print(f"Approach {kind} {target}: visible after {frames} frames; B skipped",flush=True)
            return geometry
        finally:
            p.stop(save=False)


def main(rom,planner):
    out=Path("build/smoke")
    out.mkdir(parents=True,exist_ok=True)
    scenes=[capture(rom,planner,k,out) for k in range(4)]
    assert len(set(scenes))==4,"cosmetic vistas reuse the same geometry"
    print("PASS: four distinct native arrivals, visible names, and normal skip")


if __name__=="__main__":
    main(Path(sys.argv[1]),Path(sys.argv[2]))
