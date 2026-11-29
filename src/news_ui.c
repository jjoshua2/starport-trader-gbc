/* 20-column newspaper, one headline at a time. GPL-2.0-or-later. */
#pragma bank 12
#include <gbdk/console.h>
#include <stdio.h>
#include "news_ui.h"
static const char *const status_headlines[]={
    "", "War intensifies", "Plague spreads", "Severe drought",
    "Boredom strikes", "Cold weather", "Crop failures", "Labor shortages"
};
static const char *const prefixes[]={
    "Reports of:", "News of:", "New rumors of:", "Sources say:",
    "Notice:", "Evidence suggests:"
};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}
void st_draw_news(const STGame *g,uint8_t index,uint8_t feedback) ST_GAME_BANKED {
    STNewsStory story;
    line(3,"PORT NEWSPAPER");
    if(!g->news_paid){
        line(6,"Buy today's edition?");
        gotoxy(0,8);printf("Price: %u cr",(unsigned)(g->difficulty+1u));
        line(10,"Free to reread until");
        line(11,"your next voyage.");
        if(feedback==ST_TRADE_NO_FUNDS)line(13,"Not enough credits");
        line(15,"A: BUY");line(17,"B: PORT REPORT");return;
    }
    if(!st_news_story(g,index,&story))return;
    gotoxy(0,5);printf("HEADLINE %u",(unsigned)index+1u);
    line(7,st_system_names[story.world]);
    if(story.kind==ST_NEWS_MOON){
        line(9,"Seller offers a moon");line(10,"near Utopia.");
    }else if(story.kind==ST_NEWS_TRIBBLE_BUYER){
        line(9,"Collector seeks");line(10,"to buy tribbles.");
    }else if(story.kind==ST_NEWS_VILLAIN){
        line(9,"Police warning:");line(10,"Notorious commander");
        line(11,"docks at this port.");
    }else if(story.kind==ST_NEWS_HERO){
        line(9,"Locals welcome");line(10,"visiting hero!");
    }else if(story.kind==ST_NEWS_MONSTER){
        line(9,"Space monster");line(10,"threatens Acamar!");
    }else if(story.kind==ST_NEWS_DRAGONFLY){
        switch(story.prefix){
            case 0u:line(9,"Experimental craft");line(10,"stolen!");break;
            case 1u:line(9,"Investigators spot");line(10,"strange craft.");break;
            case 2u:line(9,"Odd craft sighted");line(10,"in Melina orbit.");break;
            case 3u:line(9,"Strange ship seen");line(10,"in Regulas orbit.");break;
            default:line(9,"Unidentified ship:");line(10,"threat to Zalkon?");break;
        }
    }else if(story.kind==ST_NEWS_BOSS_WIN){
        line(9,story.prefix?"Stolen ship down!":"Hero slays monster!");
        line(10,story.prefix?"Dragonfly destroyed.":"Parade planned.");
    }else if(story.kind==ST_NEWS_SCARAB){
        if(!story.prefix){line(9,"Security scandal:");line(10,"test craft stolen!");}
        else if(story.prefix==1u){line(9,"Wormhole travelers");line(10,"harassed by craft!");}
        else {line(9,"Stolen craft down!");line(10,"Traffic delayed.");}
    }else if(story.kind==ST_NEWS_EXPERIMENT){
        if(!story.prefix){line(9,"Scientists cancel");line(10,"high-profile test!");}
        else if(story.prefix==1u){line(9,"Huge explosion at");line(10,"research facility!");}
        else if(story.prefix==2u){line(9,"Ship materializes");line(10,"in orbit!");}
        else {line(9,"Space-time rip");line(10,"redirects a vessel.");}
    }else if(story.kind==ST_NEWS_CAPTAIN){
        uint8_t captain=(uint8_t)(story.prefix%3u);
        line(9,captain==0u?"Captain Ahab":captain==1u?"Captain Conrad":"Captain Huie");
        line(10,story.prefix<3u?"attacked by villain!":"ship destroyed!");
    }else if(story.kind==ST_NEWS_QUIET){
        line(9,"No major reports.");
    }else{
        if(story.world!=g->current)line(9,prefixes[story.prefix]);
        line(10,status_headlines[story.kind]);
    }
    if(index)line(14,"UP: PREVIOUS");
    if(st_news_story(g,(uint8_t)(index+1u),&story))line(15,"DOWN: NEXT");
    line(17,"B: PORT REPORT");
}
