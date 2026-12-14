/* Native four-entry quest log. GPL-2.0-or-later.
 * BG0 192..239: four 32x24 illustrations; 240: header stripe.
 * BG1 0..179: twelve 15-tile text lines; 180..239: three 20-tile
 * header/summary lines. Console/keycaps/emphasis in BG0 stay intact.
 */
#pragma bank 24
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "campaign_ui.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "ui_font.h"
#include "ui_text_row.h"
#include "map_projection.h"
#include "quest_log_tiles.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#include "achievement_legacy.h"
#endif

#define ST_QUESTS_PER_PAGE 4u
#define QUEST_FIRST_ROW 3u
#define QUEST_TEXT_X 5u
#define QUEST_TEXT_WIDTH 15u

typedef struct {
    uint8_t kind,world,pin,detail_role;
    char title[21],detail[21];
} QuestCard;
typedef struct {
    uint8_t cursor,count,visible;
    QuestCard cards[ST_QUESTS_PER_PAGE];
} QuestView;

/* Compose each 8px-high line in RAM before publishing its two planes.
 * No live VRAM reads or LCD blanking. The two spans start on separate
 * tiles so their colors never bleed. Divider inks 1 and 2 are ORed into
 * the last scanline, preserving descenders in ink 3. */

/* Four 6px glyphs occupy three 8px tiles. Compose each tile once,
 * writing both bitplanes directly. A final partial group contains only
 * complete glyphs, padded with the blank glyph, so neither span bleeds
 * across the split. The generated glyphs have zero low two bits. */
/* The generated C repeatedly spills this pointer-to-pointer and its
 * three-bit offset. Keep the same NUL/ASCII rules in registers instead.
 * SDCC call(1): DE=&text, BC=returned glyph; no stack arguments. */
static const uint8_t *next_glyph(const char **s) __naked {
    s;
    __asm
        ld a,(de)
        ld l,a
        inc de
        ld a,(de)
        ld h,a
        ld a,(hl)
        or a
        jr z,001$
        ld c,a
        inc hl
        ld a,h
        ld (de),a
        dec de
        ld a,l
        ld (de),a
        ld a,c
        sub #32
        cp #95
        jr c,002$
        ld a,#31
002$:
        ld l,a
        ld h,#0
        add hl,hl
        add hl,hl
        add hl,hl
        ld bc,#_quest_compact_glyphs
        add hl,bc
        ld c,l
        ld b,h
        ret
001$:
        ld bc,#_quest_compact_glyphs
        ret
    __endasm;
}
/* SDCC spills the three pointers on every scanline. Here HL advances
 * through a 16-byte RAM tile, BC and DE through the two eight-byte
 * glyphs. The first plane doubles as scratch before both receive the
 * combined ink. Oldcall stack: dst +2, left +4, right +6, phase +8. */
static void pack_pair(uint8_t *dst,const uint8_t *left,const uint8_t *right,uint8_t phase) __sdcccall(0) __naked {
    dst;left;right;phase; /* read from the stack below */
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        push de
        ld c,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        pop hl
        or a
        jr nz,001$
        ; left | (right >> 6)
        .rept 8
            ld a,(de)
            inc de
            rlca
            rlca
            and #0x03
            ld (hl),a
            ld a,(bc)
            inc bc
            or (hl)
            ld (hl+),a
            ld (hl+),a
        .endm
        ret
001$:
        dec a
        jp nz,002$
        ; (left << 2) | (right >> 4)
        .rept 8
            ld a,(bc)
            inc bc
            add a,a
            add a,a
            ld (hl),a
            ld a,(de)
            inc de
            swap a
            and #0x0f
            or (hl)
            ld (hl+),a
            ld (hl+),a
        .endm
        ret
002$:
        ; (left << 4) | (right >> 2), right has zero low bits
        .rept 8
            ld a,(bc)
            inc bc
            swap a
            and #0xf0
            ld (hl),a
            ld a,(de)
            inc de
            rrca
            rrca
            or (hl)
            ld (hl+),a
            ld (hl+),a
        .endm
        ret
    __endasm;
}
static void pack_span(uint8_t *dst,uint8_t width,const char *s){
    const uint8_t *a,*b;
    while(width){
        if(!*s){
            memset(dst,0,(uint16_t)width<<4u);
            break;
        }
        a=next_glyph(&s);
        b=width>=2u?next_glyph(&s):quest_compact_glyphs;
        pack_pair(dst,a,b,0u);
        if(!--width)break;
        a=width>=2u?next_glyph(&s):quest_compact_glyphs;
        pack_pair(dst+16u,b,a,1u);
        if(!--width)break;
        pack_pair(dst+32u,a,next_glyph(&s),2u);
        dst+=48u;
        --width;
    }
}
static const uint8_t sequential[20]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19};

