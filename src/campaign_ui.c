/* Native 20-column port-event and quest screens. GPL-2.0-or-later. */
#pragma bank 11
#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_ui.h"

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
        default:line(6,"No event available");line(17,"B: PORT REPORT");return;
    }
    if(feedback==ST_TRADE_NO_FUNDS)line(13,"Not enough credits");
    else if(feedback==ST_TRADE_NO_SPACE)line(13,"Not enough free bays");
    else if(feedback==ST_TRADE_UNAVAILABLE)line(13,"Unavailable");
    line(15,"A: ACCEPT");
    line(17,"B: PORT REPORT");
}
void st_draw_campaign_log(const STGame *g) ST_GAME_BANKED {
    uint8_t y=5u;
    line(3,"QUEST LOG");
    if(g->campaign.moon_bought){line(y++,"Claim moon at Utopia");++y;}
    if(g->campaign.medicine==1u){line(y++,"Antidote to Japori");line(y++,"10 bays reserved");++y;}
    if(g->campaign.artifact){line(y++,"Find Prof. Berger");line(y++,"on a hi-tech world");++y;}
    if(y==5u)line(y,"No open quests");
    line(17,"B: BACK");
}
