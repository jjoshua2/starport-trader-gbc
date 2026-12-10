/* Native 20-column port-event and quest screens. GPL-2.0-or-later. */
#pragma bank 15
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"
#include "ui_controls.h"
#include "quest_log_tiles.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include "event_art.h"
#include "ui_colors.h"
#ifdef ST_STORY_MEDIUM_HEADINGS
#include "ui_font.h"
#endif
#include "map_projection.h"

/* Tribble counts and rewards are bounded by ST_TRIBBLE_MAX (100000).
 * Avoid repeated 32-bit division/modulo on the LR35902. Each decimal
 * position costs at most nine subtractions. Preserve internal zeros. */
static uint8_t amount_digits(char *dest,uint32_t n){
    static const uint32_t places[]={100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,used=0u;
    for(i=0u;i<6u;i++){
        uint32_t place=places[i];
        char digit='0';
        while(n>=place){n-=place;++digit;}
        if(digit!='0'||used||i==5u)dest[used++]=digit;
    }
    return used;
}
static void amount(uint32_t n){
    char digits[6];
    uint8_t used=amount_digits(digits,n),i;
    for(i=0u;i<used;i++)putchar(digits[i]);
}
/* The existing console font maps printable ASCII to tile c-' '.
 * Publish literal dialogue in one bounded tilemap transfer, without
 * repeated printf formatting/character VRAM waits. Every numeric field
 * and other console write explicitly positions its own cursor. */
static void line(uint8_t y,const char *s){
    uint8_t tiles[20],n=0u;
    while(n<20u && *s)tiles[n++]=(uint8_t)(*s++-' ');
    if(n){
        VBK_REG=VBK_TILES;
        set_bkg_tiles(0u,y,n,1u,tiles);
    }
}
/* Shared typed slots, resolved only from the event's disclosed state.
 * The precomposed map reserves a blank row for each dynamic value. */
enum { ST_QUEST_SLOT_WILD_LEAVES, ST_QUEST_SLOT_DRAGONFLY_TARGET,
       ST_QUEST_SLOT_TRIBBLE_REWARD };
/* Reward is the original floor(population/2), bounded by 50000.
 * Construct one row in RAM, not repeated per-character VRAM writes. */
static void quest_reward_line(uint8_t y,uint32_t reward){
    char text[18];
    const char *prefix="Reward: ";
    uint8_t n=0u;
    while(*prefix)text[n++]=*prefix++;
    n+=amount_digits(text+n,reward);
    text[n++]=' ';text[n++]='c';text[n++]='r';text[n]=0;
    line(y,text);
}
static void quest_dynamic_line(const STGame *g,uint8_t y,uint8_t slot){
    if(slot==ST_QUEST_SLOT_WILD_LEAVES){
        if(g->wild.status==1u)line(y,"Wild will leave");
    }else if(slot==ST_QUEST_SLOT_DRAGONFLY_TARGET){
        line(y,st_system_names[st_boss_dragonfly_target(g->dragonfly_status+1u)]);
    }else if(slot==ST_QUEST_SLOT_TRIBBLE_REWARD){
        quest_reward_line(y,st_tribbles(g)>>1);
    }
}
#ifdef ST_STORY_MEDIUM_HEADINGS
static void event_title(uint8_t row,const char *src){
    char title[21];
    uint8_t n=0u;
    while(n<20u && *src)title[n++]=*src++;
    title[n]=0;
    st_ui_story_heading_ram(row,title,ST_UI_HEADING);
}
#define EVENT_TITLE(s) event_title(6u,s)
#define EVENT_TITLE_AT(y,s) event_title(y,s)
#else
#define EVENT_TITLE(s) line(6,s)
#define EVENT_TITLE_AT(y,s) line(y,s)
#endif
void st_draw_campaign_event(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    uint8_t event=st_campaign_event(g);
#ifdef ST_WIDE_MOON_OFFER
#define WARNING_ROW (event==ST_EVENT_MOON_SALE?14u:13u)
#else
#define WARNING_ROW 13u
#endif
    if(st_draw_event_art(event,feedback)){
        /* Every precomposed scene reserves the live world label and
         * row 16 for a refusal. Never draw a warning over art or text. */
        line(0,st_system_names[g->current]);
        switch(event){
#include "quest_scene_dynamic.h"
            default:break;
        }
        if(feedback!=255u && feedback!=ST_TRADE_NONE){
            fill_bkg_rect(0u,16u,20u,1u,0u);
            if(feedback==ST_TRADE_NO_FUNDS)line(16,"Not enough credits");
            else if(feedback==ST_TRADE_NO_SPACE)line(16,"Not enough free bays");
            else if(feedback==ST_TRADE_NO_SLOT)line(16,(event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_WILD_PICKUP) ? "No free berth" : event==ST_EVENT_MORGAN_LASER ? "No free weapon slot" : event==ST_EVENT_LIGHTNING_SHIELD ? "No free shield slot" : "No free gadget slot");
            else if(feedback==ST_TRADE_UNAVAILABLE && event==ST_EVENT_WILD_PICKUP)
                line(16,st_reactor_active(g)?"Reactor aboard":"Needs beam laser");
            else line(16,"Unavailable");
            st_ui_color_row(16u,ST_UI_DANGER);
        }
        return;
    }
    line(0,"SPECIAL EVENT");
    if(feedback==ST_TRADE_OK){
        line(6,"Event completed");
        line(8,"See your quest log.");
        line(17,"B: PORT REPORT");
        return;
    }
    switch(event){
#include "quest_scene_legacy_text.h"
        case ST_EVENT_MOON_SALE:
#ifdef ST_WIDE_MOON_OFFER
            EVENT_TITLE_AT(10u,"MOON FOR SALE");line(11,"Buy a private moon");line(12,"near Utopia.");
            line(13,"Price: 500000 cr");
#else
            EVENT_TITLE("MOON FOR SALE");line(7,"Buy a private moon");line(8,"near Utopia.");
            line(10,"Price: 500000 cr");
#endif
            break;
        default:line(6,"No event available");line(17,"B: PORT REPORT");return;
    }
    if(feedback==ST_TRADE_NO_FUNDS)line(WARNING_ROW,"Not enough credits");
    else if(feedback==ST_TRADE_NO_SPACE)line(WARNING_ROW,"Not enough free bays");
    else if(feedback==ST_TRADE_NO_SLOT)line(WARNING_ROW,(event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_WILD_PICKUP) ? "No free berth" : event==ST_EVENT_MORGAN_LASER ? "No free weapon slot" : event==ST_EVENT_LIGHTNING_SHIELD ? "No free shield slot" : "No free gadget slot");
    else if(feedback==ST_TRADE_UNAVAILABLE)line(WARNING_ROW,event==ST_EVENT_WILD_PICKUP ? (st_reactor_active(g) ? "Reactor aboard" : "Needs beam laser") : "Unavailable");
    if(feedback==ST_TRADE_NO_FUNDS || feedback==ST_TRADE_NO_SPACE ||
       feedback==ST_TRADE_NO_SLOT || feedback==ST_TRADE_UNAVAILABLE)
        st_ui_color_row(WARNING_ROW,ST_UI_DANGER);
    line(15,"A: ACCEPT");
    line(17,"B: PORT REPORT");
}
#undef EVENT_TITLE
#undef EVENT_TITLE_AT
#undef WARNING_ROW
/* Six two-row entries keep details together without a WRAM text buffer.
 * Count every entry, even off-screen, so nothing can silently disappear. */
#define ST_QUESTS_PER_PAGE 6u
/* Framed 16x16 badges span the two existing entry rows. Titles have 18
 * cells and detail text has 11 before the seven-cell distance instrument. */
static uint8_t quest_row(uint8_t *entry,uint8_t page,uint8_t kind){
    uint8_t i=(*entry)++,y;
    if(i/ST_QUESTS_PER_PAGE!=page)return 0u;
    y=(uint8_t)(5u+2u*(i%ST_QUESTS_PER_PAGE));
    set_bkg_tiles(0u,y,2u,2u,quest_badge_maps[kind]);
    fill_bkg_rect_attributes(0u,y,20u,1u,7u);
    fill_bkg_rect_attributes(0u,y+1u,2u,1u,7u);
    VBK_REG=VBK_TILES;
    return y;
}
static uint8_t quest_line(uint8_t *entry,uint8_t page,const char *label,uint8_t kind){
    uint8_t y=quest_row(entry,page,kind),tiles[18],n=0u;
    if(y){
        while(n<18u && *label)tiles[n++]=(uint8_t)(*label++-' ');
        if(n)set_bkg_tiles(2u,y,n,1u,tiles);
    }
    return y;
}
static void quest_detail(uint8_t y,const char *s){
    uint8_t tiles[18],n=0u;
    while(n<18u && *s)tiles[n++]=(uint8_t)(*s++-' ');
    if(n)set_bkg_tiles(2u,y+1u,n,1u,tiles);
}
/* Keep the geometric distance and separate the route-selection cue.
 * '*' means the normal Navigator can select that known destination
 * using current fuel or a directed wormhole. It does not promise cash,
 * debt clearance, safe passage, a jump count or a hidden shortcut.
 * Leave the first 13 detail cells (cargo/berth/deadline) untouched. */
static void quest_distance(const STGame *g,uint8_t y,uint8_t world){
    uint8_t route,here;
    uint16_t distance;
    if(!y || world>=ST_SYSTEMS)return;
    here=(uint8_t)(g->current==world);
    route=here?0u:st_map_is_reachable(g,world);
    VBK_REG=VBK_TILES;
    if(route)set_bkg_tile_xy(13u,y+1u,(uint8_t)('*'-' '));
    if(here){gotoxy(16u,y+1u);printf("HERE");}
    else{
        distance=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[world]);
        gotoxy(distance>=100u?14u:distance>=10u?15u:16u,y+1u);
        printf("%u pc",(unsigned)distance);
    }
    fill_bkg_rect_attributes(13u,y+1u,7u,1u,(here || route)?ST_UI_GOOD:ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
static void quest_destination(const STGame *g,uint8_t *entry,uint8_t page,const char *label,uint8_t world,uint8_t kind){
    quest_distance(g,quest_line(entry,page,label,kind),world);
}
static const palette_color_t quest_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t quest_title_ink[4]={
    RGB(2,7,12),RGB(6,12,20),RGB(14,24,29),RGB(31,29,21)
};
/* Distance panels have a contrasting background; green is only HERE or
 * an actually map-selectable destination. */
static const palette_color_t quest_distance_inks[2][4]={
    {RGB(3,9,16),RGB(6,15,22),RGB(12,24,29),RGB(21,30,31)},
    {RGB(3,9,16),RGB(7,15,17),RGB(13,23,21),RGB(17,31,21)}
};
uint8_t st_draw_campaign_log(const STGame *g,uint8_t page) ST_GAME_BANKED {
    uint8_t entry=0u,y,pages;
    set_bkg_palette(0u,1u,quest_ink);
    st_ui_colors_begin(1u);
    set_bkg_palette(7u,1u,quest_title_ink);
    set_bkg_palette(2u,2u,quest_distance_inks[0]);
    VBK_REG=VBK_TILES;
    set_bkg_data(ST_QUEST_ICON_BASE,ST_QUEST_PATTERN_COUNT,quest_log_tiles);
    gotoxy(5u,0u);printf("QUEST LOG");
    fill_bkg_rect(0u,0u,2u,1u,ST_QUEST_HEADER_STAR);
    fill_bkg_rect(17u,0u,3u,1u,ST_QUEST_HEADER_WING);
    st_ui_color_row(0u,ST_UI_HEADING);
    line(3,"MISSIONS  SEL: Track");st_ui_color_row(3u,ST_UI_HEADING);
    if(g->campaign.moon_bought)quest_destination(g,&entry,page,"Claim moon: Utopia",ST_EVENT_UTOPIA,ST_QUEST_ICON_MOON);
    if(g->campaign.medicine==1u){
        y=quest_line(&entry,page,"Antidote to Japori",ST_QUEST_ICON_MEDICINE);if(y)quest_detail(y,"10 bays res");
        quest_distance(g,y,ST_EVENT_JAPORI);
    }
    if(g->campaign.artifact){
        y=quest_line(&entry,page,"Find Prof. Berger",ST_QUEST_ICON_SEARCH);if(y)quest_detail(y,"on a hi-tech world");
    }
    if(g->campaign_extra.jarek==1u){
        y=quest_line(&entry,page,"Jarek to Devidia",ST_QUEST_ICON_PASSENGER);if(y)quest_detail(y,"1 berth res");
        quest_distance(g,y,ST_EVENT_DEVIDIA);
    }
    if(g->campaign_extra.invasion>=1u && g->campaign_extra.invasion<ST_INVASION_FAILED){
        y=quest_line(&entry,page,"Warn Gemulon",ST_QUEST_ICON_ALERT);
        if(y){uint8_t left=(uint8_t)(7u-g->campaign_extra.invasion);
            gotoxy(2u,y+1u);printf("Safe wps:%u",(unsigned)left);
            fill_bkg_rect_attributes(2u,y+1u,11u,1u,g->campaign_extra.invasion>=5u?ST_UI_DANGER:ST_UI_CAUTION);
            VBK_REG=VBK_TILES;}
        quest_distance(g,y,ST_EVENT_GEMULON);
    }else if(g->campaign_extra.invasion==ST_INVASION_REWARD)quest_destination(g,&entry,page,"Gemulon: reward",ST_EVENT_GEMULON,ST_QUEST_ICON_REWARD);
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)quest_line(&entry,page,"Gemulon invaded",ST_QUEST_ICON_ALERT);
    if(g->wild.status==1u){
        y=quest_line(&entry,page,"Wild to Kravat",ST_QUEST_ICON_PASSENGER);if(y)quest_detail(y,"1 berth res");
        quest_distance(g,y,ST_EVENT_KRAVAT);
    }
    if(st_reactor_active(g)){
        y=quest_line(&entry,page,"Reactor to Nix",ST_QUEST_ICON_REACTOR);
        if(y){uint8_t left=g->cargo_quests.reactor<19u?(uint8_t)(19u-g->cargo_quests.reactor):0u;
            gotoxy(2u,y+1u);printf("Safe wps:%u",(unsigned)left);
            fill_bkg_rect_attributes(2u,y+1u,11u,1u,g->cargo_quests.reactor>=17u?ST_UI_DANGER:ST_UI_CAUTION);
            VBK_REG=VBK_TILES;}
        quest_distance(g,y,ST_REACTOR_NIX);
    }else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)quest_destination(g,&entry,page,"Nix: claim laser",ST_REACTOR_NIX,ST_QUEST_ICON_REWARD);
    if(st_tribbles(g)){
        y=quest_row(&entry,page,ST_QUEST_ICON_TRIBBLE);
        if(y){gotoxy(2u,y);printf("Tribbles: ");amount(st_tribbles(g));}
    }
    if(g->monster_status==1u)quest_destination(g,&entry,page,"Monster at Acamar",ST_BOSS_ACAMAR,ST_QUEST_ICON_COMBAT);
    if(g->monster_status==2u)quest_destination(g,&entry,page,"Acamar: get reward",ST_BOSS_ACAMAR,ST_QUEST_ICON_REWARD);
    if(g->dragonfly_status>=1u && g->dragonfly_status<=4u){
        y=quest_row(&entry,page,ST_QUEST_ICON_PURSUIT);
        if(y){gotoxy(2u,y);printf("Fly: %s",st_system_names[st_boss_dragonfly_target(g->dragonfly_status)]);}
        quest_distance(g,y,st_boss_dragonfly_target(g->dragonfly_status));
    }else if(g->dragonfly_status==5u)quest_destination(g,&entry,page,"Zalkon: get reward",st_boss_dragonfly_target(5u),ST_QUEST_ICON_REWARD);
    else if(g->dragonfly_status==6u)quest_destination(g,&entry,page,"Zalkon: get shield",st_boss_dragonfly_target(6u),ST_QUEST_ICON_REWARD);
    if(g->scarab_status==ST_SCARAB_HUNT)quest_line(&entry,page,"Scarab: wormholes",ST_QUEST_ICON_WORMHOLE);
    else if(g->scarab_status==ST_SCARAB_KILLED || g->scarab_status==ST_SCARAB_REWARD)
        quest_line(&entry,page,"Scarab: claim hull",ST_QUEST_ICON_REWARD);
    if(st_experiment_open(g)){
        y=quest_row(&entry,page,ST_QUEST_ICON_SCIENCE);
        if(y){uint8_t left=(uint8_t)(11u-g->experiment_status);
            gotoxy(2u,y);printf("Daled %u wp%s left",(unsigned)left,left==1u?"":"s");
            fill_bkg_rect_attributes(2u,y,18u,1u,g->experiment_status>=9u?ST_UI_DANGER:ST_UI_CAUTION);
            VBK_REG=VBK_TILES;}
        quest_distance(g,y,ST_EX_DALED);
    }else if(g->experiment_status==ST_EX_READY)quest_line(&entry,page,"Singularity ready",ST_QUEST_ICON_SCIENCE);
    else if(g->rip_probability)quest_line(&entry,page,"Spacetime unstable",ST_QUEST_ICON_INSTABILITY);
    pages=entry?(uint8_t)((entry+ST_QUESTS_PER_PAGE-1u)/ST_QUESTS_PER_PAGE):1u;
    if(!entry)line(5,"No open quests");
    else {line(2,"*: DIRECT MAP ROUTE");st_ui_color_row(2u,ST_UI_INFO);}
    gotoxy(0u,4u);printf("Entries: %u",(unsigned)entry);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,6u);
    gotoxy(0u,17u);
    if(pages>1u)printf("U/D ");
    printf("Page %u/%u",(unsigned)(page+1u),(unsigned)pages);
    return pages;
}
