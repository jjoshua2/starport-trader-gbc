#!/usr/bin/env python3
"""Same-font actual-ROM review driven by the shared quest catalog."""
import argparse
from pathlib import Path
import os
import subprocess
import sys
from tempfile import TemporaryDirectory
from PIL import Image, ImageDraw
from emulator_campaign_test import fixture, open_event, observed_scenes
from emulator_defeat_test import (boot, press, screen_lines, check_quest_offer,
                                  QUEST_SCENES, quest_scene_details, quest_art_rows)
from emulator_interrupted_save import cartridge, stride, sequence

ROOT=Path(__file__).resolve().parents[1]
REVIEWS={1:"STORY_QUEST_OFFERS_REVIEW",2:"STORY_QUEST_BATCH2_REVIEW",
         3:"STORY_QUEST_BATCH3_REVIEW",4:"STORY_QUEST_BATCH4_REVIEW",
         5:"STORY_QUEST_BATCH5_REVIEW",6:"STORY_QUEST_BATCH6_REVIEW",7:"STORY_QUEST_BATCH7_REVIEW",
         8:"STORY_QUEST_BATCH8_REVIEW",9:"STORY_QUEST_BATCH9_REVIEW",
         10:"STORY_QUEST_BATCH10_REVIEW"}

def configure(batch,wide):
    os.environ.update(STORY_FONT_REVIEW="1",STORY_WIDE_REVIEW="1",STORY_JAREK_REVIEW="1",
                      STORY_EXPERIMENT_REVIEW="1")
    for n,key in REVIEWS.items():
        os.environ[key]="1" if n<batch or (n==batch and wide) else "0"

def fixture_cases(scene):
    """Each additional case overrides only the disclosed state and expectations."""
    first={"fixture":scene["fixture"],"dynamic":scene.get("dynamic",{}),
           "objective":scene.get("objective"),"refusal":None,
           "creditAfter":scene.get("creditAfter"),
           "verifyAcceptance":scene.get("verifyAcceptance",False),
           "verifyEnding":scene.get("verifyEnding",False)}
    yield first
    if scene.get("refusalFixture"):
        yield dict(first,fixture=scene["refusalFixture"],refusal=scene["refusal"],
                   objective=None)
    for variant in scene.get("variants",[]):
        yield dict(first,**variant)

def screenshot_name(scene,case):
    if case["fixture"]==scene.get("refusalFixture"):
        return scene["fixture"]+"-refusal"  # maintain earlier artifact names
    return case["fixture"]+("-refusal" if case["refusal"] else "")

def assert_dialogue(p,scene,dynamic,wide):
    details=quest_scene_details(scene,dynamic)
    rows=screen_lines(p)
    positions=range(quest_art_rows(scene),16) if wide else [row[0] for row in scene["rows"]]
    for y,detail in zip(positions,details):
        assert rows[y]==detail,(scene["id"],y,detail,rows)

def purchase_state(planner,snapshot,accept=False):
    # The host planner uses the production SRAM decoder and accept rules,
    # not live emulator WRAM or a second implementation of the economy.
    flag="--quest-expected-accept" if accept else "--quest-purchase-state"
    return tuple(map(int,subprocess.check_output([str(planner),flag],
                     input=snapshot[:8192]).split()))

def diagnose_acceptance(planner,before,snapshot,out,name):
    """Only synthetic fixture SRAM; retain failing bytes for exact diagnosis."""
    before_bank=before[:8192]
    expected=subprocess.check_output([str(planner),"--quest-expected-save"],input=before_bank)
    assert len(expected)==8192
    size=stride(before_bank)
    for label,raw in (("before",before_bank),("actual",snapshot[:8192]),("host",expected)):
        (out/(name+"-"+label+".sram")).write_bytes(raw)
        print(name,label,"slot sequences",
              [sequence(raw[i*size:(i+1)*size],size) for i in range(2)],flush=True)
    got=snapshot[:8192]
    differences=[(i,got[i],expected[i]) for i in range(len(expected)) if got[i]!=expected[i]]
    print(name,"actual vs host differing bytes:",len(differences),differences[:32],flush=True)

