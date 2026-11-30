#!/usr/bin/env python3
"""Real-ROM speculative combat: fixed visible cadence, cancel before publish."""
from pathlib import Path
from tempfile import TemporaryDirectory
from binascii import crc_hqx
import shutil
import subprocess
import sys
from emulator_encounter_actions import boot, press, screen_lines
from emulator_autosave_test import raw
from emulator_interrupted_save import newest

def rounds(p):
    rows=screen_lines(p)
    assert rows[9].startswith("Battle round: "),rows
    return int(rows[9].split(":")[1])

def wait_for(p,predicate,budget=180):
    for frame in range(1,budget+1):
        p.tick(1,render=False)
        if predicate():return frame
    raise AssertionError(screen_lines(p))

def record(data,index,size):
    return data[index*size:(index+1)*size]

def check(rom,planner,mode,button,label,target,cancel_at=None):
    with TemporaryDirectory(prefix="starport-staged-combat-") as tmp:
        local=Path(tmp)/"combat.gbc"
        shutil.copyfile(rom,local)
        local.with_suffix(".gbc.ram").write_bytes(subprocess.check_output(
            [str(planner.resolve()),"--continuous-"+mode]))
        p=boot(local)
        try:
            press(p,"a",1200)
            assert rounds(p)==0
            initial=raw(p)
            size=14+int.from_bytes(initial[6:8],"little")
            _,seq=newest(initial,size)
            foreign=[raw(p,i) for i in range(1,4)]
            p.button_press(button);p.tick(2,render=False);p.button_release(button)
            if mode=="low-hull":
                p.tick(300,render=False)
                assert rounds(p)==1 and "ANY BUTTON: STOP" not in screen_lines(p)
                assert newest(raw(p),size)[1]==seq+1
                return
            wait_for(p,lambda: label in screen_lines(p) and "ANY BUTTON: STOP" in screen_lines(p))
            assert rounds(p)==1
            first=raw(p)
            active,number=newest(first,size)
            assert number==seq+1
            committed=record(first,active,size)
            seen_prepared=False;pending=None
            cut=None
            for elapsed in range(1,target+8):
                p.tick(1,render=False)
                bank=raw(p);index,number=newest(bank,size)
                if rounds(p)==2:
                    assert cancel_at is None,(mode,elapsed,"revealed after cancel")
                    assert number==seq+2 and seen_prepared,(mode,elapsed)
                    assert target-2<=elapsed<=target+4,(mode,elapsed,target)
                    print(f"{mode}: complete visible interval {elapsed} frames ({elapsed*70224/4194304:.3f}s)",flush=True)
                    break
                # A commit may precede the VRAM copy by a fraction of a frame.
                assert rounds(p)==1 and number in (seq+1,seq+2),(mode,elapsed)
                if number==seq+2:
                    assert cancel_at is None and elapsed>=target-2,(mode,elapsed)
                    continue
                assert record(bank,active,size)==committed
                other=record(bank,active^1,size)
                if other[:4]==b"\x00TG1" and int.from_bytes(other[8:12],"little")==seq+2:
                    assert crc_hqx(other[4:12]+other[14:],0xffff)==int.from_bytes(other[12:14],"little")
                    seen_prepared=True;pending=other;cut=bank+b"".join(foreign)
                if cancel_at==elapsed:
                    # Two-frame tap, including during synchronous CRC work.
                    p.button_press("a");p.tick(2,render=False);p.button_release("a")
                    p.tick(180,render=False)
                    assert rounds(p)==1 and "ANY BUTTON: STOP" not in screen_lines(p)
                    restored=raw(p)
                    assert newest(restored,size)[1]==seq+1
                    assert record(restored,0,size)==record(restored,1,size)==committed
                    assert [raw(p,i) for i in range(1,4)]==foreign
                    print(f"{mode}: canceled at frame {elapsed}; exact previous CRC record and redundancy restored",flush=True)
                    if pending is not None:
                        # Repeat the exact canceled action. Same RNG and
                        # full payload as the unseen candidate; no reroll.
                        p.button_press(button);p.tick(2,render=False);p.button_release(button)
                        wait_for(p,lambda: screen_lines(p)[9]=="Battle round: 2" and "ANY BUTTON: STOP" in screen_lines(p))
                        bank=raw(p);idx,num=newest(bank,size)
                        assert num==seq+2 and record(bank,idx,size)[4:]==pending[4:]
                    return
            else:raise AssertionError((mode,screen_lines(p)))
            assert cut is not None
            # Stop immediately, before constructing a second emulator.
            press(p,"a",180)
            assert rounds(p)==2 and "ANY BUTTON: STOP" not in screen_lines(p)
            bank=raw(p);idx,num=newest(bank,size)
            assert num==seq+2 and [raw(p,i) for i in range(1,4)]==foreign
            hulls=screen_lines(p)[7:10]
            p.stop();p=boot(local);press(p,"a",1200)
            assert rounds(p)==2 and screen_lines(p)[7:10]==hulls
            p.tick(180,render=False)
            assert rounds(p)==2 and "ANY BUTTON: STOP" not in screen_lines(p)
            # Cold boot from an unpublished but complete candidate.
            separate=Path(tmp)/"cut.gbc";shutil.copyfile(rom,separate)
            separate.with_suffix(".gbc.ram").write_bytes(cut)
            q=boot(separate)
            try:
                press(q,"a",1200)
                assert rounds(q)==1 and "ANY BUTTON: STOP" not in screen_lines(q)
            finally:q.stop(save=False)
        finally:p.stop(save=False)

if __name__=="__main__":
    rom,planner=map(Path,sys.argv[1:3])
    for mode,button,label,target in (
        ("attack","select","AUTO ATTACK",32),("flee","b","AUTO RETREAT",32),
        ("fast","select","AUTO ATTACK",24),("slow","select","AUTO ATTACK",60),
        ("low-hull","select","AUTO ATTACK",32)):
        check(rom,planner,mode,button,label,target)
    for when in (4,16,30):
        check(rom,planner,"attack","select","AUTO ATTACK",32,cancel_at=when)
    print("PASS: staged CRC, fixed speeds, cancellation during preparation/deadline, exact RNG replay, cold boot, no extra round")
