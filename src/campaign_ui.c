/* Native 20-column port-event and quest screens. GPL-2.0-or-later. */
#pragma bank 15
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"
#include "cinematic.h"
#include "ui_controls.h"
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
    uint8_t event=st_campaign_event(g),available=ST_TRADE_OK;
    if(feedback!=ST_TRADE_OK){
        available=st_campaign_pickup_status(g,event);
        if(event==ST_EVENT_MORGAN_LASER && st_morgan_laser_slot(g)==ST_SLOTS)
            available=ST_TRADE_NO_SLOT;
        if(available!=ST_TRADE_OK)feedback=available;
    }
#ifdef ST_WIDE_MOON_OFFER
#define WARNING_ROW (event==ST_EVENT_MOON_SALE?14u:13u)
#else
#define WARNING_ROW 13u
#endif
    if(st_draw_event_art(event,feedback)){
        /* Every precomposed scene reserves the live world label and
         * row 16 for a refusal. Never draw a warning over art or text. */
        /* Precomposed offers reference the same BG0 cap tiles as the
         * ordinary footer. Their scene art lives entirely in BG1. */
        if(available!=ST_TRADE_OK)st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x80u);
        else st_ui_load_caps();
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
        }else{
            /* Keep a refused offer still while the player reads the reason. */
            st_cinematic_detail(ST_DETAIL_QUEST+event);
        }
        return;
    }
    line(0,"SPECIAL EVENT");
    if(feedback==ST_TRADE_OK){
        line(6,"Event completed");
        line(8,"See your quest log.");
        st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x80u);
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
        default:line(6,"No event available");st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x80u);return;
    }
    if(feedback==ST_TRADE_NO_FUNDS)line(WARNING_ROW,"Not enough credits");
    else if(feedback==ST_TRADE_NO_SPACE)line(WARNING_ROW,"Not enough free bays");
    else if(feedback==ST_TRADE_NO_SLOT)line(WARNING_ROW,(event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_WILD_PICKUP) ? "No free berth" : event==ST_EVENT_MORGAN_LASER ? "No free weapon slot" : event==ST_EVENT_LIGHTNING_SHIELD ? "No free shield slot" : "No free gadget slot");
    else if(feedback==ST_TRADE_UNAVAILABLE)line(WARNING_ROW,event==ST_EVENT_WILD_PICKUP ? (st_reactor_active(g) ? "Reactor aboard" : "Needs beam laser") : "Unavailable");
    if(feedback==ST_TRADE_NO_FUNDS || feedback==ST_TRADE_NO_SPACE ||
       feedback==ST_TRADE_NO_SLOT || feedback==ST_TRADE_UNAVAILABLE)
        st_ui_color_row(WARNING_ROW,ST_UI_DANGER);
    st_ui_action_footer(available==ST_TRADE_OK?ST_CTL_ACCEPT:ST_CTL_NONE,ST_CTL_BACK,0x80u);
}
#undef EVENT_TITLE
#undef EVENT_TITLE_AT
#undef WARNING_ROW