def preview(rom,planner,wide,out,cases,batch):
    configure(batch,wide)
    accepted={}
    observed_scenes.clear()
    Path("build/smoke").mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory() as tmp:
        for scene in cases:
            title=scene["rows"][0][1]
            for case in fixture_cases(scene):
                name=case["fixture"]
                dynamic=case["dynamic"]
                blocked=bool(case["refusal"] and scene["id"] in ("wild","medicine","morgan_laser"))
                entry_warning=case["refusal"] if blocked else None
                os.environ["QUEST_OFFER_LATE_CAPTURE"]=str(out/(name+"-late.png"))
                fixture_rom=fixture(rom,planner,tmp,name)
                p=boot(fixture_rom)
                try:
                    press(p,"a",settle=1200)
                    before=cartridge(p)
                    open_event(p,title,dynamic=dynamic,warning=entry_warning,accept=not blocked)
                    assert_dialogue(p,scene,dynamic,wide)
                    if wide:check_quest_offer(p,title,warning=entry_warning,dynamic=dynamic,accept=not blocked)
                    if not case["refusal"]:
                        p.screen.image.save(out/(screenshot_name(scene,case)+".png"))
                    pixels=p.screen.image.convert("RGB").tobytes()
                    press(p,"b")
                    assert cartridge(p)==before,"Cancel changed SRAM"
                    press(p,"a")
                    assert p.screen.image.convert("RGB").tobytes()==pixels
                    if case["refusal"]:
                        press(p,"a",settle=1200)
                        rows=screen_lines(p)
                        assert rows[16 if wide else 13]==case["refusal"],rows
                        assert_dialogue(p,scene,dynamic,wide)
                        if wide:check_quest_offer(p,title,case["refusal"],dynamic,accept=not blocked)
                        p.screen.image.save(out/(screenshot_name(scene,case)+".png"))
                        press(p,"b")
                        assert cartridge(p)==before,"Refusal changed SRAM"
                        press(p,"a")
                        assert p.screen.image.convert("RGB").tobytes()==pixels
                        if wide:check_quest_offer(p,title,warning=entry_warning,dynamic=dynamic,accept=not blocked)
                    elif case["verifyEnding"]:
                        press(p,"a",settle=1200)
                        ending=screen_lines(p)
                        assert "MOON CLAIMED" in ending,ending
                        snapshot=cartridge(p)
                        assert snapshot!=before,"Moon claim did not persist"
                        expected=subprocess.check_output([str(planner),"--quest-expected-save"],input=before[:8192])
                        if snapshot[:8192]!=expected:
                            diagnose_acceptance(planner,before,snapshot,out,name)
                        assert snapshot[:8192]==expected,"Moon result/score/profile differs from host finish"
                        assert snapshot[8192:]==before[8192:],"Moon claim changed another career"
                        progress=subprocess.check_output([str(planner),"--profile-progress"],input=snapshot[:8192]).splitlines()
                        assert tuple(map(int,progress[0].split()))[:5][0]==1,progress
                        assert tuple(map(int,progress[0].split()))[3:5]==(1,1),progress
                        accepted[name]=snapshot
                        p.screen.image.save(out/(name+"-ending.png"))
                        press(p,"a")
                        rankings=screen_lines(p)
                        assert "1. MOON VICTORY" in rankings,rankings
                        assert next(row for row in ending if row.startswith("Score: ")) in rankings
                        p.stop()
                        p=boot(fixture_rom)
                        press(p,"a",settle=1200)
                        assert screen_lines(p)==ending,"Cold resume lost moon result"
                        press(p,"a")
                        assert screen_lines(p)==rankings,"Cold resume lost moon ranking"
                        assert cartridge(p)==snapshot,"Cold resume changed completed save"
                    elif case["objective"] or case["creditAfter"] is not None or case["verifyAcceptance"]:
                        press(p,"a",settle=1200)
                        assert "Event completed" in screen_lines(p)
                        if case["creditAfter"] is not None or case["verifyAcceptance"]:
                            snapshot=cartridge(p)
                            assert snapshot!=before,"Accepted event did not persist"
                            expected=purchase_state(planner,before,accept=True)
                            actual=purchase_state(planner,snapshot)
                            if actual!=expected:
                                diagnose_acceptance(planner,before,snapshot,out,name)
                            assert actual==expected,(name,actual,expected)
                            if case["creditAfter"] is not None:
                                assert actual[0]==case["creditAfter"],(name,actual)
                            if scene["id"]=="skill":
                                prior=purchase_state(planner,before)
                                assert sum(actual[2:6])==sum(prior[2:6])+1,(prior,actual)
                            elif scene["id"]=="record":
                                assert actual[1]==0,actual
                            elif scene["id"]=="merchant":
                                assert actual[6]==1,actual
                            elif scene["id"]=="tribble_buyer":
                                assert actual[6]==0,actual
                            elif scene["id"] in ("jarek_delivery","medicine_delivery","artifact_delivery"):
                                prior=purchase_state(planner,before)
                                if scene["id"]=="jarek_delivery":
                                    assert (prior[9],actual[9])==(1,2),(prior,actual)
                                    assert actual[12]==min(12,prior[12]+1),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                                elif scene["id"]=="medicine_delivery":
                                    assert (prior[10],actual[10])==(1,2),(prior,actual)
                                    assert sum(actual[2:6])==min(40,sum(prior[2:6])+2),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                                else:
                                    assert (prior[11],actual[11])==(1,0),(prior,actual)
                                    assert actual[0]==prior[0]+20000,(prior,actual)
                            elif scene["id"] in ("gemulon_rescued","gemulon_failed","compactor"):
                                prior=purchase_state(planner,before)
                                assert actual[0]==prior[0],(prior,actual)
                                if scene["id"]=="gemulon_rescued":
                                    assert (prior[13],actual[13])==(7,9),(prior,actual)
                                    assert actual[8]==15,actual
                                elif scene["id"]=="gemulon_failed":
                                    assert (prior[13],actual[13])==(8,11),(prior,actual)
                                    assert actual[16:18]==(0,0),actual
                                else:
                                    assert (prior[13],actual[13])==(9,10),(prior,actual)
                                    assert (prior[14],prior[15],actual[14],actual[15])==(3,14,18,18),(prior,actual)
                            elif scene["id"] in ("wild_delivery","reactor_delivery","morgan_laser"):
                                prior=purchase_state(planner,before)
                                assert actual[0]==prior[0],(prior,actual)
                                if scene["id"]=="wild_delivery":
                                    assert prior[18]==1 and actual[18:21]==(2,138,85),(prior,actual)
                                    assert actual[1]==0,actual
                                elif scene["id"]=="reactor_delivery":
                                    assert (prior[21],actual[21])==(5,21),(prior,actual)
                                    # Reactor age 5 has consumed two of its original 15 bays.
                                    assert (prior[23],actual[23])==(2,15),(prior,actual)
                                else:
                                    assert (prior[21],actual[21])==(21,22),(prior,actual)
                                    assert (prior[22],actual[22])==(-1,3),(prior,actual)
                            elif scene["id"] in ("monster_reward","dragonfly_reward","scarab_destroyed"):
                                prior=purchase_state(planner,before)
                                if scene["id"]=="monster_reward":
                                    assert (prior[24],actual[24])==(2,3),(prior,actual)
                                    assert actual[27]==0 and actual[0]==prior[0]+15000,(prior,actual)
                                elif scene["id"]=="dragonfly_reward":
                                    assert (prior[25],actual[25])==(5,6),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                                else:
                                    assert (prior[26],actual[26])==(2,3),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                            elif scene["id"] in ("lightning_shield","hull_upgrade","lottery"):
                                prior=purchase_state(planner,before)
                                if scene["id"]=="lightning_shield":
                                    assert (prior[25],actual[25])==(6,7),(prior,actual)
                                    assert (prior[28],actual[28],actual[29])==(-1,2,350),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                                elif scene["id"]=="hull_upgrade":
                                    assert (prior[26],actual[26])==(3,4),(prior,actual)
                                    assert actual[30:32]==tuple(v+50 for v in prior[30:32]),(prior,actual)
                                    assert actual[0]==prior[0],(prior,actual)
                                else:
                                    assert actual[0]==prior[0]+1000,(prior,actual)
                                    assert actual[32]==255 and prior[32]!=255,(prior,actual)
                            elif scene["id"] in ("experiment_stopped","experiment_failed"):
                                prior=purchase_state(planner,before)
                                assert actual[0]==prior[0],(prior,actual)
                                if scene["id"]=="experiment_stopped":
                                    assert prior[33]==1 and actual[33:35]==(13,0),(prior,actual)
                                else:
                                    assert prior[33:35]==(12,25) and actual[33:35]==(15,25),(prior,actual)
                                    assert actual[35]&1,actual
                            accepted[name]=snapshot
                        press(p,"b")
                        if case["objective"]:
                            press(p,"right")
                            rows=screen_lines(p)
                            if case["objective"]=="Daled: 10 warps left":
                                assert "Experiment at Daled" in rows,rows
                                assert rows[rows.index("Experiment at Daled")+1]=="10 warps left",rows
                            else:assert case["objective"] in rows,rows
                            if dynamic.get("wild_leaves"):
                                assert "Wild to Kravat" not in rows,rows
                finally:
                    p.stop(save=False)
    return accepted

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("old",type=Path);ap.add_argument("new",type=Path)
    ap.add_argument("planner",type=Path);ap.add_argument("--batch",type=int,choices=tuple(REVIEWS),default=1)
    args=ap.parse_args()
    old,new,planner=[p.resolve() for p in (args.old,args.new,args.planner)]
    batch=args.batch
    cases=[scene for scene in QUEST_SCENES.values() if scene["review"]==REVIEWS[batch]]
    out=ROOT/"build"/("quest-offers-review" if batch==1 else f"quest-batch{batch}-review")
    snapshots={}
    for label,rom,wide in (("old",old,False),("new",new,True)):
        dest=out/label
        dest.mkdir(parents=True,exist_ok=True)
        snapshots[label]=preview(rom,planner,wide,dest,cases,batch)
    assert snapshots["old"]==snapshots["new"],"Accepted event changed four-bank save bytes"
    if snapshots["new"]:
        print(f"PASS: {len(snapshots['new'])} accepted fixtures with exact host-rule and four-bank save parity")
    for scene in cases:
        for case in fixture_cases(scene):
            name=screenshot_name(scene,case)
            sheet=Image.new("RGB",(652,316),(16,20,30))
            draw=ImageDraw.Draw(sheet)
            for x,label,title in ((0,"old","Small illustration"),(332,"new","Art-first scene")):
                im=Image.open(out/label/(name+".png")).convert("RGB")
                assert im.size==(160,144)
                draw.text((x,3),title,fill="white")
                sheet.paste(im.resize((320,288),Image.Resampling.NEAREST),(x,25))
            sheet.save(out/(name+"-comparison.png"))
    configure(batch,True)
    with TemporaryDirectory() as tmp:
        subprocess.run([sys.executable,ROOT/"scripts/emulator_campaign_test.py",new,planner],cwd=tmp,env=dict(os.environ),check=True)
    print(f"PASS: {len(cases)} catalog-driven native quest scenes, dynamic states, refusals, cancellation, objectives and complete campaign replay")

if __name__=="__main__":
    main()
