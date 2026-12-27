#!/usr/bin/env python3
"""Play into a combat defeat and verify the result after a cartridge restart."""
from pathlib import Path
from functools import lru_cache
import re
import json
import shutil
import sys
import os
from tempfile import TemporaryDirectory

from pyboy import PyBoy
from emulator_ending_art_test import check_ending_art


def boot(rom):
    emulator = PyBoy(str(rom), window="null", sound_emulated=False, fast_mode=True)
    emulator.set_emulation_speed(0)
    emulator.tick(420)
    return emulator


def press(emulator, button, settle=240):
    emulator.button_press(button)
    emulator.tick(2)
    emulator.button_release(button)
    emulator.tick(settle)



@lru_cache(maxsize=1)
def splash_data():
    header=Path(__file__).resolve().parents[1]/"src/title_art_tiles.h"
    if not header.exists():return None
    src=header.read_text()
    def read(name):
        m=re.search(r"static const uint8_t "+name+r"\[\d+\] = \{(.*?)\};",src,re.S)
        assert m,name
        return bytes(int(v,16) for v in re.findall(r"0x[0-9a-f]+",m.group(1)))
    return tuple(read(n) for n in ("title_patterns","title_tiles","title_attrs","title_prompt_tiles","title_prompt_attrs"))

def splash_slot(p):
    """Read only the exact six-cell slot cue, never infer it from SRAM."""
    tiles=bytes(p.memory[0,0x9807:0x980d])
    if tiles[:5]!=bytes(ord(c)-32 for c in "SLOT ") or tiles[5] not in range(17,21):return None
    if bytes(p.memory[1,0x9807:0x980d])!=bytes([1])*6:return None
    # Production uses the canonical thin glyphs. Keep the generic title
    # recognizer compatible with the separate default-font diagnostic.
    if preview_font_active(p):
        body,_=font_preview_data()
        for tile in set(tiles):
            addr=glyph_address(p,tile)
            if bytes(p.memory[0,addr:addr+16])!=body[16*tile:16*(tile+1)]:return None
    return tiles[5]-17

def splash_state(p):
    """Recognize actual published splash, including save-dependent prompt.
    Never infer status from SRAM or change controller state."""
    data=splash_data()
    if data is None:return None
    patterns,tiles,attrs,prompts,prompt_attrs=data
    # First reject any other screen cheaply; then compare all visible
    # map cells, and immutable prompt glyphs in their actual VRAM bank.
    top=bytes(p.memory[0,0x9800:0x9814])
    cue=top!=tiles[:20]
    slot_hint=bytes(ord(c)-32 for c in "UP/DN")
    if cue and top[14:19]==slot_hint:
        tiles=tiles[:14]+slot_hint+tiles[19:]
        attrs=attrs[:14]+bytes([1])*5+attrs[19:]
    if cue and (top[:7]!=tiles[:7] or top[13:]!=tiles[13:20] or splash_slot(p) is None):return None
    prompt=bytes(p.memory[0,0x9a00:0x9a14])
    for index,state in enumerate(("empty","active","result","unreadable")):
        if prompt!=prompts[20*index:20*(index+1)]:continue
        expected=tiles[:320]+prompt+tiles[340:]
        if cue:expected=expected[:7]+top[7:13]+expected[13:]
        for row in range(18):
            address=0x9800+32*row
            if bytes(p.memory[0,address:address+20])!=expected[20*row:20*(row+1)]:break
            baseline=prompt_attrs[20*index:20*(index+1)] if row==16 else attrs[20*row:20*(row+1)]
            if cue and not row:baseline=baseline[:7]+bytes([1])*6+baseline[13:]
            actual=bytes(p.memory[1,address:address+20])
            if any(a!=b and not ((a&0xf8)==(b&0xf8) and
                   (((1<=row<6 or row in (16,17)) and a&7==6) or
                    (row==15 and b&7==5 and a&7==7)))
                   for a,b in zip(actual,baseline)):break
        else:
            for tile in set(prompt):
                address=glyph_address(p,tile)
                if bytes(p.memory[1,address:address+16])!=patterns[tile*16:(tile+1)*16]:break
            else:return state
    return None

def title_state(p):
    """Return actual title status on either diagnostic or shipping UI."""
    state=splash_state(p)
    if state is not None:return state
    rows=screen_lines(p)
    if rows[1]=="CAREER MENU" and rows[3].startswith("Active slot: "):
        status=rows[7]
    elif rows[12]=="START: NEW GAME" and rows[17].startswith("UP:SLOTS "):
        status=rows[13]
    else:return None
    return {"A: CONTINUE":"active","A: LAST RESULT":"result","SAVE UNREADABLE":"unreadable",
            "NEW? RIGHT: GUIDE":"empty","No saved career":"empty"}.get(status)

def open_title_menu(p,settle=240):
    """Enter the secondary menu explicitly; legacy title is its own menu."""
    assert title_state(p) is not None,screen_lines(p)
    if splash_state(p) is not None:
        press(p,"select",settle=settle)
        assert screen_lines(p)[1]=="CAREER MENU",screen_lines(p)
    return screen_lines(p)[1]=="CAREER MENU"


def assert_title_slot(p,slot,settle=240):
    """Inspect actual selected family slot, leaving its real menu open."""
    modern=open_title_menu(p,settle=settle)
    rows=screen_lines(p)
    label=f"Active slot: {slot+1}" if modern else f"UP:SLOTS {slot+1} R:HELP"
    assert label in rows,(slot,rows)

def return_to_splash(p,settle=240):
    """Explicitly leave the modern career menu; legacy title needs no key."""
    if screen_lines(p)[1]=="CAREER MENU":
        press(p,"left",settle=settle)
        assert splash_state(p) is not None,screen_lines(p)

@lru_cache(maxsize=16)
def terminal_data(frontier=False, *, tech=None):
    if tech is None:tech=0 if frontier else 7
    if tech==0:filename,prefix="frontier_port_tiles.h","frontier_"
    elif tech==7:filename,prefix="hub_landscape_tiles.h","terminal_"
    else:filename,prefix=f"port_{tech}_tiles.h",f"port_{tech}_"
    header=(Path(__file__).resolve().parents[1]/"src"/filename).read_text()
    def data(name):
        body=re.search(r"(?:static )?const uint8_t "+prefix+name+r"\[.*?\]=\{(.*?)\};",header,re.S).group(1)
        return tuple(map(int,re.findall(r"\d+",body)))
    signs=data("signs")
    return (data("map"),data("attrs"),
            tuple(tuple(signs[i:i+3]) for i in range(0,len(signs),3)),
            data("selected"),data("patterns"))

def terminal_scene_data(p):
    # Rows 0 and 2 of scenery never contain a selected sign, ship or
    # arrival notice. Match actual VRAM patterns, not only interned IDs.
    samples=[(y,tuple(p.memory[0,0x9800+(y+3)*32:0x9800+(y+3)*32+20]),
                tuple(p.memory[1,0x9800+(y+3)*32:0x9800+(y+3)*32+20])) for y in (0,2)]
    for tech in range(8):
        candidate=terminal_data(tech=tech)
        if any(m!=candidate[0][20*y:20*y+20] or a!=candidate[1][20*y:20*y+20]
               for y,m,a in samples):continue
        patterns=candidate[4]
        for v in {v for _,m,_ in samples for v in m}:
            k=v if v<91 else v-6
            addr=glyph_address(p,v)
            if tuple(p.memory[1,addr:addr+16])!=patterns[16*k:16*(k+1)]:break
        else:return candidate
    return terminal_data()

