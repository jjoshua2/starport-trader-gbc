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
#include "map_projection.h"
#include "quest_log_tiles.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif

#define ST_QUESTS_PER_PAGE 4u
#define QUEST_FIRST_ROW 3u
#define QUEST_TEXT_X 5u
#define QUEST_TEXT_WIDTH 15u

typedef struct {
    uint8_t kind,world,detail_role;
    char title[21],detail[21];
} QuestCard;
typedef struct {
    uint8_t cursor,count,visible,tracked;
    QuestCard cards[ST_QUESTS_PER_PAGE];
} QuestView;

/* Body glyphs are the existing console letter shapes, not rescaled:
 * the generated source verifies that each fits the first six pixels.
 * Compose one eight-pixel-high line in RAM, then publish its native
 * 2bpp patterns and attributes. No live VRAM reads or LCD blanking.
 * The second span starts on a tile boundary, so semantic colors cannot
 * bleed into neighboring text. Only distance rows have a rule. Its
 * dim ends use ink 1 and the middle uses ink 2, so ORing the rule
 * into the last scanline leaves ink 3 descenders intact. */
static void pack_span(uint8_t *tiles,uint8_t end,uint8_t px,const char *s){
    uint8_t ch,r,b;
    const uint8_t *glyph;
    uint8_t *dst;
    /* Each span starts on a tile boundary and advances six pixels.
     * The only shifts are 0, 2, 4 and 6. Constant shifts avoid the
     * SDCC variable-shift loops and recomputed 16-bit offsets per scan.
     * The generator guarantees zero low two bits for every glyph. */
    while(*s && (uint16_t)px+6u<=end){
        ch=(uint8_t)*s++;
        if(ch<32u || ch>126u)ch='?';
        glyph=quest_compact_glyphs+((uint16_t)(ch-32u)<<3u);
        dst=tiles+((uint16_t)(px&0xf8u)<<1u);
        switch(px&7u){
        case 0u:
            for(r=8u;r;--r){*dst|=*glyph++;dst+=2u;}
            break;
        case 2u:
            for(r=8u;r;--r){*dst|=*glyph++>>2u;dst+=2u;}
            break;
        case 4u:
            for(r=8u;r;--r){b=*glyph++;*dst|=b>>4u;dst[16]|=(uint8_t)(b<<4u);dst+=2u;}
            break;
        case 6u:
            for(r=8u;r;--r){b=*glyph++;*dst|=b>>6u;dst[16]|=(uint8_t)(b<<2u);dst+=2u;}
            break;
        }
        px+=6u;
    }
}
static void pack_line(uint8_t x,uint8_t y,uint8_t width,uint8_t base,
                      const char *text,const char *tail,uint8_t split,
                      uint8_t role,uint8_t tail_role,uint8_t divider){
    uint8_t tiles[20u*16u],map[20],attrs[20],i,r;
    uint8_t *dst=tiles;
    memset(tiles,0,(uint16_t)width<<4u);
    pack_span(tiles,(uint8_t)((tail?split:width)*8u),0u,text);
    if(tail)pack_span(tiles,(uint8_t)(width*8u),(uint8_t)(split*8u),tail);
    for(i=0u;i<width;i++){
        for(r=8u;r;--r){dst[1]=dst[0];dst+=2u;}
        if(divider){
            /* Text starts at x=40. Brighten x=88..155, stopping at
             * x=107 when TRACKED starts at x=112 in the art palette. */
            uint8_t end=tail?8u:14u;
            if(i<6u || i>end)dst[-2]=0xffu;
            else if(i<end)dst[-1]=0xffu;
            else {dst[-1]|=0xf0u;dst[-2]|=0x0fu;}
        }
        map[i]=base+i;
        attrs[i]=(uint8_t)(8u|((tail && i>=split)?tail_role:role));
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(base,width,tiles);
    set_bkg_tiles(x,y,width,1u,attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,y,width,1u,map);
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
static QuestCard *quest_add(QuestView *v,uint8_t kind,uint8_t world,const char *title,const char *detail){
    uint8_t i=v->count++;
    QuestCard *c;
    if((i>>2u)!=(v->cursor>>2u))return 0;
    c=&v->cards[v->visible++];
    c->kind=kind;c->world=world;c->detail_role=ST_UI_INFO;
    copy_text(c->title,title);copy_text(c->detail,detail);
    return c;
}
static void deadline(QuestCard *c,uint8_t left,uint8_t urgent,uint8_t safe){
    if(!c)return;
    if(safe)sprintf(c->detail,"%u safe warp%s",(unsigned)left,left==1u?"":"s");
    else sprintf(c->detail,"%u warp%s left",(unsigned)left,left==1u?"":"s");
    c->detail_role=urgent?ST_UI_DANGER:ST_UI_CAUTION;
}
static void tribble_title(char *s,uint32_t n){
    char digits[6];
    uint8_t i=0u,j=10u;
    copy_text(s,"Tribbles: ");
    do{digits[i++]=(char)('0'+n%10UL);n/=10UL;}while(n&&i<6u);
    while(i)s[j++]=digits[--i];
    s[j]=0;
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

static void draw_card(const STGame *g,const QuestView *v,uint8_t i){
    const QuestCard *c=&v->cards[i];
    uint8_t y=QUEST_FIRST_ROW+3u*i,base=ST_QUEST_SCENE_BASE+12u*i;
    uint8_t tilebase=45u*i,selected=(i==(v->cursor&3u)),j,map[12];
    uint8_t here=0u,route=0u,role=ST_UI_INFO;
    const char *tracked=0;
    char dist[12];
    VBK_REG=VBK_TILES;
    set_bkg_data(base,12u,quest_log_tiles[c->kind]);
    for(j=0u;j<12u;j++)map[j]=base+j;
    set_bkg_tiles(0u,y,4u,3u,map);
    fill_bkg_rect_attributes(0u,y,4u,3u,7u);
    VBK_REG=VBK_TILES;
    if(selected){
        set_bkg_tile_xy(4u,y,(uint8_t)('|' - ' '));
        fill_bkg_rect_attributes(4u,y,1u,1u,ST_UI_HEADING);
        VBK_REG=VBK_TILES;
    }
    pack_line(QUEST_TEXT_X,y,QUEST_TEXT_WIDTH,tilebase,c->title,0,15u,
              selected?ST_UI_HEADING:0u,0u,0u);
    pack_line(QUEST_TEXT_X,y+1u,QUEST_TEXT_WIDTH,tilebase+15u,c->detail,0,15u,c->detail_role,0u,0u);
    dist[0]=0;
    if(c->world<ST_SYSTEMS){
        here=(uint8_t)(g->current==c->world);
        route=here?0u:st_map_is_reachable(g,c->world);
        if(here)strcpy(dist,"HERE");
        else sprintf(dist,"%s%u pc",route?"*":"",(unsigned)st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[c->world]));
        if(here||route)role=ST_UI_GOOD;
        if(c->world==v->tracked)tracked="TRACKED";
    }
    /* A's information order: mission title, details, then left-aligned
     * distance. The gold active-tracking label is a separate right span. */
    pack_line(QUEST_TEXT_X,y+2u,QUEST_TEXT_WIDTH,tilebase+30u,dist,tracked,9u,role,7u,
              (uint8_t)(i+1u<v->visible));
}

uint8_t st_draw_campaign_log(const STGame *g,uint8_t cursor,uint8_t tracked,uint8_t *selected_world) ST_GAME_BANKED {
    QuestView v;
    QuestCard *c;
    uint8_t pages,i,worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds),goal=ST_SYSTEMS;
    char page[16],count[12];
    v.cursor=cursor;v.count=0u;v.visible=0u;v.tracked=ST_SYSTEMS;
    for(i=0u;i<n;i++)if(worlds[i]==tracked){v.tracked=tracked;break;}
    if(g->campaign.moon_bought)quest_add(&v,ST_QUEST_ICON_MOON,ST_EVENT_UTOPIA,"Claim moon at Utopia","Moon purchased");
    if(g->campaign.medicine==1u)quest_add(&v,ST_QUEST_ICON_MEDICINE,ST_EVENT_JAPORI,"Antidote to Japori","10 bays reserved");
    if(g->campaign.artifact)quest_add(&v,ST_QUEST_ICON_SEARCH,ST_SYSTEMS,"Find Prof. Berger","Hi-tech world");
    if(g->campaign_extra.jarek==1u)quest_add(&v,ST_QUEST_ICON_PASSENGER,ST_EVENT_DEVIDIA,"Jarek to Devidia","1 berth reserved");
    if(g->campaign_extra.invasion>=1u&&g->campaign_extra.invasion<ST_INVASION_FAILED)
        deadline(quest_add(&v,ST_QUEST_ICON_ALERT,ST_EVENT_GEMULON,"Warn Gemulon",""),
                 (uint8_t)(7u-g->campaign_extra.invasion),g->campaign_extra.invasion>=5u,1u);
    else if(g->campaign_extra.invasion==ST_INVASION_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_EVENT_GEMULON,"Gemulon: get reward","Reward pending");
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)quest_add(&v,ST_QUEST_ICON_ALERT,ST_SYSTEMS,"Gemulon invaded","");
    if(g->wild.status==1u)quest_add(&v,ST_QUEST_ICON_PASSENGER,ST_EVENT_KRAVAT,"Wild to Kravat","1 berth reserved");
    if(st_reactor_active(g))
        deadline(quest_add(&v,ST_QUEST_ICON_REACTOR,ST_REACTOR_NIX,"Reactor to Nix",""),
                 g->cargo_quests.reactor<19u?(uint8_t)(19u-g->cargo_quests.reactor):0u,g->cargo_quests.reactor>=17u,1u);
    else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_REACTOR_NIX,"Nix: claim laser","Reward pending");
    if(st_tribbles(g)){
        c=quest_add(&v,ST_QUEST_ICON_TRIBBLE,ST_SYSTEMS,"","");
        if(c)tribble_title(c->title,st_tribbles(g));
    }
    if(g->monster_status==1u)quest_add(&v,ST_QUEST_ICON_COMBAT,ST_BOSS_ACAMAR,"Monster at Acamar","Known target");
    if(g->monster_status==2u)quest_add(&v,ST_QUEST_ICON_REWARD,ST_BOSS_ACAMAR,"Acamar: get reward","Reward pending");
    if(g->dragonfly_status>=1u&&g->dragonfly_status<=4u){
        uint8_t world=st_boss_dragonfly_target(g->dragonfly_status);
        c=quest_add(&v,ST_QUEST_ICON_PURSUIT,world,"","");
        if(c)sprintf(c->title,"Fly: %s",st_system_names[world]);
    }else if(g->dragonfly_status==5u)quest_add(&v,ST_QUEST_ICON_REWARD,st_boss_dragonfly_target(5u),"Zalkon: get reward","Reward pending");
    else if(g->dragonfly_status==6u)quest_add(&v,ST_QUEST_ICON_REWARD,st_boss_dragonfly_target(6u),"Zalkon: get shield","Reward pending");
    if(g->scarab_status==ST_SCARAB_HUNT)quest_add(&v,ST_QUEST_ICON_WORMHOLE,ST_SYSTEMS,"Scarab: wormholes","");
    else if(g->scarab_status==ST_SCARAB_KILLED||g->scarab_status==ST_SCARAB_REWARD)quest_add(&v,ST_QUEST_ICON_REWARD,ST_SYSTEMS,"Scarab: claim hull","");
    if(st_experiment_open(g))
        deadline(quest_add(&v,ST_QUEST_ICON_SCIENCE,ST_EX_DALED,"Experiment at Daled",""),
                 (uint8_t)(11u-g->experiment_status),g->experiment_status>=9u,0u);
    else if(g->experiment_status==ST_EX_READY)quest_add(&v,ST_QUEST_ICON_SCIENCE,ST_SYSTEMS,"Singularity ready","");
    else if(g->rip_probability)quest_add(&v,ST_QUEST_ICON_INSTABILITY,ST_SYSTEMS,"Space-time unstable","");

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
    pack_line(0u,1u,20u,180u,st_system_names[g->current],
              v.tracked<ST_SYSTEMS?"Nav:One":"Nav:All",14u,ST_UI_INFO,0u,0u);
    pack_line(0u,2u,20u,200u,"*: Direct map route",0,20u,ST_UI_INFO,0u,0u);
    for(i=0u;i<v.visible;i++)draw_card(g,&v,i);
    if(!v.count)pack_line(QUEST_TEXT_X,4u,15u,15u,"No open quests",0,15u,0u,0u,0u);
    if(v.visible && (cursor&3u)<v.visible){
        uint8_t world=v.cards[cursor&3u].world;
        for(i=0u;i<n;i++)if(worlds[i]==world){goal=world;break;}
    }
    pages=v.count?(uint8_t)((v.count+ST_QUESTS_PER_PAGE-1u)/ST_QUESTS_PER_PAGE):1u;
    sprintf(page,"Page %u/%u",(unsigned)((cursor>>2u)+1u),(unsigned)pages);
    sprintf(count,"%u quests",(unsigned)v.count);
    pack_line(0u,15u,20u,220u,page,count,13u,ST_UI_HEADING,ST_UI_HEADING,0u);
#ifdef ST_ACHIEVEMENT_REVIEW
    /* Use the existing legend, never overwrite the packed title or art.
     * Legacy remains a read-only shortcut until the separate dispatch opens. */
    if(st_ach_live_legacy_available(g,0u))console_text(0u,16u,"L:Legacy SEL: Track");
    else
#endif
    console_text(0u,16u,"U/D Move SEL: Track");
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(goal>=ST_SYSTEMS?ST_CTL_NONE:goal==v.tracked?ST_CTL_UNTRACK:ST_CTL_TRACK,ST_CTL_BACK,6u);
    *selected_world=goal;
    return v.count;
}
