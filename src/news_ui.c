/* 20-column newspaper, one headline at a time. GPL-2.0-or-later. */
#pragma bank 12
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include "ui_colors.h"
#include "ui_font.h"
#include <stdio.h>
#include "news_ui.h"
#include "news_text.h"
#include "news_art.h"
#include <string.h>
static const char *const status_headlines[]={
    "", "War intensifies", "Plague spreads", "Severe drought",
    "Boredom strikes", "Cold weather", "Crop failures", "Labor shortages"
};
static const char *const prefixes[]={
    "Reports of:", "News of:", "New rumors of:", "Sources say:",
    "Notice:", "Evidence suggests:"
};
/* Track occupied headline rows; never place a decorative cut over text. */
static uint8_t article_end;
static uint8_t print_tile(char c,uint8_t heavy){
#ifdef ST_UI_FONT_PREVIEW
    if(heavy){
        if(c>='A' && c<='Z')return ST_UI_EMPHASIS_BASE+c-'A';
        if(c>='a' && c<='z')return ST_UI_EMPHASIS_BASE+26u+c-'a';
        if(c==':')return ST_UI_EMPHASIS_BASE+52u;
    }
#else
    (void)heavy;
#endif
    return (uint8_t)(c-' ');
}
static void news_span(uint8_t y,const char *s,uint8_t len,uint8_t heavy){
    uint8_t i;
#ifdef ST_NEWS_ROW_PREVIEW
    uint8_t tiles[20];
    for(i=0u;i<len;++i)tiles[i]=print_tile(s[i],heavy);
    VBK_REG=VBK_TILES;
    if(len)set_bkg_tiles(0u,y,len,1u,tiles);
#else
    VBK_REG=VBK_TILES;
    for(i=0u;i<len;++i)set_bkg_tile_xy(i,y,print_tile(s[i],heavy));
#endif
    if(heavy && y>=9u && y<=13u && len && y>article_end)article_end=y;
}
static void line(uint8_t y,const char *s){
    uint8_t len=0u;
    while(len<20u && s[len])++len;
    news_span(y,s,len,(uint8_t)(y>=9u && y<=13u));
}
/* Cream stock, near-black blue ink, and muted photo ink. Accent hue
 * belongs only to editorial artwork, not market or quest signals. */
#define NEWS_RULE_TILE 236u
#define NEWS_PAPER RGB(31,30,25)
#define NEWS_INK RGB(2,4,10)
static const palette_color_t masthead_ink[4]={NEWS_PAPER,RGB(24,23,19),RGB(13,14,17),NEWS_INK};
static const palette_color_t rule_ink[4]={NEWS_PAPER,RGB(25,23,18),RGB(12,14,19),NEWS_INK};
static const palette_color_t news_footer[4]={NEWS_INK,RGB(8,12,19),RGB(19,22,24),NEWS_PAPER};
static const uint8_t rule_tiles[4u*16u]={
    /* left cap, repeating fine double rule, right cap */
    0,0,0,0,0x18,0x18,0x3f,0x20,0x3f,0x20,0x18,0x18,0,0,0,0,
    0,0,0,0,0,0,0xff,0,0,0xff,0,0,0,0,0,0,
    0,0,0,0,0x18,0x18,0xfc,0x04,0xfc,0x04,0x18,0x18,0,0,0,0,
    /* fine printed hairline above the masthead and above game controls */
    0,0,0,0,0,0,0xff,0xff,0,0,0,0,0,0,0,0
};
static void paper_header(const STGame *g,uint8_t paid){
    uint8_t row=paid?6u:5u;
    st_ui_colors_begin(0u);
    set_bkg_palette(0u,1u,masthead_ink);
    set_bkg_palette(1u,1u,masthead_ink);
    set_bkg_palette(2u,1u,masthead_ink);
    set_bkg_palette(6u,1u,rule_ink);
    set_bkg_palette(7u,1u,news_footer);
    set_bkg_data(NEWS_RULE_TILE,4u,rule_tiles);
    gotoxy(3u,0u);printf("LOCAL EDITION");
    /* All 120 original system names occupy at most ten columns. */
    gotoxy(11u,1u);printf("Day %u",(unsigned)g->days);
    fill_bkg_rect(0u,2u,20u,1u,NEWS_RULE_TILE+3u);
    fill_bkg_rect_attributes(0u,2u,20u,1u,6u);
    /* A, B and the optional previous-page key all live in one neutral
     * game-control strip, never in the printed article or photo. */
    fill_bkg_rect(0u,14u,20u,1u,NEWS_RULE_TILE+3u);
    fill_bkg_rect_attributes(0u,14u,20u,1u,6u);
    fill_bkg_rect_attributes(0u,15u,20u,3u,7u);
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(4u,ST_UI_HEADING);
    set_bkg_tile_xy(0u,row,NEWS_RULE_TILE);
    fill_bkg_rect(1u,row,18u,1u,NEWS_RULE_TILE+1u);
    set_bkg_tile_xy(19u,row,NEWS_RULE_TILE+2u);
    fill_bkg_rect_attributes(0u,row,20u,1u,6u);
    VBK_REG=VBK_TILES;
}
/* Wrap at whole words within the original 20-column text area. */
static void wrapped(uint8_t y,const char *s,uint8_t rows){
    while(*s && rows--){
        uint8_t len=0u,space=0u;
        while(len<20u && s[len]){if(s[len]==' ')space=len;++len;}
        if(s[len] && s[len]!=' ' && space)len=space;
        news_span(y++,s,len,1u);
        s+=len;while(*s==' ')++s;
    }
}
/* Entry is exclusively from Port Report, which already loads the 53
 * medium glyphs in BG0 128..180. Newspaper navigation preserves them.
 * Do not re-upload 848 bytes for each headline. Non-preview builds use
 * the same centered original lettering with their ordinary font. */
