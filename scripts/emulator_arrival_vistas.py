#!/usr/bin/env python3
"""Exact native VRAM evidence for all eight public tech levels."""
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import subprocess
import sys
from emulator_defeat_test import boot, press, screen_lines, open_hub_option
from emulator_interrupted_save import cartridge
from emulator_port_test import GOVERNMENT_NAMES

GROUPS=(0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2)
# Retain the nine reviewed native captures and cover every remaining
# reachable architecture-tier/motif combination. Original government
# min/max technology bounds exclude commercial/research in tiers 0/1
# and ceremonial in tier 3.
SAMPLES=((0,0),(1,2),(2,0),(3,3),(4,1),(5,4),(6,3),(7,4),(4,3),
         (0,3),(2,2),(4,0),(4,2),(6,0),(6,1))
EXPECTED_PAIRS={(tier,motif) for tier, motifs in enumerate(
    ((0,2,3),(0,2,3),(0,1,2,3,4),(0,1,3,4))) for motif in motifs}


def expected_art(tier,accent):
    src=(Path(__file__).resolve().parents[1]/"src"/f"arrival_vista_{tier}_tiles.h").read_text()
    def array(name):
        match=re.search(r"\b"+name+r"\[[^=]+?=\{([\s\S]*?)\};",src)
        assert match,name
        return bytes(map(int,re.findall(r"\d+",match.group(1))))
    common=array("vista_common")
    extra=array(f"vista_extra_{accent}")
    maps=array("vista_maps")
    attrs=array("vista_attrs")
    assert len(maps)==5*280 and len(attrs)==280
    return common+extra,maps[accent*280:(accent+1)*280],attrs


def capture(rom,planner,tech,accent,out,*,finish="b"):
    with TemporaryDirectory(prefix="starport-arrival-vista-") as temp:
        local=Path(temp)/"vista.gbc"
        shutil.copyfile(rom,local)
        saved=subprocess.check_output([planner.resolve(),f"--arrival-vista-{tech}{accent}"])
        local.with_suffix(".gbc.ram").write_bytes(saved)
        p=boot(local)
        try:
            press(p,"a",settle=1200)
            snapshot=bytes(p.memory[0,0xA000:0xBFFF])+bytes([p.memory[0,0xBFFF]])
            layout={}
            for line in subprocess.check_output([planner.resolve(),"--arrival-art-layout"],input=snapshot).decode().splitlines():
                name,t,g,near=line.split()
                layout[name]=(int(t),int(g),int(near))
            targets={name for name,(t,g,near) in layout.items()
                     if t==tech and GROUPS[g]==accent and near}
            assert targets,(tech,accent)
            open_hub_option(p,"GALAXY MAP")
            for _ in range(120):
                target=screen_lines(p)[14]
                if target in targets:break
                press(p,"down",settle=30)
            else:raise AssertionError("reachable variant missing")
            press(p,"a")
            rows=screen_lines(p)
            # Public baseline review combines T# and government at row4;
            # earlier terminals use row5 or6. Identify the layout
            # from its real header, then require the exact destination
            # and public technology index in its declared cells.
            new_layout=rows[0].startswith("NAVIGATOR") and rows[10] in ("VOYAGE COSTS","KNOWN QUEST TARGET")
            assert rows[3]==f"Target: {target}",rows
            if rows[5]=="Police/Pirates base":
                assert rows[4]==f"T{tech} {GOVERNMENT_NAMES[layout[target][1]]}",rows
            else:
                fields=rows[5 if new_layout else 6].split()
                assert fields==["Tech",str(tech),"Govt",str(layout[target][1])],rows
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
            else:raise AssertionError((tech,accent,target,"approach not published",rows))
            patterns,maps,expected_attrs=expected_art(tech//2,accent)
            assert attrs==expected_attrs,(tech,accent,"wrong palette attributes")
            cells=bytes(v for y in range(14)
                        for v in p.memory[0,0x9800+32*y:0x9800+32*y+20])
            assert cells==maps,(tech,accent,"wrong selected scene map")
            unsigned=bool(p.memory[0xff40]&0x10)
            def tile(v):
                addr=0x8000+v*16 if unsigned else 0x9000+16*(v if v<128 else v-256)
                return bytes(p.memory[1,addr:addr+16])
            geometry=b"".join(tile(v) for v in cells)
            assert geometry==b"".join(patterns[v*16:(v+1)*16] for v in maps),(tech,accent,"wrong VRAM pixels")
            pixels=p.screen.image.convert("RGB")
            assert len(pixels.crop((0,0,160,112)).getcolors())>12
            if finish=="b":
                pixels.save(out/f"arrival-tech-{tech}-accent-{accent}.png")
            # The controller has already durably saved the generated voyage
            # before presenting the optional animation. Finishing it must
            # not spend money, accept an encounter, or write another save.
            checkpoint=cartridge(p)
            if finish=="timeout":
                p.tick(122,render=True)
            else:
                assert finish in ("a","b")
                press(p,finish,settle=120)
            rows=screen_lines(p)
            assert rows[14]!="ARRIVING AT" and target in rows,rows
            after=cartridge(p)
            assert after==checkpoint,(tech,accent,finish,"arrival changed committed cartridge state")
            print(f"Tech {tech} government {layout[target][1]} accent {accent}: {frames} frames including warp; finish={finish}",flush=True)
            return geometry,target,tuple(rows),after
        finally:
            p.stop(save=False)


def main(rom,planner):
    out=Path("build/smoke")
    out.mkdir(parents=True,exist_ok=True)
    assert {(t//2,a) for t,a in SAMPLES}==EXPECTED_PAIRS
    results=[capture(rom,planner,t,a,out) for t,a in SAMPLES]
    scenes=[result[0] for result in results]
    assert len(set(scenes))==len(scenes),"Different sampled tier/accent combinations share geometry"
    # Identical real fixture, route and pre-warp input sequence. Compare
    # the complete committed four-bank SRAM and visible next page with
    # the B-skip control, not merely the same destination name.
    tech,accent=SAMPLES[0]
    for finish in ("a","timeout"):
        actual=capture(rom,planner,tech,accent,out,finish=finish)
        assert actual==results[0],(finish,"arrival finish path changed the scene, destination, next page or saved voyage")
    print("PASS: all 8 public tech levels, all 15 legal tier/motif combinations, exact 280-cell VRAM, A/B/timeout voyage parity")


if __name__=="__main__":
    main(Path(sys.argv[1]),Path(sys.argv[2]))