def terminal_label(p,item):
    m,attrs,signs,selected,_=terminal_scene_data(p)
    x,y,w=signs[item]
    start=20*y+x
    off=0x9800+32*(y+3)+x
    actual=tuple(p.memory[0,off:off+w])
    ink=tuple(p.memory[1,off:off+w])
    base=m[start:start+w]
    if actual==base and ink==(15,)*w:return False
    if item<6 and actual==(selected[item],)+base[1:] and ink==(14,)*w:return True
    return None

EMPHASIS_BASE=128
EMPHASIS_CHARS="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz:"

@lru_cache(maxsize=1)
def font_preview_data():
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    def read(name,size):
        # The generated canonical font can be static or externally
        # defined in the aligned local-chart ROM module.
        match=re.search(r"\b(?:static const|ST_UI_FONT_STORAGE)\s+uint8_t\s+"+re.escape(name)+
                        r"\["+str(size)+r"u\]\s*=\s*\{(.*?)\};",source,re.S)
        assert match,(name,"missing canonical font array")
        data=bytes(map(int,match.group(1).replace(","," ").split()))
        assert len(data)==size,(name,len(data),size)
        return data
    return read("ui_font_tiles",1520),read("ui_heading_tiles",848)

def glyph_address(p,tile):
    return 0x8000+16*tile if p.memory[0xff40]&0x10 else 0x9000+16*(tile if tile<128 else tile-256)

def preview_font_active(p):
    body,_=font_preview_data()
    off=glyph_address(p,ord("A")-32)
    return bytes(p.memory[0,off:off+16])==body[(ord("A")-32)*16:(ord("A")-31)*16]

def read_console_span(p,row,x=0,width=20,preview=None):
    off=0x9800+32*row+x
    tiles=p.memory[0,off:off+width]
    if preview is None:preview=preview_font_active(p)
    if not preview:return "".join(chr(tile+32) for tile in tiles)
    attrs=p.memory[1,off:off+width]
    _,heading=font_preview_data()
    result=[]
    for tile,at in zip(tiles,attrs):
        i=tile-EMPHASIS_BASE
        if not at&8 and 0<=i<len(EMPHASIS_CHARS):
            addr=glyph_address(p,tile)
            if bytes(p.memory[0,addr:addr+16])==heading[i*16:(i+1)*16]:
                result.append(EMPHASIS_CHARS[i]);continue
        result.append(chr(tile+32))
    return "".join(result)

@lru_cache(maxsize=1)
def dock_nameplate_data():
    root=Path(__file__).resolve().parents[1]
    source=(root/"src/dock_nameplate_tiles.h").read_text()
    variants={}
    for name,body in re.findall(r"\{ /\* ([^*]+) \*/(.*?)\},",source,re.S):
        variants[name]=bytes(map(int,re.findall(r"\d+",body)))
    catalog=(root/"src/ship_catalog.c").read_text()
    names=re.findall(r'\{\s*"([^"]+)",\s*\d+,[^\n]*\},',catalog)[:10]
    assert list(variants)==names and len(set(variants.values()))==10
    assert all(len(v)==9*16 for v in variants.values())
    return variants

def terminal_ship_name(p):
    off=0x9800+32*15+7
    if tuple(p.memory[0,off:off+9])!=tuple(range(242,251)):return None
    if bytes(p.memory[1,off:off+9])!=bytes([15])*9:return None
    addr=glyph_address(p,242)
    raw=bytes(p.memory[1,addr:addr+9*16])
    return next((name for name,tiles in dock_nameplate_data().items() if tiles==raw),None)

def terminal_hud(p):
    # Read the actual physical telemetry cells; logical compatibility
    # rows below are reconstructed from these, never from game memory.
    def text(x,y,n):
        return read_console_span(p,y,x,n).strip()
    pinned = text(10,0,1) == "Q"
    name=text(0,0,10 if pinned else 11)
    day=text(11,0,9)
    if pinned and re.fullmatch(r"D \d{5}", day):
        day="Day "+day[2:]
    credits=text(1,1,8)
    cargo=text(9,1,11)
    if p.memory[0,0x9820]!=213 or text(0,2,4)!="FUEL" or text(10,2,4)!="HULL":return None
    ship=terminal_ship_name(p)
    if not (name and re.fullmatch(r"Day \d{1,5}",day)
            and re.fullmatch(r"\d{1,8}",credits)
            and re.fullmatch(r"Cargo \d{1,2}/\d{1,2}",cargo) and ship):
        return None
    return name,day[4:],credits,cargo[6:],ship

# Match only the declared page-local art. Do not hide unexpected text,
# half-drawn rows, incorrect bank attributes or a damaged frame.
STORY_RAIL = bytes([244,242,242,243,242,242,242,242,242,243,243,242,242,242,242,242,243,242,242,244])
STORY_RAIL_ATTR = bytes([8])*19+bytes([40])

def story_frame_matches(p, first, last, rail):
    for y in range(first,last+1):
        offset=0x9800+32*y
        tile=241 if y==first else 244 if y==last else 240
        if (p.memory[0,offset],p.memory[0,offset+19])!=(tile,tile):
            return False
        if (p.memory[1,offset],p.memory[1,offset+19])!=(8,40):
            return False
    offset=0x9800+32*rail
    return (bytes(p.memory[0,offset:offset+20])==STORY_RAIL and
            bytes(p.memory[1,offset:offset+20])==STORY_RAIL_ATTR)

def check_story_frame(p, first, last, rail):
    assert story_frame_matches(p,first,last,rail), "Missing native story frame"
    # Actual native pixels, rather than non-text tile IDs alone.
    image=p.screen.image.convert("RGB")
    assert len(image.crop((0,rail*8,160,(rail+1)*8)).getcolors())>=3
    assert len(image.crop((0,first*8,8,(last+1)*8)).getcolors())>=3

def story_font_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/ui_font_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match, name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def story_tile_bytes(p,bank,tile,count):
    # The GBDK background tile addressing follows LCDC bit 4.
    return b"".join(bytes(p.memory[bank,addr:addr+16])
                    for i in range(tile,tile+count)
                    for addr in [0x8000+16*i if p.memory[0xff40]&0x10
                                 else 0x9000+16*(i if i<128 else i-256)])

def check_story_heading(p,row,title):
    preview=os.environ.get("STORY_FONT_REVIEW")=="1"
    offset=0x9800+32*row
    expected_tiles=bytes(200+ord(c)-65 if preview and "A"<=c<="Z" else ord(c)-32
                         for c in title.ljust(20))
    expected_attrs=bytes(9 if preview and "A"<=c<="Z" else 1 for c in title.ljust(20))
    assert bytes(p.memory[0,offset:offset+20])==expected_tiles,title
    assert bytes(p.memory[1,offset:offset+20])==expected_attrs,title
    if preview:
        assert story_tile_bytes(p,0,0,95)==story_font_data("ui_font_tiles")
        assert story_tile_bytes(p,1,200,26)==story_font_data("ui_heading_tiles")[:26*16]