static void masthead(const char *s){
    uint8_t y=3u;
    char chunk[21];
    while(*s && y<5u){
        uint8_t len=0u,space=0u,x;
        while(len<20u && s[len]){if(s[len]==' ')space=len;++len;}
        if(s[len] && s[len]!=' ' && space)len=space;
        memcpy(chunk,s,len);chunk[len]=0;
        x=(20u-len)/2u;
#ifdef ST_UI_FONT_PREVIEW
        st_ui_emphasize_text(x,y,chunk);
#else
        gotoxy(x,y);printf("%s",chunk);
#endif
        ++y;s+=len;while(*s==' ')++s;
    }
}
static void draw_masthead(const STGame *g){
    const char *name=mastheads[g->galaxy.systems[g->current].market.politics][g->current%3u];
    char buf[48];
    if(*name=='*' || *name=='+'){
        buf[0]=0;
        if(*name=='*')strcpy(buf,"The ");
        strcat(buf,st_system_names[g->current]);strcat(buf,name+1);
        masthead(buf);
    }else masthead(name);
}
/* Broad editorial subject only. No prefix, world, price, quantity,
 * coordinates or quest outcome reaches the cover. The owner explicitly
 * approved a broad visual hint; the paid text remains the useful report. */
static uint8_t news_topic(uint8_t kind){
    switch(kind){
        case ST_NEWS_MOON: case ST_NEWS_MONSTER: case ST_NEWS_DRAGONFLY:
        case ST_NEWS_SCARAB: case ST_NEWS_EXPERIMENT: case ST_NEWS_BOSS_WIN:return 1u;
        case 2u: case 3u: case 5u: case 6u:return 2u;
        case 1u: case 4u: case ST_NEWS_VILLAIN: case ST_NEWS_HERO:
        case ST_NEWS_CAPTAIN: case ST_NEWS_EVENT:return 3u;
        default:return 0u;
    }
}
/* Distinct cuts for up to four reports of each broad subject, shifted
 * deterministically by edition. No duplicate illustration within a paper:
 * after the fourth report of a subject, print text without another cut.
 * Bound the scan to the first sixteen story positions to keep late pages
 * inexpensive. Count earlier reports conservatively even if too long
 * for a picture. No mutable cache, SRAM, extra RNG or world disclosure. */
static void article_art(const STGame *g,uint8_t index,uint8_t topic){
    STNewsStory prior;
    uint8_t i,n=0u;
    if(index>=16u)return;
    for(i=0u;i<index;i++){
        if(st_news_story(g,i,&prior) && news_topic(prior.kind)==topic && ++n>=4u)return;
    }
    st_news_art((uint8_t)(4u+4u*topic+((g->days+g->current+n)&3u)),11u);
}
void st_draw_news(const STGame *g,uint8_t index,uint8_t feedback) ST_GAME_BANKED {
    STNewsStory story;
    char detail[ST_NEWS_DETAIL_BYTES];
    paper_header(g,g->news_paid);
    draw_masthead(g);
    article_end=8u;
    if(!g->news_paid){
        /* Fixed cover text; only the illustration hints at a broad subject.
         * Two stories in the same family always use the same cover cut. */
        news_span(6u,"THE GALAXY IN PRINT",19u,1u);
        gotoxy(0,7);printf("Price: %u cr",(unsigned)(g->difficulty+1u));
        st_news_art(st_news_story(g,0u,&story)?news_topic(story.kind):0u,8u);
        /* Ordinary body text here must not use paid headline weight. */
        news_span(11u,"Free to reread until",20u,0u);
        news_span(12u,"your next voyage.",17u,0u);
        if(feedback==ST_TRADE_NO_FUNDS){
            news_span(13u,"Not enough credits",18u,0u);st_ui_color_row(13u,ST_UI_DANGER);
        }
        line(15,"A: BUY");line(17,"B: PORT REPORT");return;
    }
    if(!st_news_story(g,index,&story)){
        line(9,"No major reports.");
        line(15,"A: CLOSE");line(17,"B: PORT REPORT");return;
    }
    gotoxy(0,5);printf("HEADLINE %u",(unsigned)index+1u);
    line(7,st_system_names[story.world]);
    st_ui_color_row(5u,ST_UI_INFO);
    st_ui_color_row(7u,ST_UI_INFO);
    if(st_news_detail_text(g,&story,detail)){
        wrapped(9u,detail,5u);
    }else if(story.kind==ST_NEWS_MOON){
        line(9,"Seller offers a moon");line(10,"near Utopia.");
    }else if(story.kind==ST_NEWS_TRIBBLE_BUYER){
        line(9,"Collector seeks");line(10,"to buy tribbles.");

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
        }
    }else if(story.kind==ST_NEWS_CANNED){
        wrapped(9u,canned_headlines[g->galaxy.systems[g->current].market.politics][story.prefix],5u);
    }else if(story.kind==ST_NEWS_QUIET){
        line(9,"No major reports.");
    }else{
        if(story.world!=g->current)line(9,prefixes[story.prefix]);
        line(10,status_headlines[story.kind]);
    }
    /* Short headlines get a small printed editorial cut in otherwise
     * unused space. Longer ones keep every text line; no new story facts. */
    if(article_end<=10u)article_art(g,index,news_topic(story.kind));
    if(index)line(16,"UP: PREVIOUS");
    line(15,st_news_story(g,(uint8_t)(index+1u),&story)?"A/DOWN: NEXT":"A: CLOSE");
    line(17,"B: PORT REPORT");
}