/* Bank-local pattern transfer with the same signed-tile wrap as GBDK.
 * Check STAT before every pair: from a mode-0/1 sample to the second
 * write is 56 CPU clocks, less than the 80-dot mode-2 window even at
 * normal speed. VBlank interrupts and the caller's VRAM bank remain
 * unchanged. The default GBDK interrupt dispatcher also resumes in
 * mode 0/1; neither installed VBlank callback changes the VRAM bank.
 * Unrolling one tile avoids a branch for every byte.
 * Oldcall stack: first +2, count +3 (1..20), source +4. */
static void quest_tile_data(uint8_t first,uint8_t count,const uint8_t *src) __sdcccall(0) __naked {
    first;count;src;
    __asm
        push bc
        ldhl sp,#4
        ld e,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld d,#0x90
        ldh a,(#0x40)
        and #0x10
        jr z,001$
        ld d,#0x80
001$:
        swap e
        ld a,e
        and #0x0f
        add d
        ld d,a
        ld a,e
        and #0xf0
        ld e,a
002$:
        bit 3,d
        jr z,003$
        res 4,d
003$:
        .macro quest_pair ?ready
ready:
            ldh a,(#0x41)
            and #0x02
            jr nz,ready
            ld a,(hl+)
            ld (de),a
            inc de
            ld a,(hl+)
            ld (de),a
            inc de
        .endm
        .rept 8
            quest_pair
        .endm
        dec c
        jp nz,002$
        pop bc
        ret
    __endasm;
}

static void draw_rule(uint8_t *dst,uint8_t end){
    /* Text starts at x=40. Brighten x=88..155, stopping at
     * x=107 when TRACKED starts at x=112 in the art palette. */
    uint8_t i;
    for(i=0u;i<QUEST_TEXT_WIDTH;i++,dst+=16u){
        if(i<6u || i>end)dst[14]=0xffu;
        else if(i<end)dst[15]=0xffu;
        else {dst[15]|=0xf0u;dst[14]|=0x0fu;}
    }
}

static void pack_line(uint8_t x,uint8_t y,uint8_t width,uint8_t base,
                      const char *text,const char *tail,uint8_t split,
                      uint8_t role,uint8_t tail_role,uint8_t divider,uint8_t remap){
    uint8_t tiles[20u*16u];
    if(!tail)split=width;
    pack_span(tiles,split,text);
    if(tail)pack_span(tiles+((uint16_t)split<<4u),width-split,tail);
    if(divider)draw_rule(tiles,tail?8u:14u);
    VBK_REG=VBK_ATTRIBUTES;
    quest_tile_data(base,width,tiles);
    fill_bkg_rect(x,y,split,1u,8u|role);
    if(tail)fill_bkg_rect(x+split,y,width-split,1u,8u|tail_role);
    VBK_REG=VBK_TILES;
    if(remap)set_bkg_based_tiles(x,y,width,1u,sequential,base);
}
static void console_text(uint8_t x,uint8_t y,const char *s){
    uint8_t tiles[20],n=0u;
    while(n<20u-x && *s)tiles[n++]=(uint8_t)(*s++-' ');
    if(n)set_bkg_tiles(x,y,n,1u,tiles);
}
static void copy_text(char *dst,const char *src){
    uint8_t n=0u;
    while(n<20u && *src)dst[n++]=*src++;
    dst[n]=0;
}
static QuestCard *quest_add(QuestView *v,uint8_t kind,uint8_t world,uint8_t pin,const char *title,const char *detail){
    uint8_t i=v->count++;
    QuestCard *c;
    if((i>>2u)!=(v->cursor>>2u))return 0;
    c=&v->cards[v->visible++];
    c->kind=kind;c->world=world;c->pin=pin;c->detail_role=ST_UI_INFO;
    copy_text(c->title,title);copy_text(c->detail,detail);
    return c;
}
static void deadline(QuestCard *c,uint8_t left,uint8_t urgent,uint8_t safe){
    if(!c)return;
    if(safe)sprintf(c->detail,"%u safe warp%s",(unsigned)left,left==1u?"":"s");
    else sprintf(c->detail,"%u warp%s left",(unsigned)left,left==1u?"":"s");
    c->detail_role=urgent?ST_UI_DANGER:ST_UI_CAUTION;
}
/* Use the same division-free formatter as the market. Packed text
 * takes ASCII, while the formatter writes console tile indices. */
static uint8_t number(char *s,uint8_t start,uint32_t n){
    uint8_t i,end=st_text_u32((uint8_t *)s,start,n);
    for(i=start;i<end;i++)s[i]+=' ';
    s[end]=0;
    return end;
}
/* The palette slots have explicit page-local ownership:
 * 0 cream text, 1 blue focus, 2 blue detail, 3 green direct/HERE,
 * 4 caution, 5 danger, 6 shared footer, 7 four-color illustration/gold.
 * Distance palettes 2/3 share both rule inks. Palette 7 already
 * has the same dim ink under the tracked label. */
static const palette_color_t quest_palette[6][4]={
    {RGB(1,4,9),RGB(3,7,13),RGB(14,24,29),RGB(31,29,22)},
    {RGB(4,11,17),RGB(6,14,21),RGB(14,24,29),RGB(31,29,22)},
    {RGB(1,4,9),RGB(3,7,13),RGB(6,12,18),RGB(14,24,29)},
    {RGB(1,4,9),RGB(3,7,13),RGB(6,12,18),RGB(17,31,21)},
    {RGB(1,4,9),RGB(15,9,4),RGB(14,24,29),RGB(31,26,12)},
    {RGB(1,4,9),RGB(16,6,8),RGB(14,24,29),RGB(31,18,19)}
};
static const palette_color_t quest_art_ink[4]={RGB(1,4,9),RGB(3,7,13),RGB(13,22,28),RGB(31,28,18)};

/* The list and revealed targets cannot change while browsing. Rebuild
 * these ten bytes on each entry (also from the picker) and page turn.
 * Worlds supply distances; identities distinguish cards sharing a port. */
static uint8_t goals[ST_QUESTS_PER_PAGE],pins[ST_QUESTS_PER_PAGE],visible,active;

uint8_t st_campaign_log_map_target(const STGame *g,uint8_t cursor) ST_GAME_BANKED {
    uint8_t i=cursor&3u,world=goals[i];
    if(i>=visible || !pins[i] || !st_map_is_reachable(g,world))return ST_SYSTEMS;
    return world;
}

static uint8_t action(uint8_t pin){
    return !pin?ST_CTL_NONE:pin==active?ST_CTL_UNTRACK:ST_CTL_TRACK;
}
/* Reuse the five blank summary tiles between Page n/m and quest count.
 * Every page already maps these BG1 patterns; no new font/tile range. */
static void draw_shortcut(uint8_t world){
    pack_line(7u,15u,5u,227u,world<ST_SYSTEMS?"R:Map":"",0,5u,ST_UI_INFO,0u,0u,0u);
}
static void draw_nav(const STGame *g){
    pack_line(0u,1u,20u,180u,st_system_names[g->current],
              active?"Nav:One":"Nav:All",14u,ST_UI_INFO,0u,0u,1u);
}
static void draw_distance(const STGame *g,uint8_t i,uint8_t world,uint8_t remap){
    uint8_t y=QUEST_FIRST_ROW+3u*i,tilebase=45u*i;
    uint8_t here=0u,route=0u,role=ST_UI_INFO;
    const char *tracked=0;
    char dist[12];
    dist[0]=0;
    if(world<ST_SYSTEMS){
        here=(uint8_t)(g->current==world);
        route=here?0u:st_map_is_reachable(g,world);
        if(here)strcpy(dist,"HERE");
        else {
            uint8_t pc=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[world]);
            if(route)dist[0]='*';
            strcpy(dist+number(dist,route?1u:0u,pc)," pc");
        }
        if(here||route)role=ST_UI_GOOD;
        if(pins[i] && pins[i]==active)tracked="TRACKED";
    }
    /* A's information order: mission title, details, then left-aligned
     * distance. The gold active-tracking label is a separate right span. */
    pack_line(QUEST_TEXT_X,y+2u,QUEST_TEXT_WIDTH,tilebase+30u,dist,tracked,9u,role,7u,
              (uint8_t)(i+1u<visible),remap);
}

static void draw_card(const STGame *g,const QuestView *v,uint8_t i,uint8_t remap){
    const QuestCard *c=&v->cards[i];
    uint8_t y=QUEST_FIRST_ROW+3u*i,base=ST_QUEST_SCENE_BASE+12u*i;
    uint8_t tilebase=45u*i,selected=(i==(v->cursor&3u));
    VBK_REG=VBK_TILES;
    quest_tile_data(base,12u,quest_log_tiles[c->kind]);
    if(remap){
        set_bkg_based_tiles(0u,y,4u,3u,sequential,base);
        fill_bkg_rect_attributes(0u,y,4u,3u,7u);
        VBK_REG=VBK_TILES;
    }
    if(selected){
        set_bkg_tile_xy(4u,y,(uint8_t)('|' - ' '));
        fill_bkg_rect_attributes(4u,y,1u,1u,ST_UI_HEADING);
        VBK_REG=VBK_TILES;
    }
    pack_line(QUEST_TEXT_X,y,QUEST_TEXT_WIDTH,tilebase,c->title,0,15u,
              selected?ST_UI_HEADING:0u,0u,0u,remap);
    pack_line(QUEST_TEXT_X,y+1u,QUEST_TEXT_WIDTH,tilebase+15u,c->detail,0,15u,c->detail_role,0u,0u,remap);
    draw_distance(g,i,c->world,remap);
}

static void focus(uint8_t i,uint8_t role){
    uint8_t y=QUEST_FIRST_ROW+3u*i;
    VBK_REG=VBK_TILES;
    set_bkg_tile_xy(4u,y,role?(uint8_t)('|' - ' '):0u);
    fill_bkg_rect_attributes(4u,y,1u,1u,role);
    fill_bkg_rect_attributes(QUEST_TEXT_X,y,QUEST_TEXT_WIDTH,1u,8u|role);
    VBK_REG=VBK_TILES;
}

static uint8_t draw_page(const STGame *g,uint8_t cursor,uint8_t turn){
    QuestView v;
    QuestCard *c;
    uint8_t pages,i,tracking;
    char page[]="Page 1/1",count[12];
    uint8_t resident=turn?visible:0u;
    v.cursor=cursor;v.count=0u;v.visible=0u;
    active=st_map_pinned_world(g)<ST_SYSTEMS?g->career_extension[ST_QUEST_PIN_BYTE]:ST_QUEST_PIN_NONE;
    tracking=(uint8_t)(active || st_map_quest_targets(g,0));
    if(g->campaign.moon_bought)quest_add(&v,ST_QUEST_ICON_MOON,ST_EVENT_UTOPIA,ST_QUEST_PIN_MOON,"Claim moon at Utopia","Moon purchased");
    if(g->campaign.medicine==1u)quest_add(&v,ST_QUEST_ICON_MEDICINE,ST_EVENT_JAPORI,ST_QUEST_PIN_MEDICINE,"Antidote to Japori","10 bays reserved");
    if(g->campaign.artifact)quest_add(&v,ST_QUEST_ICON_SEARCH,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Find Prof. Berger","Hi-tech world");
    if(g->campaign_extra.jarek==1u)quest_add(&v,ST_QUEST_ICON_PASSENGER,ST_EVENT_DEVIDIA,ST_QUEST_PIN_JAREK,"Jarek to Devidia","1 berth reserved");
    if(g->campaign_extra.invasion>=1u&&g->campaign_extra.invasion<ST_INVASION_FAILED)
        deadline(quest_add(&v,ST_QUEST_ICON_ALERT,ST_EVENT_GEMULON,ST_QUEST_PIN_INVASION,"Warn Gemulon",""),
                 (uint8_t)(7u-g->campaign_extra.invasion),g->campaign_extra.invasion>=5u,1u);
    else if(g->campaign_extra.invasion==ST_INVASION_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_EVENT_GEMULON,ST_QUEST_PIN_INVASION,"Gemulon: get reward","Reward pending");
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)quest_add(&v,ST_QUEST_ICON_ALERT,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Gemulon invaded","");
    if(g->wild.status==1u)quest_add(&v,ST_QUEST_ICON_PASSENGER,ST_EVENT_KRAVAT,ST_QUEST_PIN_WILD,"Wild to Kravat","1 berth reserved");
    if(st_reactor_active(g))
        deadline(quest_add(&v,ST_QUEST_ICON_REACTOR,ST_REACTOR_NIX,ST_QUEST_PIN_REACTOR,"Reactor to Nix",""),
                 g->cargo_quests.reactor<19u?(uint8_t)(19u-g->cargo_quests.reactor):0u,g->cargo_quests.reactor>=17u,1u);
    else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_REACTOR_NIX,ST_QUEST_PIN_REACTOR,"Nix: claim laser","Reward pending");
    if(st_tribbles(g)){
        c=quest_add(&v,ST_QUEST_ICON_TRIBBLE,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Tribbles: ","");
        if(c)number(c->title,10u,st_tribbles(g));
    }
    if(g->monster_status==1u)quest_add(&v,ST_QUEST_ICON_COMBAT,ST_BOSS_ACAMAR,ST_QUEST_PIN_MONSTER,"Monster at Acamar","Known target");
    if(g->monster_status==2u)quest_add(&v,ST_QUEST_ICON_REWARD,ST_BOSS_ACAMAR,ST_QUEST_PIN_MONSTER,"Acamar: get reward","Reward pending");
    if(g->dragonfly_status>=1u&&g->dragonfly_status<=4u){
        uint8_t world=st_boss_dragonfly_target(g->dragonfly_status);
        c=quest_add(&v,ST_QUEST_ICON_PURSUIT,world,ST_QUEST_PIN_DRAGONFLY,"","");
        if(c)sprintf(c->title,"Fly: %s",st_system_names[world]);
    }else if(g->dragonfly_status==5u)quest_add(&v,ST_QUEST_ICON_REWARD,st_boss_dragonfly_target(5u),ST_QUEST_PIN_DRAGONFLY,"Zalkon: get reward","Reward pending");
    else if(g->dragonfly_status==6u)quest_add(&v,ST_QUEST_ICON_REWARD,st_boss_dragonfly_target(6u),ST_QUEST_PIN_DRAGONFLY,"Zalkon: get shield","Reward pending");
    if(g->scarab_status==ST_SCARAB_HUNT)quest_add(&v,ST_QUEST_ICON_WORMHOLE,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Scarab: wormholes","");
    else if(g->scarab_status==ST_SCARAB_KILLED||g->scarab_status==ST_SCARAB_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Scarab: claim hull","");
    if(st_experiment_open(g))
        deadline(quest_add(&v,ST_QUEST_ICON_SCIENCE,ST_EX_DALED,ST_QUEST_PIN_EXPERIMENT,"Experiment at Daled",""),
                 (uint8_t)(11u-g->experiment_status),g->experiment_status>=9u,0u);
    else if(g->experiment_status==ST_EX_READY)quest_add(&v,ST_QUEST_ICON_SCIENCE,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Singularity ready","");
    else if(g->rip_probability)quest_add(&v,ST_QUEST_ICON_INSTABILITY,ST_SYSTEMS,ST_QUEST_PIN_NONE,"Space-time unstable","");

#ifdef ST_ACHIEVEMENT_REVIEW
    {
        uint8_t report=0u,world=st_ach_live_legacy_target(g,&report);
        if(g->frontier.charter){
            uint8_t to=g->frontier.stage==F_LEAD?g->frontier.origin:g->frontier.gate;
            quest_add(&v,ST_QUEST_ICON_WORMHOLE,to,ST_QUEST_PIN_FRONTIER,
                      "Start: Frontier",st_system_names[to]);
        }
        if(world<ST_SYSTEMS){
            c=quest_add(&v,report?ST_QUEST_ICON_REWARD:ST_QUEST_ICON_SEARCH,world,ST_QUEST_PIN_SURVEY,
                        report?"File report":"Legacy survey",st_system_names[world]);
            if(c && st_ach_live_legacy_paid()){
                STLegacyAssignment q;
                st_ach_live_legacy_view(g,&q);
                strcpy(c->title,report?"File":st_legacy_delivery(&q)?"Deliver":"Survey");
                if(report && g->current==world)strcat(c->title," here");
                else sprintf(c->title+strlen(c->title)," (%u left)",(unsigned)(ST_LEGACY_JUMPS-q.jumps));
            }
        }
    }
#endif
    if(!turn){
        set_bkg_palette(0u,6u,quest_palette[0]);set_bkg_palette(7u,1u,quest_art_ink);
        st_ui_colors_claim();
        VBK_REG=VBK_TILES;
        set_bkg_data(ST_QUEST_HEADER_WING,1u,quest_log_header);
        console_text(5u,0u,"QUEST LOG");
        fill_bkg_rect(0u,0u,3u,1u,ST_QUEST_HEADER_WING);
        fill_bkg_rect(17u,0u,3u,1u,ST_QUEST_HEADER_WING);
        st_ui_color_row(0u,ST_UI_HEADING);
#ifdef ST_UI_FONT_PREVIEW
        st_ui_emphasis_load();
        st_ui_emphasize_text(5u,0u,"QUEST LOG");
#endif
        draw_nav(g);
        if(v.count)pack_line(0u,2u,20u,200u,"*: Direct map route",0,20u,ST_UI_INFO,0u,0u,1u);
    }else if(v.visible<visible){
        /* A shorter last page must not inherit the previous cards. */
        uint8_t y=QUEST_FIRST_ROW+3u*v.visible,rows=3u*(visible-v.visible);
        fill_bkg_rect(0u,y,20u,rows,0u);
        fill_bkg_rect_attributes(0u,y,20u,rows,0u);
        VBK_REG=VBK_TILES;
    }
    visible=v.visible;
    memset(goals,ST_SYSTEMS,sizeof(goals));
    memset(pins,ST_QUEST_PIN_NONE,sizeof(pins));
    if(!v.count){
        /* The log's own search emblem and canonical console font form a
         * useful empty page, without a fake card, page count or new step. */
        quest_tile_data(ST_QUEST_SCENE_BASE,12u,quest_log_tiles[ST_QUEST_ICON_SEARCH]);
        set_bkg_based_tiles(8u,3u,4u,3u,sequential,ST_QUEST_SCENE_BASE);
        fill_bkg_rect_attributes(8u,3u,4u,3u,7u);
        VBK_REG=VBK_TILES;
        st_draw_quest_discovery(g,tracking);
        return 0u;
    }
    for(i=0u;i<visible;i++){
        goals[i]=v.cards[i].world;
        pins[i]=v.cards[i].pin;
        /* A resident row already maps the same text and art tile IDs.
         * Redraw their patterns and variable attributes, but map only
         * newly visible rows (including a return from a short page). */
        draw_card(g,&v,i,(uint8_t)(i>=resident));
    }
    pages=v.count?(uint8_t)((v.count+ST_QUESTS_PER_PAGE-1u)/ST_QUESTS_PER_PAGE):1u;
    /* At most thirteen cards (four pages) fit the quest catalog. */
    page[5]=(char)('1'+(cursor>>2u));
    page[7]=(char)('0'+pages);
    if(turn){
        /* Page n/m takes six tiles. The count is constant while browsing. */
        pack_line(0u,15u,6u,220u,page,0,6u,ST_UI_HEADING,0u,0u,0u);
    }else{
        sprintf(count,"%u quest%s",(unsigned)v.count,v.count==1u?"":"s");
        pack_line(0u,15u,20u,220u,page,count,13u,ST_UI_HEADING,ST_UI_HEADING,0u,1u);
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_ach_live_legacy_available(g,0u))console_text(0u,16u,tracking?"L:Legacy SEL: Track":"Left: Legacy");
        else
#endif
        console_text(0u,16u,tracking?(v.count>1u?"U/D Move SEL: Track":"Select: Track"):
                     v.count>1u?"Up/Down: Move":"Explore for clues");
        st_ui_color_row(16u,ST_UI_INFO);
    }
    draw_shortcut(st_campaign_log_map_target(g,cursor));
    st_ui_action_footer(action(pins[cursor&3u]),ST_CTL_BACK,6u);
    return v.count;
}

uint8_t st_draw_campaign_log(const STGame *g,uint8_t cursor,uint8_t *selected_id) ST_GAME_BANKED {
    uint8_t count=draw_page(g,cursor,0u);
    *selected_id=pins[cursor&3u];
    return count;
}

/* Only called for a real cursor move or a successful tracking change. */
uint8_t st_update_campaign_log(const STGame *g,uint8_t previous,uint8_t cursor) ST_GAME_BANKED {
    uint8_t i,old=previous&3u,next=cursor&3u,prior=action(pins[old]);
    if(previous!=cursor){
        focus(old,0u);
        if((previous>>2u)!=(cursor>>2u)){
            draw_page(g,cursor,1u);
            return pins[next];
        }
        focus(next,ST_UI_HEADING);
        {
            uint8_t before=st_campaign_log_map_target(g,previous),after=st_campaign_log_map_target(g,cursor);
            if((before<ST_SYSTEMS)!=(after<ST_SYSTEMS))draw_shortcut(after);
        }
    }else{
        uint8_t before=active;
        active=g->career_extension[ST_QUEST_PIN_BYTE];
        if(!before || !active)draw_nav(g);
        for(i=0u;i<visible;i++)
            if(pins[i] && (pins[i]==before || pins[i]==active))
                draw_distance(g,i,goals[i],0u);
    }
    if(prior!=action(pins[next]))st_ui_action_footer(action(pins[next]),ST_CTL_BACK,6u);
    return pins[next];
}
