/* Native 20-column port-event and quest screens. GPL-2.0-or-later. */
#pragma bank 15
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"

static void amount(uint32_t n){
    uint32_t div=100000UL;
    while(div>1UL && n<div)div/=10UL;
    while(div){putchar((char)('0'+n/div));n%=div;div/=10UL;}
}
static void line(uint8_t y,const char *s){
    gotoxy(0,y);printf("%s",s);
}
void st_draw_campaign_event(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    uint8_t event=st_campaign_event(g);
    line(3,"SPECIAL EVENT");
    if(feedback==ST_TRADE_OK){
        line(6,"Event completed");
        line(8,"See your quest log.");
        line(17,"B: PORT REPORT");
        return;
    }
    switch(event){
        case ST_EVENT_MONSTER_OFFER:
            line(5,"SPACE MONSTER");line(7,"Defend Acamar from");line(8,"the space monster.");line(10,"Reward: 15000 cr");break;
        case ST_EVENT_MONSTER_REWARD:
            line(5,"MONSTER DEFEATED");line(7,"Acamar thanks you.");line(10,"Reward: 15000 cr");break;
        case ST_EVENT_DRAGONFLY_OFFER:
            line(5,"STOLEN DRAGONFLY");line(7,"Follow the ship to");line(8,"Baratas.");break;
        case ST_EVENT_DRAGONFLY_CLUE:
            line(5,"DRAGONFLY SIGHTING");line(7,"Follow it to:");line(8,st_system_names[st_boss_dragonfly_target(g->dragonfly_status+1u)]);break;
        case ST_EVENT_DRAGONFLY_REWARD:
            line(5,"DRAGONFLY DESTROYED");line(7,"Claim the reward.");break;
        case ST_EVENT_LIGHTNING_SHIELD:
            line(5,"LIGHTNING SHIELD");line(7,"Install the shield.");line(10,"Needs a shield slot");break;
        case ST_EVENT_LOTTERY:
            line(5,"LOTTERY WINNER");line(7,"Claim your prize.");
            line(10,"Reward: 1000 cr");break;
        case ST_EVENT_MOON_SALE:
            line(5,"MOON FOR SALE");line(7,"Buy a private moon");line(8,"near Utopia.");
            line(10,"Price: 500000 cr");break;
        case ST_EVENT_MOON_CLAIM:
            line(5,"YOUR MOON");line(7,"Settle at Utopia");line(8,"and end your career.");break;
        case ST_EVENT_SKILL:
            line(5,"SKILL INCREASE");line(7,"Improve a random");line(8,"commander skill.");
            line(10,"Price: 3000 cr");break;
        case ST_EVENT_ERASE_RECORD:
            line(5,"ERASE RECORD");line(7,"Clear your police");line(8,"record.");
            line(10,"Price: 5000 cr");break;
        case ST_EVENT_CARGO:
            line(5,"SEALED CARGO");line(7,"Three sealed crates.");line(8,"Contents unknown.");
            line(10,"Price: 1000 cr");break;
        case ST_EVENT_MEDICINE_PICKUP:
            line(5,"JAPORI DISEASE");line(7,"Deliver the antidote");line(8,"to Japori. Reserve");
            line(9,"10 cargo bays.");break;
        case ST_EVENT_MEDICINE_DELIVERY:
            line(5,"ANTIDOTE DELIVERY");line(7,"Deliver the medicine");
            line(8,"and improve skills.");break;
        case ST_EVENT_ARTIFACT_PICKUP:
            line(5,"ALIEN ARTIFACT");line(7,"Take the artifact");line(8,"to Professor Berger");
            line(9,"on a hi-tech world.");break;
        case ST_EVENT_ARTIFACT_DELIVERY:
            line(5,"PROFESSOR BERGER");line(7,"Deliver the artifact.");
            line(10,"Reward: 20000 cr");break;
        case ST_EVENT_JAREK_PICKUP:
            line(5,"AMBASSADOR JAREK");line(7,"Escort him safely");line(8,"to Devidia.");
            line(10,"Needs one free berth");break;
        case ST_EVENT_JAREK_DELIVERY:
            line(5,"JAREK ARRIVES");line(7,"Return Jarek home.");
            line(10,"Trader skill +1");break;
        case ST_EVENT_INVASION_WARNING:
            line(5,"ALIEN INVASION");line(7,"Warn Gemulon before");line(8,"the invasion begins.");
            line(10,"Deadline: 6 warps");break;
        case ST_EVENT_INVASION_RESCUED:
            line(5,"GEMULON RESCUED");line(7,"The warning arrived");line(8,"in time!");
            line(10,"Claim your reward.");break;
        case ST_EVENT_INVASION_FAILED:
            line(5,"GEMULON INVADED");line(7,"The warning came");line(8,"too late.");break;
        case ST_EVENT_COMPACTOR:
            line(5,"FUEL COMPACTOR");line(7,"Install the reward.");
            line(8,"Fuel capacity: 18");line(10,"Needs a gadget slot");break;
        case ST_EVENT_WILD_PICKUP:
            line(5,"JONATHAN WILD");line(7,"Smuggle Wild to");line(8,"Kravat. Beware police!");
            line(10,"One berth required");line(11,"Beam laser or better");break;
        case ST_EVENT_WILD_DELIVERY:
            line(5,"WILD ARRIVES");line(7,"Your record is clear.");
            line(9,"Zeethibal is now");line(10,"available for hire.");break;
        case ST_EVENT_WILD_LEAVE:
            line(5,"WILD REFUSES WARP");line(7,"Buy a beam laser");line(8,"or let Wild leave.");
            line(10,"Accept to dismiss.");break;
        case ST_EVENT_REACTOR_PICKUP:
            line(5,"MORGAN'S REACTOR");line(7,"Deliver to Nix.");
            line(8,"Needs 15 cargo bays");line(10,"Dangerous cargo.");
            if(g->wild.status==1u)line(11,"Wild will leave");break;
        case ST_EVENT_REACTOR_DELIVER:
            line(5,"REACTOR DELIVERED");line(7,"Morgan thanks you.");
            line(9,"Claim special laser");break;
        case ST_EVENT_MORGAN_LASER:
            line(5,"MORGAN'S LASER");line(7,"Install the reward.");
            line(9,"Needs a weapon slot");break;
        case ST_EVENT_TRIBBLE_BUY:
            line(5,"MERCHANT PRINCE");line(7,"A mysterious gift.");
            line(10,"Price: 1000 cr");break;
        case ST_EVENT_TRIBBLE_SELL:
            line(5,"TRIBBLE BUYER");line(7,"Sell all tribbles.");
            gotoxy(0,10);printf("Reward: ");amount(st_tribbles(g)>>1);printf(" cr");break;
        case ST_EVENT_SCARAB_OFFER:
            line(5,"SCARAB STOLEN");line(7,"Find it at the exit");
            line(8,"of a wormhole.");
            line(10,"Pulse/Morgan lasers");line(11,"can pierce its hull.");break;
        case ST_EVENT_SCARAB_DESTROYED:
            line(5,"SCARAB DESTROYED");line(7,"Claim your reward.");break;
        case ST_EVENT_HULL_UPGRADE:
            line(5,"UPGRADE HULL");line(7,"Strengthen this hull");
            line(10,"Hull strength +50");break;
        case ST_EVENT_EXPERIMENT_OFFER:
            line(5,"DANGEROUS EXPERIMENT");line(7,"Stop Dr. Fehler's");
            line(8,"experiment at Daled.");line(10,"Deadline: 10 warps");break;
        case ST_EVENT_EXPERIMENT_STOP:
            line(5,"EXPERIMENT STOPPED");line(7,"Claim a portable");
            line(8,"singularity.");line(10,"One free warp");break;
        case ST_EVENT_EXPERIMENT_FAILED:
            line(5,"EXPERIMENT FAILED");line(7,"Space-time is torn.");
            line(8,"Warps may redirect.");break;
        default:line(6,"No event available");line(17,"B: PORT REPORT");return;
    }
    if(feedback==ST_TRADE_NO_FUNDS)line(13,"Not enough credits");
    else if(feedback==ST_TRADE_NO_SPACE)line(13,"Not enough free bays");
    else if(feedback==ST_TRADE_NO_SLOT)line(13,(event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_WILD_PICKUP) ? "No free berth" : event==ST_EVENT_MORGAN_LASER ? "No free weapon slot" : event==ST_EVENT_LIGHTNING_SHIELD ? "No free shield slot" : "No free gadget slot");
    else if(feedback==ST_TRADE_UNAVAILABLE)line(13,event==ST_EVENT_WILD_PICKUP ? (st_reactor_active(g) ? "Reactor aboard" : "Needs beam laser") : "Unavailable");
    line(15,"A: ACCEPT");
    line(17,"B: PORT REPORT");
}
void st_draw_campaign_log(const STGame *g) ST_GAME_BANKED {
    uint8_t y=5u,compact=st_campaign_open_quests(g)>4u || st_boss_open_quests(g)>0u;
    line(3,"QUEST LOG");
    if(g->campaign.moon_bought)line(y++,"Claim moon at Utopia");
    if(g->campaign.medicine==1u){line(y++,"Antidote to Japori");if(!compact)line(y++,"10 bays reserved");}
    if(g->campaign.artifact){line(y++,"Find Prof. Berger");if(!compact)line(y++,"on a hi-tech world");}
    if(g->campaign_extra.jarek==1u){line(y++,"Jarek to Devidia");if(!compact)line(y++,"One berth reserved");}
    if(g->campaign_extra.invasion>=1u && g->campaign_extra.invasion<ST_INVASION_FAILED){
        line(y++,"Warn Gemulon");
        gotoxy(0,y++);printf("%u safe warps left",(unsigned)(7u-g->campaign_extra.invasion));
    }else if(g->campaign_extra.invasion==ST_INVASION_REWARD)line(y++,"Gemulon: get reward");
    else if(g->campaign_extra.invasion==ST_INVASION_FAILED)line(y++,"Gemulon invaded");
    if(g->wild.status==1u){line(y++,"Wild to Kravat");if(!compact)line(y++,"One berth reserved");}
    if(st_reactor_active(g)){
        line(y++,"Reactor to Nix");
        gotoxy(0,y++);printf("%u safe warps left",(unsigned)(19u-g->cargo_quests.reactor));
    }else if(g->cargo_quests.reactor==ST_REACTOR_REWARD)line(y++,"Nix: claim laser");
    if(st_tribbles(g)){
        gotoxy(0,y++);printf("Tribbles: ");amount(st_tribbles(g));
    }
    if(g->monster_status==1u && y<17u)line(y++,"Monster at Acamar");
    if(g->monster_status==2u && y<17u)line(y++,"Acamar: get reward");
    if(g->dragonfly_status>=1u && g->dragonfly_status<=4u && y<17u){
        gotoxy(0,y++);printf("Fly: %s",st_system_names[st_boss_dragonfly_target(g->dragonfly_status)]);
    }else if((g->dragonfly_status==5u || g->dragonfly_status==6u) && y<17u)line(y++,"Zalkon: get shield");
    if(y<17u && g->scarab_status==ST_SCARAB_HUNT)line(y++,"Scarab: wormholes");
    else if(y<17u && (g->scarab_status==ST_SCARAB_KILLED || g->scarab_status==ST_SCARAB_REWARD))
        line(y++,"Scarab: claim hull");
    if(y<17u && st_experiment_open(g)){
        gotoxy(0,y++);printf("Daled: %u warps left",(unsigned)(11u-g->experiment_status));
    }else if(y<17u && g->experiment_status==ST_EX_READY)line(y++,"Singularity ready");
    else if(y<17u && g->rip_probability)line(y++,"Space-time unstable");
    if(y==5u)line(y,"No open quests");
    line(17,"B: BACK");
}
