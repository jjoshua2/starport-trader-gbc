/* Native 20-column port-event and quest screens. GPL-2.0-or-later. */
#pragma bank 15
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"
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
static void amount(uint32_t n){
    static const uint32_t places[]={100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,started=0u;
    for(i=0u;i<6u;i++){
        uint32_t place=places[i];
        char digit='0';
        while(n>=place){n-=place;++digit;}
        if(digit!='0'||started||i==5u){putchar(digit);started=1u;}
    }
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
    st_draw_event_art(event,feedback);
#ifdef ST_WIDE_JAREK_OFFER
#ifdef ST_WIDE_EXPERIMENT_OFFER
#ifdef ST_WIDE_QUEST_OFFERS
    if((event==ST_EVENT_CARGO || event==ST_EVENT_INVASION_WARNING || event==ST_EVENT_MONSTER_OFFER) && feedback!=ST_TRADE_OK){
        line(0,st_system_names[g->current]);
        if(feedback!=255u && feedback!=ST_TRADE_NONE){
            fill_bkg_rect(0u,16u,20u,1u,0u);
            line(16,feedback==ST_TRADE_NO_FUNDS?"Not enough credits":feedback==ST_TRADE_NO_SPACE?"Not enough free bays":"Unavailable");
            st_ui_color_row(16u,ST_UI_DANGER);
        }
        return;
    }
#endif
    if(event==ST_EVENT_EXPERIMENT_OFFER && feedback!=ST_TRADE_OK){
        line(0,st_system_names[g->current]);
        if(feedback!=255u && feedback!=ST_TRADE_NONE){
            fill_bkg_rect(0u,16u,20u,1u,0u);
            line(16,"Unavailable");st_ui_color_row(16u,ST_UI_DANGER);
        }
        return;
    }
#endif
    if(event==ST_EVENT_JAREK_PICKUP && feedback!=ST_TRADE_OK){
        /* Static map already contains the exact quest text and controls. */
        line(0,st_system_names[g->current]);
        if(feedback==ST_TRADE_NO_SLOT){
            fill_bkg_rect(0u,16u,20u,1u,0u);
            line(16,"No free berth");st_ui_color_row(16u,ST_UI_DANGER);
        }else if(feedback!=255u && feedback!=ST_TRADE_NONE){
            fill_bkg_rect(0u,16u,20u,1u,0u);
            line(16,"Unavailable");st_ui_color_row(16u,ST_UI_DANGER);
        }
        return;
    }
#endif
    line(0,"SPECIAL EVENT");
    if(feedback==ST_TRADE_OK){
        line(6,"Event completed");
        line(8,"See your quest log.");
        line(17,"B: PORT REPORT");
        return;
    }
    switch(event){
        case ST_EVENT_MONSTER_OFFER:
            EVENT_TITLE("SPACE MONSTER");line(7,"Defend Acamar from");line(8,"the space monster.");line(10,"Reward: 15000 cr");break;
        case ST_EVENT_MONSTER_REWARD:
            EVENT_TITLE("MONSTER DEFEATED");line(7,"Acamar thanks you.");line(10,"Reward: 15000 cr");break;
        case ST_EVENT_DRAGONFLY_OFFER:
            EVENT_TITLE("STOLEN DRAGONFLY");line(7,"Follow the ship to");line(8,"Baratas.");break;
        case ST_EVENT_DRAGONFLY_CLUE:
            EVENT_TITLE("DRAGONFLY SIGHTING");line(7,"Follow it to:");line(8,st_system_names[st_boss_dragonfly_target(g->dragonfly_status+1u)]);break;
        case ST_EVENT_DRAGONFLY_REWARD:
            EVENT_TITLE("DRAGONFLY DESTROYED");line(7,"Claim the reward.");break;
        case ST_EVENT_LIGHTNING_SHIELD:
            EVENT_TITLE("LIGHTNING SHIELD");line(7,"Install the shield.");line(10,"Needs a shield slot");break;
        case ST_EVENT_LOTTERY:
            EVENT_TITLE("LOTTERY WINNER");line(7,"Claim your prize.");
            line(10,"Reward: 1000 cr");break;
        case ST_EVENT_MOON_SALE:
#ifdef ST_WIDE_MOON_OFFER
            EVENT_TITLE_AT(10u,"MOON FOR SALE");line(11,"Buy a private moon");line(12,"near Utopia.");
            line(13,"Price: 500000 cr");
#else
            EVENT_TITLE("MOON FOR SALE");line(7,"Buy a private moon");line(8,"near Utopia.");
            line(10,"Price: 500000 cr");
#endif
            break;
        case ST_EVENT_MOON_CLAIM:
            EVENT_TITLE("YOUR MOON");line(7,"Settle at Utopia");line(8,"and end your career.");break;
        case ST_EVENT_SKILL:
            EVENT_TITLE("SKILL INCREASE");line(7,"Improve a random");line(8,"commander skill.");
            line(10,"Price: 3000 cr");break;
        case ST_EVENT_ERASE_RECORD:
            EVENT_TITLE("ERASE RECORD");line(7,"Clear your police");line(8,"record.");
            line(10,"Price: 5000 cr");break;
        case ST_EVENT_CARGO:
            EVENT_TITLE("SEALED CARGO");line(7,"Three sealed crates.");line(8,"Contents unknown.");
            line(10,"Price: 1000 cr");break;
        case ST_EVENT_MEDICINE_PICKUP:
            EVENT_TITLE("JAPORI DISEASE");line(7,"Deliver the antidote");line(8,"to Japori. Reserve");
            line(9,"10 cargo bays.");break;
        case ST_EVENT_MEDICINE_DELIVERY:
            EVENT_TITLE("ANTIDOTE DELIVERY");line(7,"Deliver the medicine");
            line(8,"and improve skills.");break;
        case ST_EVENT_ARTIFACT_PICKUP:
            EVENT_TITLE("ALIEN ARTIFACT");line(7,"Take the artifact");line(8,"to Professor Berger");
            line(9,"on a hi-tech world.");break;
        case ST_EVENT_ARTIFACT_DELIVERY:
            EVENT_TITLE("PROFESSOR BERGER");line(7,"Deliver the artifact.");
            line(10,"Reward: 20000 cr");break;
        case ST_EVENT_JAREK_PICKUP:
            EVENT_TITLE("AMBASSADOR JAREK");line(7,"Escort him safely");line(8,"to Devidia.");
            line(10,"Needs one free berth");break;
        case ST_EVENT_JAREK_DELIVERY:
            EVENT_TITLE("JAREK ARRIVES");line(7,"Return Jarek home.");
            line(10,"Trader skill +1");break;
        case ST_EVENT_INVASION_WARNING:
            EVENT_TITLE("ALIEN INVASION");line(7,"Warn Gemulon before");line(8,"the invasion begins.");
            line(10,"Deadline: 6 warps");break;
        case ST_EVENT_INVASION_RESCUED:
            EVENT_TITLE("GEMULON RESCUED");line(7,"The warning arrived");line(8,"in time!");
            line(10,"Claim your reward.");break;
        case ST_EVENT_INVASION_FAILED:
            EVENT_TITLE("GEMULON INVADED");line(7,"The warning came");line(8,"too late.");break;
        case ST_EVENT_COMPACTOR:
            EVENT_TITLE("FUEL COMPACTOR");line(7,"Install the reward.");
            line(8,"Fuel capacity: 18");line(10,"Needs a gadget slot");break;
        case ST_EVENT_WILD_PICKUP:
            EVENT_TITLE("JONATHAN WILD");line(7,"Smuggle Wild to");line(8,"Kravat.");line(9,"Beware police!");
            line(10,"One berth required");line(11,"Beam laser or better");break;
        case ST_EVENT_WILD_DELIVERY:
            EVENT_TITLE("WILD ARRIVES");line(7,"Your record is clear.");
            line(9,"Zeethibal is now");line(10,"available for hire.");break;
        case ST_EVENT_REACTOR_PICKUP:
            EVENT_TITLE("MORGAN'S REACTOR");line(7,"Deliver to Nix.");
            line(8,"Needs 15 cargo bays");line(10,"Dangerous cargo.");
            if(g->wild.status==1u)line(11,"Wild will leave");break;
        case ST_EVENT_REACTOR_DELIVER:
            EVENT_TITLE("REACTOR DELIVERED");line(7,"Morgan thanks you.");
            line(9,"Claim special laser");break;
        case ST_EVENT_MORGAN_LASER:
            EVENT_TITLE("MORGAN'S LASER");line(7,"Install the reward.");
            line(9,"Needs a weapon slot");break;
        case ST_EVENT_TRIBBLE_BUY:
            EVENT_TITLE("MERCHANT PRINCE");line(7,"A mysterious gift.");
            line(10,"Price: 1000 cr");break;
        case ST_EVENT_TRIBBLE_SELL:
            EVENT_TITLE("TRIBBLE BUYER");line(7,"Sell all tribbles.");
            gotoxy(0,10);printf("Reward: ");amount(st_tribbles(g)>>1);printf(" cr");break;
        case ST_EVENT_SCARAB_OFFER:
            EVENT_TITLE("SCARAB STOLEN");line(7,"Find it at the exit");
            line(8,"of a wormhole.");
            line(10,"Pulse/Morgan lasers");line(11,"can pierce its hull.");break;
        case ST_EVENT_SCARAB_DESTROYED:
            EVENT_TITLE("SCARAB DESTROYED");line(7,"Claim your reward.");break;
        case ST_EVENT_HULL_UPGRADE:
            EVENT_TITLE("UPGRADE HULL");line(7,"Strengthen this hull");
            line(10,"Hull strength +50");break;
        case ST_EVENT_EXPERIMENT_OFFER:
            EVENT_TITLE("DANGEROUS EXPERIMENT");line(7,"Stop Dr. Fehler's");
            line(8,"experiment at Daled.");line(10,"Deadline: 10 warps");break;
        case ST_EVENT_EXPERIMENT_STOP:
            EVENT_TITLE("EXPERIMENT STOPPED");line(7,"Claim a portable");
            line(8,"singularity.");line(10,"One free warp");break;
        case ST_EVENT_EXPERIMENT_FAILED:
            EVENT_TITLE("EXPERIMENT FAILED");line(7,"Space-time is torn.");
            line(8,"Warps may redirect.");break;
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
static uint8_t quest_row(uint8_t *entry,uint8_t page){
    uint8_t i=(*entry)++;
    return i/ST_QUESTS_PER_PAGE==page ? (uint8_t)(5u+2u*(i%ST_QUESTS_PER_PAGE)) : 0u;
}
static uint8_t quest_line(uint8_t *entry,uint8_t page,const char *label){
    uint8_t y=quest_row(entry,page);
    if(y)line(y,label);
    return y;
}
/* Keep the geometric distance and separate the route-selection cue.
 * '*' means the normal Navigator can select that known destination
 * using current fuel or a directed wormhole. It does not promise cash,
 * debt clearance, safe passage, a jump count or a hidden shortcut.
 * Leave the first 13 detail cells (cargo/berth/deadline) untouched. */
static void quest_distance(const STGame *g,uint8_t y,uint8_t world){
    uint8_t route,here;
    if(!y || world>=ST_SYSTEMS)return;
    here=(uint8_t)(g->current==world);
    route=here?0u:st_map_is_reachable(g,world);
    VBK_REG=VBK_TILES;
    if(route)set_bkg_tile_xy(13u,y+1u,(uint8_t)('*'-' '));
    gotoxy(14u,y+1u);
    if(here)printf("HERE");
    else printf("%u pc",(unsigned)st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[world]));
    fill_bkg_rect_attributes(13u,y+1u,7u,1u,(here || route)?ST_UI_GOOD:ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
static void quest_destination(const STGame *g,uint8_t *entry,uint8_t page,const char *label,uint8_t world){
    quest_distance(g,quest_line(entry,page,label),world);
}
static const palette_color_t quest_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
uint8_t st_draw_campaign_log(const STGame *g,uint8_t page) ST_GAME_BANKED {
    uint8_t entry=0u,y,pages;
    set_bkg_palette(0u,1u,quest_ink);
    st_ui_colors_begin(1u);
    line(0,"QUESTS SEL: TRACK");
    line(3,"QUEST LOG");st_ui_color_row(3u,ST_UI_HEADING);
    if(g->campaign.moon_bought)quest_destination(g,&entry,page,"Claim moon at Utopia",ST_EVENT_UTOPIA);
    if(g->campaign.medicine==1u){
        y=quest_line(&entry,page,"Antidote to Japori");if(y)line(y+1u,"10 bays res.");
        quest_distance(g,y,ST_EVENT_JAPORI);
    }
    if(g->campaign.artifact){
        y=quest_line(&entry,page,"Find Prof. Berger");if(y)line(y+1u,"on a hi-tech world");
    }
    if(g->campaign_extra.jarek==1u){
        y=quest_line(&entry,page,"Jarek to Devidia");if(y)line(y+1u,"1 berth res.");
        quest_distance(g,y,ST_EVENT_DEVIDIA);
    }
    if(g->campaign_extra.invasion>=1u && g->campaign_extra.invasion<ST_INVASION_FAILED){
        y=quest_line(&entry,page,"Warn Gemulon");
        if(y){uint8_t left=(uint8_t)(7u-g->campaign_extra.invasion);
            gotoxy(0,y+1u);printf("%u safe warp%s",(unsigned)left,left==1u?"":"s");
            st_ui_color_row(y+1u,g->campaign_extra.invasion>=5u?ST_UI_DANGER:ST_UI_CAUTION);}
        quest_distance(g,y,ST_EVENT_GEMULON);
    }else if(g->campaign_extra.invasion==ST_INVASION_REWARD)quest_destination(g,&entry,page,"Gemulon: get reward",ST_EVENT_GEMULON);
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)quest_line(&entry,page,"Gemulon invaded");
    if(g->wild.status==1u){
        y=quest_line(&entry,page,"Wild to Kravat");if(y)line(y+1u,"1 berth res.");
        quest_distance(g,y,ST_EVENT_KRAVAT);
    }
    if(st_reactor_active(g)){
        y=quest_line(&entry,page,"Reactor to Nix");
        if(y){uint8_t left=g->cargo_quests.reactor<19u?(uint8_t)(19u-g->cargo_quests.reactor):0u;
            gotoxy(0,y+1u);printf("%u safe warp%s",(unsigned)left,left==1u?"":"s");
            st_ui_color_row(y+1u,g->cargo_quests.reactor>=17u?ST_UI_DANGER:ST_UI_CAUTION);}
        quest_distance(g,y,ST_REACTOR_NIX);
    }else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)quest_destination(g,&entry,page,"Nix: claim laser",ST_REACTOR_NIX);
    if(st_tribbles(g)){
        y=quest_row(&entry,page);
        if(y){gotoxy(0,y);printf("Tribbles: ");amount(st_tribbles(g));}
    }
    if(g->monster_status==1u)quest_destination(g,&entry,page,"Monster at Acamar",ST_BOSS_ACAMAR);
    if(g->monster_status==2u)quest_destination(g,&entry,page,"Acamar: get reward",ST_BOSS_ACAMAR);
    if(g->dragonfly_status>=1u && g->dragonfly_status<=4u){
        y=quest_row(&entry,page);
        if(y){gotoxy(0,y);printf("Fly: %s",st_system_names[st_boss_dragonfly_target(g->dragonfly_status)]);}
        quest_distance(g,y,st_boss_dragonfly_target(g->dragonfly_status));
    }else if(g->dragonfly_status==5u)quest_destination(g,&entry,page,"Zalkon: get reward",st_boss_dragonfly_target(5u));
    else if(g->dragonfly_status==6u)quest_destination(g,&entry,page,"Zalkon: get shield",st_boss_dragonfly_target(6u));
    if(g->scarab_status==ST_SCARAB_HUNT)quest_line(&entry,page,"Scarab: wormholes");
    else if(g->scarab_status==ST_SCARAB_KILLED || g->scarab_status==ST_SCARAB_REWARD)
        quest_line(&entry,page,"Scarab: claim hull");
    if(st_experiment_open(g)){
        y=quest_row(&entry,page);
        if(y){uint8_t left=(uint8_t)(11u-g->experiment_status);
            gotoxy(0,y);printf("Daled: %u warp%s left",(unsigned)left,left==1u?"":"s");
            st_ui_color_row(y,g->experiment_status>=9u?ST_UI_DANGER:ST_UI_CAUTION);}
        quest_distance(g,y,ST_EX_DALED);
    }else if(g->experiment_status==ST_EX_READY)quest_line(&entry,page,"Singularity ready");
    else if(g->rip_probability)quest_line(&entry,page,"Space-time unstable");
    pages=entry?(uint8_t)((entry+ST_QUESTS_PER_PAGE-1u)/ST_QUESTS_PER_PAGE):1u;
    if(!entry)line(5,"No open quests");
    else {line(2,"*: DIRECT MAP ROUTE");st_ui_color_row(2u,ST_UI_INFO);}
    gotoxy(0,4);printf("Page %u/%u",(unsigned)(page+1u),(unsigned)pages);
    st_ui_color_row(4u,ST_UI_INFO);
    line(17,pages>1u?"U/D: PAGE  B: BACK":"B: BACK");
    return pages;
}