def check_wide_moon(p,warning=None,accept=True):
    return check_quest_offer(p,"MOON FOR SALE",warning=warning,accept=accept)

@lru_cache(maxsize=None)
def jarek_offer_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/jarek_offer_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match,name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def wide_jarek_matches(p):
    return bytes(p.memory[1,0x9800:0x9800+384])==jarek_offer_data("jarek_offer_attrs")[:384]

def jarek_divider_matches(p):
    offset=0x9800+16*32
    return (bytes(p.memory[0,offset:offset+20])==jarek_offer_data("jarek_offer_map")[16*32:16*32+20]
            and bytes(p.memory[1,offset:offset+20])==jarek_offer_data("jarek_offer_attrs")[16*32:16*32+20])

def check_wide_jarek(p,accept=True):
    assert wide_jarek_matches(p)
    tiles=jarek_offer_data("jarek_offer_tiles")
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    assert bytes(p.memory[0,0x9800+12:0x9800+16*32])==jarek_offer_data("jarek_offer_map")[12:16*32]
    footer=bytearray(jarek_offer_data("jarek_offer_map")[17*32:])
    if not accept:footer[:14]=bytes(14)
    assert bytes(p.memory[0,0x9800+17*32:0x9800+18*32])==footer
    image=p.screen.image.convert("RGB")
    offset=0x9800+16*32
    if jarek_divider_matches(p):
        assert len(image.crop((0,128,160,136)).getcolors())>=3
    else:
        warning=bytes(p.memory[0,offset:offset+20])
        assert warning in tuple(bytes(ord(c)-32 for c in text.ljust(20)) for text in ("No free berth","Unavailable")),warning
        assert bytes(p.memory[1,offset:offset+20])==bytes([5])*20
    assert len(image.crop((96,24,136,64)).getcolors())==4
    assert len(image.crop((0,16,80,64)).getcolors())==4
    return image.crop((0,0,160,96)).tobytes()

def save_and_exit_port(p, settle=240):
    """The actual landed-port shortcut, never a test-only state mutation."""
    assert screen_lines(p)[17] in HUB_FOOTERS,screen_lines(p)
    p.button_press("start")
    p.tick(150,render=False)
    p.button_release("start")
    p.tick(settle)
    assert title_state(p)=="active",screen_lines(p)

@lru_cache(maxsize=None)
def experiment_offer_data(name):
    source=(Path(__file__).resolve().parents[1]/"src/experiment_offer_tiles.h").read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match,name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def wide_experiment_matches(p):
    return bytes(p.memory[1,0x9800:0x9800+384])==experiment_offer_data("experiment_offer_attrs")[:384]

def experiment_divider_matches(p):
    off=16*32
    return (bytes(p.memory[0,0x9800+off:0x9800+off+20])==experiment_offer_data("experiment_offer_map")[off:off+20]
            and bytes(p.memory[1,0x9800+off:0x9800+off+20])==experiment_offer_data("experiment_offer_attrs")[off:off+20])

def check_wide_experiment(p):
    assert wide_experiment_matches(p)
    tiles=experiment_offer_data("experiment_offer_tiles")
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    expected=experiment_offer_data("experiment_offer_map")
    assert bytes(p.memory[0,0x9800+12:0x9800+576])==expected[12:]
    assert bytes(p.memory[1,0x9800:0x9800+576])==experiment_offer_data("experiment_offer_attrs")
    assert experiment_divider_matches(p)
    image=p.screen.image.convert("RGB")
    assert len(image.crop((48,16,112,72)).getcolors())==4
    assert len(image.crop((0,128,160,136)).getcolors())>=3
    return image.crop((0,0,160,96)).tobytes()

QUEST_SCENES={s["rows"][0][1]:s for s in json.loads(
    (Path(__file__).resolve().parents[1]/"scripts/quest_scenes.json").read_text())}
QUEST_OFFER_NAMES={title:s["id"] for title,s in QUEST_SCENES.items()}

def active_quest_scene(title):
    s=QUEST_SCENES.get(title)
    return s if s and os.environ.get(s["review"])=="1" else None

def quest_art_rows(scene):
    return 16-len(scene["rows"])

def quest_scene_details(scene,dynamic=None):
    values=dynamic or {}
    slots={row[2] for row in scene["rows"] if len(row)>2}
    assert set(values)==slots,(scene["id"],values,slots)
    assert all(isinstance(v,str) and len(v)<=20 and all(32<=ord(c)<127 for c in v) for v in values.values()),values
    return [values[row[2]] if len(row)>2 else row[1] for row in scene["rows"]]

@lru_cache(maxsize=None)
def quest_offer_data(scene,suffix):
    name=scene+"_offer_"+suffix
    source=(Path(__file__).resolve().parents[1]/("src/"+scene+"_offer_tiles.h")).read_text()
    match=re.search(r"\b"+name+r"\[\d+u\]=\{([^}]+)\}",source)
    assert match,name
    return bytes(map(int,re.findall(r"\d+",match.group(1))))

def quest_offer_match(p):
    for title,scene in QUEST_SCENES.items():
        if not active_quest_scene(title):continue
        n=quest_art_rows(scene)*32
        name=scene["id"]
        # Include the actual heading row to distinguish a shared art asset.
        if bytes(p.memory[1,0x9800:0x9800+n+32])==quest_offer_data(name,"attrs")[:n+32]:
            if bytes(p.memory[0,0x9800+12:0x9800+n+32])==quest_offer_data(name,"map")[12:n+32]:
                return title,name
    return None

