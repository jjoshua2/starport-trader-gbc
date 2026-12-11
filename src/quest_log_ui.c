/* Native four-entry illustrated quest log. GPL-2.0-or-later.
 * Separate from event renderer to give art and interactive UI ROM headroom. */
#pragma bank 20
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "map_projection.h"
#include "quest_log_tiles.h"

#define ST_QUESTS_PER_PAGE 4u
typedef struct {
    uint8_t cursor,count,tracked,goal;
} QuestView;
/* All data is in the current renderer bank. No live VRAM reads. */
static void text_at(uint8_t x,uint8_t y,const char *s){
    uint8_t tiles[20],n=0u;
    while(n<20u-x && *s)tiles[n++]=(uint8_t)(*s++-' ');
    if(n)set_bkg_tiles(x,y,n,1u,tiles);
}
static uint8_t quest_row(QuestView *v,uint8_t kind){
    uint8_t i=v->count++,y,base,j,map[6];
    if((i>>2u)!=(v->cursor>>2u))return 0u;
    y=4u+3u*(i&3u);
    base=ST_QUEST_SCENE_BASE+6u*(i&3u);
    VBK_REG=VBK_TILES;
    set_bkg_data(base,6u,quest_log_tiles[kind]);
    for(j=0u;j<6u;j++)map[j]=base+j;
    set_bkg_tiles(0u,y+1u,3u,2u,map);
    fill_bkg_rect_attributes(0u,y+1u,3u,2u,7u);
    VBK_REG=VBK_TILES;
    if(i==v->cursor){
        st_ui_color_row(y,ST_UI_HEADING);
        set_bkg_tile_xy(3u,y+1u,(uint8_t)('>'-' '));
        fill_bkg_rect_attributes(3u,y+1u,1u,1u,ST_UI_INFO);
        VBK_REG=VBK_TILES;
    }
    return y;
}
static uint8_t quest_line(QuestView *v,const char *label,uint8_t kind){
    uint8_t y=quest_row(v,kind);
    if(y)text_at(0u,y,label);
    return y;
}
static void quest_detail(uint8_t y,const char *s){
    if(y)text_at(4u,y+1u,s);
}
/* Keep the known-destination marker separate from the selected row and
 * the active bearing. '*' means directly selectable, not a safe route. */
