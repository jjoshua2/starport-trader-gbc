/* 20-column newspaper, one headline at a time. GPL-2.0-or-later. */
#pragma bank 12
#include <gbdk/console.h>
#include <stdio.h>
#include "news_ui.h"
#include "news_text.h"
#include <string.h>
static const char *const status_headlines[]={
    "", "War intensifies", "Plague spreads", "Severe drought",
    "Boredom strikes", "Cold weather", "Crop failures", "Labor shortages"
};
static const char *const prefixes[]={
    "Reports of:", "News of:", "New rumors of:", "Sources say:",
    "Notice:", "Evidence suggests:"
};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}
/* Wrap at whole words within the original 20-column text area. */
static void wrapped(uint8_t y,const char *s,uint8_t rows){
    while(*s && rows--){
        uint8_t len=0u,space=0u,i;
        while(len<20u && s[len]){if(s[len]==' ')space=len;len++;}
        if(s[len] && s[len]!=' ' && space)len=space;
        gotoxy(0,y++);
        for(i=0u;i<len;i++)printf("%c",s[i]);
        s+=len;while(*s==' ')s++;
    }
}
static void draw_masthead(const STGame *g){
    const char *name=mastheads[g->galaxy.systems[g->current].market.politics][g->current%3u];
    char buf[48];
    if(*name=='*' || *name=='+'){
        buf[0]=0;
        if(*name=='*')strcpy(buf,"The ");
        strcat(buf,st_system_names[g->current]);strcat(buf,name+1);
        wrapped(3u,buf,2u);
    }else wrapped(3u,name,2u);
}
void st_draw_news(const STGame *g,uint8_t index,uint8_t feedback) ST_GAME_BANKED {
    STNewsStory story;
    if(!g->news_paid){
        line(3,"PORT NEWSPAPER");
        line(6,"Buy today's edition?");
        gotoxy(0,8);printf("Price: %u cr",(unsigned)(g->difficulty+1u));
        line(10,"Free to reread until");
        line(11,"your next voyage.");
        if(feedback==ST_TRADE_NO_FUNDS)line(13,"Not enough credits");
        line(15,"A: BUY");line(17,"B: PORT REPORT");return;
    }
    draw_masthead(g);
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
        else {wrapped(9u,"Travelers Report Timespace Damage, Warp Problems!",5u);}
    }else if(story.kind==ST_NEWS_CAPTAIN){
        uint8_t captain=(uint8_t)(story.prefix%3u);
        line(9,captain==0u?"Captain Ahab":captain==1u?"Captain Conrad":"Captain Huie");
        line(10,story.prefix<3u?"attacked by villain!":"ship destroyed!");
    }else if(story.kind==ST_NEWS_EVENT){
        switch(story.prefix){
            case ST_PORT_WILD_ARREST:wrapped(9u,"Notorious Criminal Jonathan Wild Arrested!",5u);break;
            case ST_PORT_MEDICINE_DELIVERY:wrapped(9u,"Disease Antidotes Arrive! Health Officials Optimistic.",5u);break;
            case ST_PORT_JAPORI:wrapped(9u,"Editorial: We Must Help Japori!",5u);break;
            case ST_PORT_ARTIFACT:wrapped(9u,"Scientist Adds Alien Artifact to Museum Collection.",5u);break;
            case ST_PORT_JAREK:wrapped(9u,"Ambassador Jarek Returns from Crisis.",5u);break;
            case ST_PORT_WILD:wrapped(9u,"Rumors Suggest Known Criminal J. Wild May Come to Kravat!",5u);break;
            case ST_PORT_GEMULON_RESCUED:wrapped(9u,"Invasion Imminent! Plans in Place to Repel Hostile Invaders.",5u);break;
            case ST_PORT_GEMULON_FAILED:wrapped(9u,"Alien Invasion Devastates Planet!",5u);break;
            case ST_PORT_INVASION:wrapped(9u,"Editorial: Who Will Warn Gemulon?",5u);break;
            case ST_PORT_LITTER:wrapped(9u,"Police Trace Orbiting Space Litter to Commander.",5u);break;
        }
    }else if(story.kind==ST_NEWS_CANNED){
        wrapped(9u,canned_headlines[g->galaxy.systems[g->current].market.politics][story.prefix],5u);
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
