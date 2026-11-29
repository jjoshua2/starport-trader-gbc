/* 20-column newspaper, one headline at a time. GPL-2.0-or-later. */
#pragma bank 11
#include <gbdk/console.h>
#include <stdio.h>
#include "news_ui.h"
#include "campaign.h"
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
        line(9,"Monster threatens");line(10,"ships near Acamar.");
    }else if(story.kind==ST_NEWS_DRAGONFLY){
        line(9,"Stolen Dragonfly");
        line(10,story.prefix==ST_EVENT_DRAGONFLY_OFFER ? "headed for Baratas" :
                 story.prefix==ST_EVENT_DRAGONFLY_BARATAS ? "seen near Melina" :
                 story.prefix==ST_EVENT_DRAGONFLY_MELINA ? "seen near Regulas" : "seen near Zalkon");
    }else if(story.kind==ST_NEWS_BOSS_WIN){
        line(9,story.prefix==ST_EVENT_MONSTER_REWARD ? "Monster defeated!" : "Dragonfly destroyed!");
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