def check_quest_offer(p,title,warning=None,dynamic=None,accept=True):
    scene=QUEST_SCENES[title]
    name=scene["id"]
    assert quest_offer_match(p)==(title,name)
    tiles=quest_offer_data(name,"tiles")
    assert story_tile_bytes(p,1,0,len(tiles)//16)==tiles
    expected=bytearray(quest_offer_data(name,"map"))
    expected_attrs=bytearray(quest_offer_data(name,"attrs"))
    details=quest_scene_details(scene,dynamic)
    for i,row in enumerate(scene["rows"]):
        if len(row)>2:
            offset=(quest_art_rows(scene)+i)*32
            expected[offset:offset+20]=bytes(ord(c)-32 for c in details[i].ljust(20))
    if warning:
        expected[512:532]=bytes(ord(c)-32 for c in warning.ljust(20))
        expected_attrs[512:532]=bytes([5])*20
    if not accept:expected[544:558]=bytes(14)
    assert bytes(p.memory[0,0x9800+12:0x9800+576])==bytes(expected[12:])
    assert bytes(p.memory[1,0x9800:0x9800+576])==bytes(expected_attrs)
    image=p.screen.image.convert("RGB")
    assert len(image.crop((0,8,160,quest_art_rows(scene)*8)).getcolors())>=5
    if not warning:assert len(image.crop((0,128,160,136)).getcolors())>=3
    return image.crop((0,0,160,quest_art_rows(scene)*8)).tobytes()

@lru_cache(maxsize=1)
def trade_panel_data():
    source=(Path(__file__).resolve().parents[1]/"src/trade_panel_tiles.h").read_text()
    def arr(name):
        return bytes(map(int,re.findall(r"\b\d+\b",re.search(name+r"[^=]*=\{(.*?)\};",source,re.S).group(1))))
    # Strip only the generated comments containing commodity names.
    source=re.sub(r"/\*.*?\*/","",source,flags=re.S)
    return arr("trade_panel_tiles"),arr("control_cap_tiles")


def graphical_footer(p,preview=None,row=17):
    """Read actual keycap patterns in bank 0 and their neighboring text.
    The semantic colon is a test decoder representation, not a rendered
    colon. Keep the precise cell positions for dedicated footer checks."""
    off=0x9800+32*row
    tiles=p.memory[0,off:off+20]
    if 95 not in tiles and 96 not in tiles:return None
    attrs=p.memory[1,off:off+20]
    _,caps=trade_panel_data()
    raw=read_console_span(p,row,preview=preview)
    parts=[];found=False
    for x,(tile,attr) in enumerate(zip(tiles,attrs)):
        if tile in (95,96) and not attr&8:
            at=glyph_address(p,tile)
            start=16*(tile-95)
            if bytes(p.memory[0,at:at+16])==caps[start:start+16]:
                parts.append("A:" if tile==95 else "B:")
                found=True
                continue
        parts.append(raw[x])
    return " ".join("".join(parts).split()) if found else None


def encounter_confirmation(p, action=None):
    """The pending action uses actual row-17 caps, not a generic OK label."""
    text = graphical_footer(p)
    return text == f"A: {action} B: Cancel" if action else bool(text and text.endswith(" B: Cancel"))


@lru_cache(maxsize=1)
def packed_quest_glyphs():
    body,_=font_preview_data()
    result={tuple(body[i*16:i*16+16:2]):chr(i+32) for i in range(95)}
    assert len(result)==95
    return result


def packed_quest_span(p,row,x,width,base):
    """Read six-pixel glyphs from actual BG1 2bpp patterns, not WRAM.
    Glyph ink sets both planes. Each shade of the divider sets only one."""
    off=0x9800+32*row+x
    assert bytes(p.memory[0,off:off+width])==bytes(range(base,base+width)),(row,x,base)
    assert all(v&8 for v in p.memory[1,off:off+width]),(row,x)
    scan=[0]*8
    for tile in range(base,base+width):
        address=glyph_address(p,tile)
        pattern=bytes(p.memory[1,address:address+16])
        for r in range(8):
            scan[r]=(scan[r]<<8)|(pattern[2*r] & pattern[2*r+1])
    total=width*8
    out=[]
    for col in range(0,total-5,6):
        glyph=tuple(((v>>(total-col-6))&63)<<2 for v in scan)
        assert glyph in packed_quest_glyphs(),(row,x,col,glyph)
        out.append(packed_quest_glyphs()[glyph])
    return "".join(out).strip()


def packed_quest_header_ready(p):
    """Reject transitional screens before the packed decoder reads them.
    Header wings alone appear before the bottom summary is published.
    Dedicated settled-screen tests still assert every tile and palette.
    """
    for row,base,attrs in ((1,180,bytes([10])*14+bytes([8])*6),
                           (2,200,bytes([10])*20),
                           (15,220,bytes([9])*20)):
        off=0x9800+32*row
        actual=bytes(p.memory[1,off:off+20])
        allowed=(attrs,bytes([9])*7+bytes([10])*5+bytes([9])*8) if row==15 else (attrs,)
        if (bytes(p.memory[0,off:off+20])!=bytes(range(base,base+20)) or
                actual not in allowed):
            return False
    return True


def quest_page_summary(rows):
    """Keep page/count assertions separate from the exact optional map cue."""
    match=re.fullmatch(r"(Page \d+/\d+)(?: R:Map)?  (\d+ quests?)",rows[15])
    assert match,rows
    return match[1]+"  "+match[2]


def dry_dock_rows(p, rows):
    """Recover the logical menu from its visible 2bpp strips in both banks."""
    def scan(y, width):
        off=0x9800+32*y
        values=[0]*8
        for tile,attr in zip(p.memory[0,off:off+width],p.memory[1,off:off+width]):
            addr=glyph_address(p,tile)
            bits=p.memory[(attr>>3)&1,addr:addr+16]
            for r in range(8):
                values[r]=(values[r]<<8)|bits[2*r+1]
        return values

    def read(bits, x, count, step=6, width=160):
        chars=[]
        for i in range(count):
            shift=width-x-6-step*i
            key=tuple(((v>>shift)&63)<<2 for v in bits)
            chars.append(packed_quest_glyphs().get(key,"?"))
        return "".join(chars).strip()

    logical=[""]*18
    heading=scan(0,20)
    title=read(heading,3,8,8)
    world=read(heading,95,8,8)
    if "?" in world:
        world=read(heading,93,11)
    logical[1]=world
    name=scan(1,20)
    logical[2]=read(name,3,11,7)+" "+title
    logical[3]=read(name,85,12).replace("Cr ","Credits: ",1)
    for i in range(3):
        line=scan(2+2*i,12)
        logical[4+i]=read(line,3,5,width=96)+("  " if i==1 else " ")+read(line,49,7,width=96)
    for y in range(8,14):
        line=scan(y,12)
        arrow=tuple(v>>88 for v in line)==(32,48,56,60,56,48,32,0)
        logical[y]=(">" if arrow else "")+read(line,9,14,width=96).upper()
    logical[14]=read(scan(14,16),3,20,width=128)
    logical[15]=rows[15]
    shortcuts=scan(16,20)
    logical[16]=(read(shortcuts,0,10,7)+" "+read(shortcuts,97,9,7)).upper()
    logical[17]=rows[17]
    return logical


def screen_lines(emulator):
    # GBDK's console map stores ASCII glyphs starting at tile 0 for space.
    preview=preview_font_active(emulator)
    rows=[read_console_span(emulator,row,preview=preview).strip() for row in range(18)]
    footer=graphical_footer(emulator,preview)
    if footer is not None:rows[17]=footer
    if rows[1]=="CAREER MENU":
        for y in (7,12):
            keys=graphical_footer(emulator,preview,y)
            if keys:rows[y]=keys
    if rows[0]=="CAPTAIN SETTINGS":
        if emulator.memory[1,0x9820+10]&8:
            rows[1]=read_console_span(emulator,1,0,10,preview).strip()
        for y in range(4,15):
            off=0x9800+32*y+17
            badge=tuple(emulator.memory[0,off:off+3])
            if emulator.memory[1,off]&8 and badge in ((32,33,34),(32,35,36)):
                label=read_console_span(emulator,y,0,17,preview)
                rows[y]=(label+("ON" if badge[1]==35 else "OFF")).strip()
    if rows[0]=="COMBAT OPTIONS" and emulator.memory[1,0x9800+32*6+15]&8:
        rows[6]=read_console_span(emulator,6,0,15,preview).strip()
    if rows[0]=="FLIGHT CONTROLS":
        for y in range(2,7):
            # Cells 6 and 7 now contain a pictogram in bank 1.
            keys=graphical_footer(emulator,preview,y)
            label=keys[0] if keys else read_console_span(emulator,y,0,6,preview).strip()
            rows[y]=label.ljust(8)+read_console_span(emulator,y,8,12,preview).strip()
    if rows[0]=="NEW COMMANDER":
        # Integrated commissioning deck: numbers and ten gauge segments
        # share four rows. Decode visible text spans, not meter tile IDs.
        for i in range(4):
            off=0x9800+32*(7+i)+14
            if (all(emulator.memory[0,off+x] in (236,237,238) for x in range(5))
                and all(not emulator.memory[1,off+x]&8 for x in range(5))):
                tail=read_console_span(emulator,7+i,19,1,preview).strip()
                rows[7+i]=(read_console_span(emulator,7+i,0,11,preview).strip()+" "+
                           read_console_span(emulator,7+i,11,3,preview).strip()+
                           (" "+tail if tail else ""))
        for i in range(4):
            if emulator.memory[0,0x9800+32*(8+i)+1]==241+i:
                rows[8+i]=read_console_span(emulator,8+i,0,1,preview).strip()+read_console_span(emulator,8+i,2,10,preview).strip()
        rows[12]=rows[12].replace("> LEVEL",">LEVEL")
    # The orbital encounter moved the hull plate and round counter.
    # Read the visible cells only, checking the actual keycap patterns.
    if rows[0]=="SPACE ENCOUNTER":
        span=lambda y,x,n:read_console_span(emulator,y,x,n,preview).strip()
        turns=span(1,13,7)
        hull=span(8,9,11)
        rows[1]=span(1,0,13)
        rows[3]=span(3,0,15)
        rows[4:7]=["","",span(4,0,11)]
        rows[7]=rows[9]
        rows[8]="Enemy hull: "+hull[5:] if re.fullmatch(r"Hull [0-9]+",hull) else hull
        rows[9]="Battle round: "+turns[2:] if re.fullmatch(r"R [0-9]+",turns) else turns
        for y in (12,17):
            keys=graphical_footer(emulator,preview,y)
            if keys:rows[y]=keys.replace("A: ","A ").replace("B: ","B ")
        return rows
    # The vault signs can use a bank-1 medium heading. Identify the
    # two inset controls by their own tile positions in either font.
    if emulator.memory[0,0x9800+14*32+1]==95 and emulator.memory[0,0x9800+16*32+1]==96:
        for y in (14,16):
            keys=graphical_footer(emulator,preview,y)
            if keys is not None:rows[y]=keys
    if (footer=="A: Select B: Back" and
        bytes(emulator.memory[0,0x9800:0x980b])==bytes(range(189,200)) and
        bytes(emulator.memory[0,0x9a00:0x9a14])==bytes(range(169,189))):
        return dry_dock_rows(emulator,rows)
    quest_heading=(read_console_span(emulator,0,5,9,preview=preview)=="QUEST LOG"
        and bytes(emulator.memory[0,0x9800:0x9803])==bytes([240])*3
        and bytes(emulator.memory[0,0x9811:0x9814])==bytes([240])*3)
    if (quest_heading and read_console_span(emulator,7,3,14,preview=preview)=="No open quests"
        and rows[17]=="B: Back"):
        rows[0]="QUEST LOG"
        rows[1]=packed_quest_span(emulator,1,0,14,180)+" "+packed_quest_span(emulator,1,14,6,194)
        # The centered search emblem is art, not console characters.
        # Require its actual declared map and palette before masking it.
        for j in range(3):
            off=0x9800+32*(3+j)+8
            if (bytes(emulator.memory[0,off:off+4])==bytes(range(192+4*j,196+4*j))
                and bytes(emulator.memory[1,off:off+4])==bytes([7])*4):
                rows[3+j]=(read_console_span(emulator,3+j,0,8,preview)+"    "+
                           read_console_span(emulator,3+j,12,8,preview)).strip()
    if (quest_heading
        and packed_quest_header_ready(emulator)
        and rows[16] in ("U/D Move SEL: Track","L:Legacy SEL: Track","Select: Track",
                         "Up/Down: Move","Explore for clues","Left: Legacy")
        and rows[17] in ("A: Track B: Back","A: Untrack B: Back","B: Back")):
        rows[0]=read_console_span(emulator,0,5,9,preview=preview)
        rows[1]=packed_quest_span(emulator,1,0,14,180)+" "+packed_quest_span(emulator,1,14,6,194)
        rows[2]=packed_quest_span(emulator,2,0,20,200)
        # The cue owns its own six-pixel glyph alignment at tile column 7.
        # Decode all three physical spans; old ROMs have an empty cue span.
        page=packed_quest_span(emulator,15,0,7,220)
        cue=packed_quest_span(emulator,15,7,5,227)
        rows[15]=page+(" "+cue if cue else "")+"  "+packed_quest_span(emulator,15,13,7,233)
        for y in range(3,15,3):
            base=192+12*((y-3)//3)
            text_base=15*(y-3)
            # Decode only rows owning the actual declared three-row
            # illustration and bank-1 packed text. No game-state inference.
            if all(bytes(emulator.memory[0,0x9800+32*(y+j):0x9804+32*(y+j)])
                   ==bytes(range(base+4*j,base+4*j+4)) and
                   bytes(emulator.memory[1,0x9800+32*(y+j):0x9804+32*(y+j)])==bytes([7])*4
                   for j in range(3)):
                rows[y]=packed_quest_span(emulator,y,5,15,text_base)
                rows[y+1]=packed_quest_span(emulator,y+1,5,15,text_base+15)
                rows[y+2]=packed_quest_span(emulator,y+2,5,9,text_base+30)
                tail=packed_quest_span(emulator,y+2,14,6,text_base+39)
                if tail:rows[y+2]+=" "+tail
        if rows[15].endswith("  0 quests"):
            rows[4]=packed_quest_span(emulator,4,5,15,15)
    if rows[0].startswith("PORT REPORT") and emulator.memory[0,0x980f]==210 and emulator.memory[1,0x980f]==7:
        rows[0]=read_console_span(emulator,0,0,15,preview).strip()
        rows[1]=read_console_span(emulator,1,0,15,preview).strip()
    if rows[0] in ("PORT REPORT","PORT REPORT REACTOR!"):
        # Read the actual native dashboard spans, then expose the established
        # logical report fields to existing navigation and parity tests.
        # Exact physical coordinates/patterns are independently asserted by
        # emulator_port_test; never substitute a missing value.
        if (all(bytes(emulator.memory[0,0x9800+32*y:0x9802+32*y])
                ==bytes((192+2*(y-1),193+2*(y-1))) and
                bytes(emulator.memory[1,0x9800+32*y:0x9802+32*y])==bytes([7])*2
                for y in (1,2))
            and read_console_span(emulator,3,0,10,preview=preview)=="WORLD DATA"
            and read_console_span(emulator,8,1,6,preview=preview)=="POLICE"
            and read_console_span(emulator,8,11,7,preview=preview)=="PIRATES"):
            span=lambda y,x,w:read_console_span(emulator,y,x,w,preview=preview).strip()
            logical=rows[:]
            logical[1]=span(1,3,12)
            logical[2]=span(2,3,17)
            logical[3]=rows[15]
            logical[4]=span(3,0,10)
            size,stock=span(4,0,12),span(4,12,8)
            logical[5]=size+" "+stock.replace(": ",":").replace(":  ",":")
            logical[6]=rows[5]
            logical[7]="POLICE PIRATES"
            logical[8]=rows[6]
            logical[9]=rows[7]
            logical[10],logical[11]=rows[13],rows[14]
            if all(224<=v<=255 for y in (13,14) for v in emulator.memory[0,0x9800+32*y:0x9814+32*y]):
                logical[10]=logical[11]=""
            for i,(x,label) in enumerate(((0,"Police"),(10,"Pirates"))):
                value=span(9,x,10)
                parts=value.split(" ",1)
                logical[12+i]=label+" "+parts[0]+": "+parts[1] if len(parts)==2 else value
            for i,y in enumerate((11,12)):
                logical[14+i]=span(y,17,3)+": "+span(y,0,17)
            rows=logical
    if rows[0] in ("CREW CONTRACTS","PERSONNEL ROSTER"):
        off=0x9800+32*3+18
        if (bytes(emulator.memory[1,off:off+2])==bytes([10])*2
            and all(53<=t<=55 for t in emulator.memory[0,off:off+2])):
            rows[3]=read_console_span(emulator,3,0,18,preview=preview).strip()
        if rows[0]=="PERSONNEL ROSTER":
            for y in range(5,10):
                off=0x9800+32*y
                if bytes(emulator.memory[1,off:off+5])==bytes([15])*5:
                    x=5
                    if y>=8 and bytes(emulator.memory[1,off+5:off+7])==bytes([12])*2:
                        tile=83+2*(y-8)
                        if bytes(emulator.memory[0,off+5:off+7])==bytes([tile,tile+1]):
                            x=7
                    rows[y]=read_console_span(emulator,y,x,20-x,preview=preview).strip()
            for y in range(11,15):
                off=0x9800+32*y+6
                if (bytes(emulator.memory[1,off:off+9])==bytes([14])*9 and
                        all(77<=v<=82 for v in emulator.memory[0,off:off+9])):
                    rows[y]=(read_console_span(emulator,y,0,6,preview=preview)+" "*9+
                             read_console_span(emulator,y,15,5,preview=preview)).strip()
    if (footer is not None and rows[0].endswith("Quantity") and
        rows[3].startswith(("Buy: ","Sell: ","Dump: ","Jettison: ","Take: ")) and
        all(bytes(emulator.memory[0,0x9800+32*y:0x9804+32*y]) ==
            bytes(range(192+4*(y-5),196+4*(y-5))) and
            bytes(emulator.memory[1,0x9800+32*y:0x9804+32*y]) == bytes([3])*4
            for y in range(5,9))):
        # Decode the actual right-side numeric cells. Only mask the exact
        # declared native portrait rectangle, never unexpected text.
        for y in range(5,9):
            off=0x9800+32*y
            expected=bytes(range(192+4*(y-5),196+4*(y-5)))
            assert bytes(emulator.memory[0,off:off+4])==expected,("trade panel",y,rows)
            assert bytes(emulator.memory[1,off:off+4])==bytes([3])*4
            rows[y]=" ".join(read_console_span(emulator,y,5,15,preview=preview).split())
        for y in (2,13,16):
            off=0x9800+32*y
            if (bytes(emulator.memory[0,off:off+20])==bytes([208])*20 and
                bytes(emulator.memory[1,off:off+20])==bytes([2])*20):
                rows[y]=""
        off=0x9800+32*16
        if bytes(emulator.memory[0,off+15:off+20])==bytes(range(210,215)):
            assert bytes(emulator.memory[1,off:off+20])==bytes(20)
            rows[16]=read_console_span(emulator,16,0,15,preview=preview).strip()
        # The two-column summary is decoded from the actual physical
        # title/value spans, never a guessed quantity or game memory.
        # Preserve logical quantity and total rows for controller tests.
        for y in (10,11):
            off=0x9800+32*y
            assert emulator.memory[0,off+10]==209,("summary divider",y,rows)
            assert bytes(emulator.memory[1,off:off+20])==bytes([1])*10+bytes([2])+bytes([6])*9
        assert read_console_span(emulator,10,0,10,preview=preview).strip()=="Quantity"
        assert read_console_span(emulator,10,11,9,preview=preview).strip()=="Total"
        quantity=read_console_span(emulator,11,0,10,preview=preview).strip()
        total=read_console_span(emulator,11,11,9,preview=preview).strip()
        assert re.fullmatch(r"\d+ / \d+",quantity) and total.isdecimal(),(quantity,total,rows)
        rows[10]="Quantity: "+quantity
        rows[11]="Total: "+total
        for y in (12,13):rows[y]=" ".join(rows[y].split())
        return rows
    # Mask only the exact six native meter tiles. Read both values from VRAM.
    if rows[0].startswith(("SHOWROOM", "TRIBBLE CUT")) or rows[0].endswith(("BUY GEAR", "SELL GEAR")):
        for y in ((15,) if rows[0].endswith("GEAR") else (10, 11, 12)):
            off = 0x9800 + y*32
            if all(102 <= v <= 110 for v in emulator.memory[0,off+6:off+12]):
                rows[y] = (read_console_span(emulator,y,0,6,preview=preview).strip() + " " +
                           read_console_span(emulator,y,12,8,preview=preview).strip())
    if rows[0].endswith(("BUY GEAR","SELL GEAR")) and rows[3].startswith(("Catalog","Slot")):
        for y in range(5,9):
            off=0x9800+32*y
            assert bytes(emulator.memory[0,off:off+4])==bytes(range(192+4*(y-5),196+4*(y-5))), rows
            assert bytes(emulator.memory[1,off:off+4])==bytes([6])*4
            assert emulator.memory[0,off+4]==0
            x=5
            if y==8 and all(212<=v<=220 for v in emulator.memory[0,off+5:off+10]):
                x=10
            rows[y]=" ".join(read_console_span(emulator,y,x,20-x,preview=preview).split())
        for y in (9,13):
            off=0x9800+32*y
            assert bytes(emulator.memory[0,off:off+20])==bytes([208]*9+[209]*2+[208]*9)
            rows[y]=""
        if rows[0].endswith("BUY GEAR"):
            off=0x9800+32*11
            cells=bytes(emulator.memory[0,off+12:off+15])
            assert all(v in (0,210,211) for v in cells), cells
            rows[11]=read_console_span(emulator,11,0,12,preview=preview).strip()+" "+read_console_span(emulator,11,15,5,preview=preview).strip()
        for y in (0,3,5,6,7,8,10,11,12,15):
            rows[y]=" ".join(rows[y].split())
        return rows
    if rows[0]=="INSTALLED EQUIPMENT":
        off=0x9800+32*2
        assert bytes(emulator.memory[0,off:off+20])==bytes([224])*20, rows
        rows[2]=""
        for y in (3,7,11):
            off=0x9800+32*y
            tiles=bytes(emulator.memory[0,off+12:off+15])
            assert all(t in (221,222,223) for t in tiles), (y,tiles,rows)
            assert bytes(emulator.memory[1,off+12:off+15])==bytes([1])*3
            rows[y]=read_console_span(emulator,y,0,12,preview=preview).rstrip().ljust(17)+read_console_span(emulator,y,17,3,preview=preview)
        for y in (15,16):
            off=0x9800+32*y
            assert all(225<=t<=233 for t in emulator.memory[0,off+15:off+20]),(y,rows)
            rows[y]=read_console_span(emulator,y,0,15,preview=preview).strip()
        return rows
    if (footer is not None and rows[0].startswith("NAVIGATOR") and rows[3].startswith("Target: ")):
        # Frame-by-frame arrival polls can observe old tiles after their
        # attributes have been cleared (before the new vista is drawn).
        # Recognize the completed navigator by its actual ownership
        # signature, not lingering text and keycaps alone. Do not decode
        # mixed frames; the dedicated settled-screen tests independently
        # require all of these physical cells and exact logical fields.
        def voyage_attrs(y):
            off=0x9800+32*y
            return bytes(emulator.memory[1,off:off+20])
        gauge_off=0x9800+32*8+15
        rule_off=0x9800+32*2
        public_base=rows[5]=="Police/Pirates base"
        market_ban=public_base and rows[1] in ("Cargo market ban:","Market ban: Blasters")
        quest_heading=public_base and rows[10]=="KNOWN QUEST TARGET"
        if (rows[10]!=("KNOWN QUEST TARGET" if quest_heading else "VOYAGE COSTS") or
            rows[16] not in ("SELECT: AVG PRICES","MELTDOWN THIS WARP!") or
            (rows[16]=="MELTDOWN THIS WARP!" and rows[15]!="Leave Wild behind?") or
            any(voyage_attrs(y)!=bytes([1])*20 for y in (0,3)) or
            voyage_attrs(10)!=bytes([4 if quest_heading else 1])*20 or
            voyage_attrs(2)!=bytes([5 if market_ban else 2])*20 or voyage_attrs(17)!=bytes([7])*20 or
            voyage_attrs(8)!=bytes([2])*15+bytes([6])*5 or
            (not market_ban and bytes(emulator.memory[0,rule_off:rule_off+20])!=bytes([208])*20) or
            not all(212<=v<=220 for v in emulator.memory[0,gauge_off:gauge_off+5])):
            return rows
        if public_base:
            # The new baseline panel is two complete ten-cell columns.
            # Keep old terminal recognition for paired historical ROMs.
            activity=("Absent","Minimal","Few","Some","Moderate","Many","Abundant","Swarms","Extreme")
            counts=[emulator.memory[0,0x9800+32*6+x]-16 for x in (0,10)]
            if (any(not 0<=v<len(activity) for v in counts) or voyage_attrs(5)!=bytes([1])*20):
                return rows
            police,pirates=counts
            if (read_console_span(emulator,6,0,10,preview=preview).rstrip()!=f"{police} {activity[police]}" or
                read_console_span(emulator,6,10,10,preview=preview).rstrip()!=f"{pirates} {activity[pirates]}" or
                voyage_attrs(6)!=bytes([2])*10+bytes([5 if pirates>=5 else 4 if pirates else 3])*10):
                return rows
            if market_ban and (voyage_attrs(1)!=bytes([5])*20 or rows[2] not in
                    ("Blasters","Alien Crystals","Also: Alien Crystals")):
                return rows
        if bytes(emulator.memory[0,0x9800+32*6:0x9800+32*6+20])==bytes([208])*20 and voyage_attrs(6)!=bytes([2])*20:
            return rows
        for y in (2,6):
            off=0x9800+32*y
            if bytes(emulator.memory[0,off:off+20])==bytes([208])*20:
                assert bytes(emulator.memory[1,off:off+20])==bytes([2])*20
                rows[y]=""
        off=0x9800+32*8
        assert all(212<=v<=220 for v in emulator.memory[0,off+15:off+20]),rows
        assert bytes(emulator.memory[1,off+15:off+20])==bytes([6])*5
        rows[8]=read_console_span(emulator,8,0,15,preview=preview).strip()
        for y in (0,5,6,7,8,9,11,12,13,14):rows[y]=" ".join(rows[y].split())
        return rows
    if rows[0]=="LOCAL EDITION" and rows[17] in (
            "A: Buy B: Cancel","B: Cancel","A: Next B: Back","A: Close B: Back"):
        # Ignore only the known picture/rule cells, with exact native
        # bank and tile sequence. Do not mask ordinary headline glyphs.
        for y in (2,15):
            off=0x9800+32*y
            if (bytes(emulator.memory[1,off:off+20])==bytes([6])*20 and
                bytes(emulator.memory[0,off:off+20])==bytes([239])*20):rows[y]=""
        for first in (8,12):
            offsets=[0x9800+32*y+5 for y in range(first,first+3)]
            if all(bytes(emulator.memory[1,off:off+10])==bytes([11])*10 and
                   list(emulator.memory[0,off:off+10])==list(range(i*10,i*10+10))
                   for i,off in enumerate(offsets)):
                for y in range(first,first+3):
                    rows[y]=(read_console_span(emulator,y,0,5,preview=preview)+
                             read_console_span(emulator,y,15,5,preview=preview)).strip()
    # Only mask actual published bank-1 dock tiles, not text or partial
    # screen data. Hub has a larger 8x9 viewport; service keeps 5x6.
    # Recover logical labels only from the actual native glyph tile
    # sequence and selection attributes, not from the expected row alone.
    if rows[17]=="SELECT: PORT INFO" and emulator.memory[1,0x9800+14*32]&8:
        hud=terminal_hud(emulator)
        for row in range(3,17):
            off=0x9800+32*row
            cells=emulator.memory[0,off:off+20]
            attrs=emulator.memory[1,off:off+20]
            rows[row]="".join(" " if at&8 else chr(v+0x20)
                              for v,at in zip(cells,attrs)).strip()
        labels=("MARKET","NAVIGATOR","SHIPYARD","SERVICE","BANK","CAREER","B:LOCAL MAP","HOLD START:TITLE")
        for item,(_,y,_) in enumerate(terminal_scene_data(emulator)[2]):
            state=terminal_label(emulator,item)
            if state is not None:
                # Preserve semantic menu positions for controller tests.
                row=(8 if item==6 else 16 if item==7 else y+3)
                rows[row]=("> " if state else "")+labels[item]
        if hud:
            name,day,credits,cargo,ship=hud
            rows[1]=name
            rows[3]="Credits: "+credits
            rows[4]="Day "+day
            rows[5]=ship+" "+cargo+" bays"
            rows[14]=""
        return rows
    viewport = (12,7,8,9,166) if rows[17]=="START:SAVE SEL:INFO" else (15,5,5,6,123) if rows[3]=="SERVICE SHIP" else None
    if viewport is not None:
        x,y,w,h,last=viewport
        for row in range(y,y+h):
            offset=0x9800+32*row+x
            art=bytes(emulator.memory[0,offset:offset+w])
            attr=bytes(emulator.memory[1,offset:offset+w])
            if attr==bytes([15])*w and all(91<=v<=96 or 100<=v<=last for v in art):
                rows[row]="".join(chr(v+0x20) for v in emulator.memory[0,offset-x:offset]).strip()
    story=(4,15,16) if rows[0].startswith("FLIGHT ACADEMY ") else (2,5,14) if rows[0]=="SPECIAL EVENT" else None
    if story and story_frame_matches(emulator,*story):
        first,last,rail=story
        for y in range(first,last+1):
            offset=0x9800+32*y
            rows[y]="".join(chr(v+0x20) for v in emulator.memory[0,offset+1:offset+19]).strip()
        rows[rail]=""
        # Decode only the declared medium heading cells, never arbitrary
        # art or an incorrect palette. The exact tile/attribute/pattern
        # checks above independently verify the real candidate font.
        heading_row=2 if first==4 else 6
        offset=0x9800+32*heading_row
        rows[heading_row]="".join(
            chr(v-200+65) if a==9 and 200<=v<=225 else chr(v+32)
            for v,a in zip(emulator.memory[0,offset:offset+20],
                           emulator.memory[1,offset:offset+20])).strip()
    offer=quest_offer_match(emulator)
    if offer:
        title,scene=offer
        title_row=quest_art_rows(QUEST_SCENES[title])
        rows[0]="".join(chr(v+32) for v in emulator.memory[0,0x9800:0x9800+12]).strip()
        for y in range(1,title_row):rows[y]=""
        off=16*32
        if (bytes(emulator.memory[0,0x9800+off:0x9800+off+20])==quest_offer_data(scene,"map")[off:off+20]
            and bytes(emulator.memory[1,0x9800+off:0x9800+off+20])==quest_offer_data(scene,"attrs")[off:off+20]):
            rows[16]=""
        offset=0x9800+32*title_row
        rows[title_row]="".join(chr(v-200+65) if a==9 and 200<=v<=225 else chr(v+32)
            for v,a in zip(emulator.memory[0,offset:offset+20],
                           emulator.memory[1,offset:offset+20])).strip()
    return rows


HUB_FOOTERS=("START:SAVE SEL:INFO","SELECT: PORT INFO")

def check_port_notice(p, text=""):
    """Match the actual message and the untouched sky against this port's ROM art."""
    at = 0x9800 + 6 * 32
    scene, attrs = terminal_scene_data(p)[:2]
    tiles = bytes(ord(c) - 32 for c in text) + bytes(scene[60+len(text):80])
    inks = bytes([4]) * len(text) + bytes(attrs[60+len(text):80])
    assert bytes(p.memory[0, at:at+20]) == tiles, (text, screen_lines(p))
    assert bytes(p.memory[1, at:at+20]) == inks, (text, screen_lines(p))


def wait_port_notice(p, text, budget=600):
    """Wait for the committed landing, without sleeping through its short message."""
    for _ in range(0, budget, 4):
        p.tick(4)
        if read_console_span(p, 6, width=len(text)) == text:
            p.tick(4)
            rows = screen_lines(p)
            if rows[17] in HUB_FOOTERS and rows[6] == text:
                if rows[17] == "SELECT: PORT INFO":
                    check_port_notice(p, text)
                return rows
    raise AssertionError((text, screen_lines(p)))


def read_hub_fuel(p):
    """Exact fuel stays on Service, not a manufactured numeric hub row."""
    rows=screen_lines(p)
    m=re.search(r"Fuel (\d+/\d+)$",rows[4])
    if m:return m.group(1)
    assert rows[17]=="SELECT: PORT INFO",rows
    focus=next(row[2:] for row in rows if row.startswith("> "))
    open_hub_option(p,"SERVICE SHIP")
    fuel=screen_lines(p)[5]
    assert re.fullmatch(r"Fuel: \d+/\d+",fuel),fuel
    press(p,"b")
    for _ in range(6):
        if "> "+focus in screen_lines(p):return fuel[6:]
        press(p,"down",settle=80)
    raise AssertionError("Fuel inspection could not restore the original hub cursor")

def open_hub_option(emulator, label):
    if label=="GALAXY MAP":
        # Dedicated galaxy shortcut. Navigator itself opens Local.
        assert screen_lines(emulator)[17] in HUB_FOOTERS, screen_lines(emulator)
        press(emulator, "right")
        return
    # The hub's short SERVICE label opens the same full SERVICE SHIP page.
    displayed="SERVICE" if label=="SERVICE SHIP" else label
    for _ in range(6):
        if f"> {displayed}" in screen_lines(emulator):
            press(emulator, "a")
            return
        press(emulator, "down", settle=80)
    raise AssertionError(f"Spaceport menu selection {label!r} missing: {screen_lines(emulator)}")


def fight_until_defeat(emulator):
    open_title_menu(emulator)
    press(emulator, "select")
    press(emulator, "up")
    press(emulator, "right")
    press(emulator, "right")
    assert "IMPOSSIBLE" in "".join(screen_lines(emulator)), "Failed to choose Impossible"
    press(emulator, "a", settle=6000)

    for voyage in range(1, 21):
        open_hub_option(emulator, "SHIPYARD")
        press(emulator, "a")  # Refill fuel. Leave damage from previous fights.
        while screen_lines(emulator)[3]=="FLIGHT TIP":press(emulator,"b")
        press(emulator, "b")
        open_hub_option(emulator, "NAVIGATOR")
        press(emulator, "a")
        press(emulator, "a", settle=900)
        for _ in range(100):
            rows = screen_lines(emulator)
            if "SHIP DESTROYED" in rows:
                return voyage
            if "SPACE ENCOUNTER" not in rows:
                break
            if encounter_confirmation(emulator):
                press(emulator, "a")
            else:
                press(emulator, "b" if (graphical_footer(emulator) or "").endswith("B: Pass") else "select")
        else:
            raise AssertionError(f"Encounter never resolved on voyage {voyage}: {rows}")
    raise AssertionError("Fighting through twenty voyages never destroyed the ship")


def main(build_rom):
    out = Path("build/smoke")
    out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="starport-defeat-") as temp:
        rom = Path(temp) / "defeat.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        voyage = fight_until_defeat(emulator)
        ending = screen_lines(emulator)
        assert ending[11].startswith("Worth: ") and ending[14]=="Level: IMPOSSIBLE",ending
        art=check_ending_art(emulator,"defeat")
        assert "SCORE" not in ending[15], ending
        emulator.screen.image.save(out / "defeat-ending.png")
        press(emulator, "a")
        rankings = screen_lines(emulator)
        assert "1. SHIP LOST" in rankings and "2. EMPTY" in rankings, rankings
        emulator.screen.image.save(out / "defeat-rankings.png")
        emulator.stop()
        ram = Path(f"{rom}.ram")
        saved_result = ram.read_bytes()

        emulator = boot(rom)
        assert title_state(emulator)=="result"
        assert title_state(emulator)!="active"
        press(emulator, "a", settle=900)
        assert screen_lines(emulator) == ending, "Last Result did not restore the exact defeat result"
        assert check_ending_art(emulator,"defeat")==art
        press(emulator, "start")
        assert "START A NEW CAREER" in screen_lines(emulator)
        press(emulator, "b")
        assert screen_lines(emulator) == ending, "Canceling a new career did not restore the result"
        press(emulator, "a")
        assert screen_lines(emulator) == rankings, "Continuing changed the recorded defeat rankings"
        emulator.stop()
        assert ram.read_bytes() == saved_result, "Viewing a saved defeat changed the cartridge save"
    print(f"PASS: controller defeat on voyage {voyage}, exact result and single ranking after restart")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