static void quest_distance(const STGame *g,QuestView *v,uint8_t y,uint8_t world){
    uint8_t route,here;
    uint16_t distance;
    if(!y || world>=ST_SYSTEMS)return;
    if(y==4u+3u*(v->cursor&3u))v->goal=world;
    here=(uint8_t)(g->current==world);
    route=here?0u:st_map_is_reachable(g,world);
    VBK_REG=VBK_TILES;
    if(world==v->tracked){
        text_at(4u,y+2u,"TRACKED");
        fill_bkg_rect_attributes(4u,y+2u,7u,1u,7u);
        VBK_REG=VBK_TILES;
    }
    if(route)set_bkg_tile_xy(13u,y+2u,(uint8_t)('*'-' '));
    if(here){gotoxy(16u,y+2u);printf("HERE");}
    else{
        distance=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[world]);
        gotoxy(distance>=100u?14u:distance>=10u?15u:16u,y+2u);
        printf("%u pc",(unsigned)distance);
    }
    fill_bkg_rect_attributes(13u,y+2u,7u,1u,(here||route)?ST_UI_GOOD:ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
static void quest_destination(const STGame *g,QuestView *v,const char *label,uint8_t world,uint8_t kind,const char *detail){
    uint8_t y=quest_line(v,label,kind);
    quest_detail(y,detail);
    quest_distance(g,v,y,world);
}
static const palette_color_t quest_ink[4]={RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)};
static const palette_color_t quest_art_ink[4]={RGB(1,4,9),RGB(5,12,21),RGB(14,24,29),RGB(31,29,21)};
static const palette_color_t quest_distance_inks[2][4]={
    {RGB(3,9,16),RGB(6,15,22),RGB(12,24,29),RGB(21,30,31)},
    {RGB(3,9,16),RGB(7,15,17),RGB(13,23,21),RGB(17,31,21)}
};
static void deadline(uint8_t y,uint8_t left,uint8_t urgent){
    if(!y)return;
    gotoxy(4u,y+1u);printf("%u safe warp%s",(unsigned)left,left==1u?"":"s");
    fill_bkg_rect_attributes(4u,y+1u,16u,1u,urgent?ST_UI_DANGER:ST_UI_CAUTION);
    VBK_REG=VBK_TILES;
}
static void tribble_amount(uint32_t n){
    char digits[6];
    uint8_t i=0u;
    do{digits[i++]=(char)('0'+n%10UL);n/=10UL;}while(n&&i<6u);
    while(i)putchar(digits[--i]);
}
uint8_t st_draw_campaign_log(const STGame *g,uint8_t cursor,uint8_t tracked,uint8_t *selected_world) ST_GAME_BANKED {
    QuestView v;
    uint8_t y,pages,worlds[ST_MAP_QUEST_MAX],i,n=st_map_quest_targets(g,worlds);
    v.cursor=cursor;v.count=0u;v.tracked=ST_SYSTEMS;v.goal=ST_SYSTEMS;
    for(i=0u;i<n;i++)if(worlds[i]==tracked){v.tracked=tracked;break;}
    set_bkg_palette(0u,1u,quest_ink);
    st_ui_colors_begin(1u);
    set_bkg_palette(7u,1u,quest_art_ink);
    set_bkg_palette(2u,2u,quest_distance_inks[0]);
    VBK_REG=VBK_TILES;
    set_bkg_data(ST_QUEST_HEADER_STAR,2u,quest_log_header);
    text_at(5u,0u,"QUEST LOG");
    fill_bkg_rect(0u,0u,2u,1u,ST_QUEST_HEADER_STAR);
    fill_bkg_rect(17u,0u,3u,1u,ST_QUEST_HEADER_WING);
    st_ui_color_row(0u,ST_UI_HEADING);
    text_at(13u,1u,v.tracked<ST_SYSTEMS?"Nav:One":"Nav:All");
    fill_bkg_rect_attributes(13u,1u,7u,1u,v.tracked<ST_SYSTEMS?7u:ST_UI_INFO);
    VBK_REG=VBK_TILES;
    text_at(0u,2u,"*: DIRECT MAP ROUTE");st_ui_color_row(2u,ST_UI_INFO);
    text_at(0u,3u,"U/D: Move SEL: Track");st_ui_color_row(3u,ST_UI_INFO);
    if(g->campaign.moon_bought)quest_destination(g,&v,"Claim moon at Utopia",ST_EVENT_UTOPIA,ST_QUEST_ICON_MOON,"Moon claim");
    if(g->campaign.medicine==1u)quest_destination(g,&v,"Antidote to Japori",ST_EVENT_JAPORI,ST_QUEST_ICON_MEDICINE,"10 bays reserved");
    if(g->campaign.artifact)quest_detail(quest_line(&v,"Find Prof. Berger",ST_QUEST_ICON_SEARCH),"Hi-tech world");
    if(g->campaign_extra.jarek==1u)quest_destination(g,&v,"Jarek to Devidia",ST_EVENT_DEVIDIA,ST_QUEST_ICON_PASSENGER,"1 berth reserved");
    if(g->campaign_extra.invasion>=1u&&g->campaign_extra.invasion<ST_INVASION_FAILED){
        y=quest_line(&v,"Warn Gemulon",ST_QUEST_ICON_ALERT);
        deadline(y,(uint8_t)(7u-g->campaign_extra.invasion),g->campaign_extra.invasion>=5u);
        quest_distance(g,&v,y,ST_EVENT_GEMULON);
    }else if(g->campaign_extra.invasion==ST_INVASION_REWARD)quest_destination(g,&v,"Gemulon: get reward",ST_EVENT_GEMULON,ST_QUEST_ICON_REWARD,"Reward pending");
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)quest_line(&v,"Gemulon invaded",ST_QUEST_ICON_ALERT);
    if(g->wild.status==1u)quest_destination(g,&v,"Wild to Kravat",ST_EVENT_KRAVAT,ST_QUEST_ICON_PASSENGER,"1 berth reserved");
    if(st_reactor_active(g)){
        y=quest_line(&v,"Reactor to Nix",ST_QUEST_ICON_REACTOR);
        deadline(y,g->cargo_quests.reactor<19u?(uint8_t)(19u-g->cargo_quests.reactor):0u,g->cargo_quests.reactor>=17u);
        quest_distance(g,&v,y,ST_REACTOR_NIX);
    }else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)quest_destination(g,&v,"Nix: claim laser",ST_REACTOR_NIX,ST_QUEST_ICON_REWARD,"Reward pending");
    if(st_tribbles(g)){
        y=quest_row(&v,ST_QUEST_ICON_TRIBBLE);
        if(y){gotoxy(0u,y);printf("Tribbles: ");tribble_amount(st_tribbles(g));}
    }
    if(g->monster_status==1u)quest_destination(g,&v,"Monster at Acamar",ST_BOSS_ACAMAR,ST_QUEST_ICON_COMBAT,"Known target");
    if(g->monster_status==2u)quest_destination(g,&v,"Acamar: get reward",ST_BOSS_ACAMAR,ST_QUEST_ICON_REWARD,"Reward pending");
    if(g->dragonfly_status>=1u&&g->dragonfly_status<=4u){
        y=quest_row(&v,ST_QUEST_ICON_PURSUIT);
        if(y){gotoxy(0u,y);printf("Fly: %s",st_system_names[st_boss_dragonfly_target(g->dragonfly_status)]);}
        quest_distance(g,&v,y,st_boss_dragonfly_target(g->dragonfly_status));
    }else if(g->dragonfly_status==5u)quest_destination(g,&v,"Zalkon: get reward",st_boss_dragonfly_target(5u),ST_QUEST_ICON_REWARD,"Reward pending");
    else if(g->dragonfly_status==6u)quest_destination(g,&v,"Zalkon: get shield",st_boss_dragonfly_target(6u),ST_QUEST_ICON_REWARD,"Reward pending");
    if(g->scarab_status==ST_SCARAB_HUNT)quest_line(&v,"Scarab: wormholes",ST_QUEST_ICON_WORMHOLE);
    else if(g->scarab_status==ST_SCARAB_KILLED||g->scarab_status==ST_SCARAB_REWARD)quest_line(&v,"Scarab: claim hull",ST_QUEST_ICON_REWARD);
    if(st_experiment_open(g)){
        y=quest_row(&v,ST_QUEST_ICON_SCIENCE);
        if(y){
            uint8_t left=(uint8_t)(11u-g->experiment_status);
            gotoxy(0u,y);printf("Daled: %u warp%s left",(unsigned)left,left==1u?"":"s");
            quest_detail(y,"Stop experiment");
            fill_bkg_rect_attributes(4u,y+1u,16u,1u,g->experiment_status>=9u?ST_UI_DANGER:ST_UI_CAUTION);
            VBK_REG=VBK_TILES;
        }
        quest_distance(g,&v,y,ST_EX_DALED);
    }else if(g->experiment_status==ST_EX_READY)quest_line(&v,"Singularity ready",ST_QUEST_ICON_SCIENCE);
    else if(g->rip_probability)quest_line(&v,"Space-time unstable",ST_QUEST_ICON_INSTABILITY);
    pages=v.count?(uint8_t)((v.count+ST_QUESTS_PER_PAGE-1u)/ST_QUESTS_PER_PAGE):1u;
    if(!v.count)text_at(0u,5u,"No open quests");
    gotoxy(0u,16u);printf("Page %u/%u  %u quests",(unsigned)((cursor>>2u)+1u),(unsigned)pages,(unsigned)v.count);
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(v.goal>=ST_SYSTEMS?ST_CTL_NONE:v.goal==v.tracked?ST_CTL_UNTRACK:ST_CTL_TRACK,ST_CTL_BACK,6u);
    *selected_world=v.goal;
    return v.count;
}
