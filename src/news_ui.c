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
#ifdef ST_NEWS_ROW_PREVIEW
#include "ui_text_row.h"
#endif
static const char *const status_headlines[]={
    "", "War intensifies", "Plague spreads", "Severe drought",
    "Boredom strikes", "Cold weather", "Crop failures", "Labor shortages"
};
static const char *const prefixes[]={
    "Reports of:", "News of:", "New rumors of:", "Sources say:",
    "Notice:", "Evidence suggests:"
};
#ifdef ST_NEWS_ROW_PREVIEW
/* Inline the glyph transform into the row encoder. The reference still
 * publishes each cell via the original function and VRAM writer. */
static inline uint8_t print_tile(char c,uint8_t heavy){
#else
static uint8_t print_tile(char c,uint8_t heavy){
#endif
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
}
#ifdef ST_NEWS_ROW_PREVIEW
/* All newspaper number labels are unsigned 16-bit or smaller.
 * Build the bounded native tile span directly, preserving exactly the
 * old printf glyphs and offsets, including day 65535 and headline 256.
 * No extra saved state, offscreen map writes or long division. */
static void news_number(uint8_t x,uint8_t y,const char *prefix,uint16_t value,const char *suffix){
    uint8_t row[20],len;
    len=st_text_append(row,0u,prefix);
    len=st_text_u16(row,len,value);
    len=st_text_append(row,len,suffix);
    VBK_REG=VBK_TILES;
    if(len && x+len<=20u)set_bkg_tiles(x,y,len,1u,row);
}
#endif
static void line(uint8_t y,const char *s){
    uint8_t len=0u;
    while(len<20u && s[len])++len;
    news_span(y,s,len,(uint8_t)(y>=7u && y<=11u));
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
static void paper_header(const STGame *g){
    st_ui_colors_begin(0u);
    set_bkg_palette(0u,1u,masthead_ink);
    set_bkg_palette(1u,1u,masthead_ink);
    set_bkg_palette(2u,1u,masthead_ink);
    set_bkg_palette(6u,1u,rule_ink);
    set_bkg_palette(7u,1u,news_footer);
    set_bkg_data(NEWS_RULE_TILE,4u,rule_tiles);
    /* All 120 original system names occupy at most ten columns. */
#ifdef ST_NEWS_ROW_PREVIEW
    {
        static const uint8_t edition_tiles[]={44,47,35,33,44,0,37,36,41,52,41,47,46};
        VBK_REG=VBK_TILES;
        set_bkg_tiles(3u,0u,13u,1u,edition_tiles);
    }
    news_number(11u,1u,"Day ",g->days,"");
#else
    gotoxy(3u,0u);printf("LOCAL EDITION");
    gotoxy(11u,1u);printf("Day %u",(unsigned)g->days);
#endif
    fill_bkg_rect(0u,2u,20u,1u,NEWS_RULE_TILE+3u);
    fill_bkg_rect_attributes(0u,2u,20u,1u,6u);
    /* A, B and the optional previous-page key all live in one neutral
     * game-control strip, never in the printed article or photo. */
    fill_bkg_rect(0u,15u,20u,1u,NEWS_RULE_TILE+3u);
    fill_bkg_rect_attributes(0u,15u,20u,1u,6u);
    fill_bkg_rect_attributes(0u,16u,20u,2u,7u);
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(4u,ST_UI_HEADING);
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
void st_draw_news(const STGame *g,uint8_t index,uint8_t feedback) ST_GAME_BANKED {
    STNewsStory story;
    char detail[ST_NEWS_DETAIL_BYTES];
    paper_header(g);
    draw_masthead(g);
    if(!g->news_paid){
        /* Fixed promotional text and a headline-specific editorial
         * illustration. Actual story wording and world remain paid. */
        news_span(6u,"THE GALAXY IN PRINT",19u,1u);
#ifdef ST_NEWS_ROW_PREVIEW
        news_number(0u,7u,"Price: ",(uint16_t)(g->difficulty+1u)," cr");
#else
        gotoxy(0,7);printf("Price: %u cr",(unsigned)(g->difficulty+1u));
#endif
        if(!st_news_story(g,0u,&story)){story.kind=ST_NEWS_QUIET;story.prefix=0u;story.world=g->current;}
        st_news_art(g,&story,1u,8u);
        /* Ordinary body text here must not use paid headline weight. */
        news_span(11u,"Free to reread until",20u,0u);
        news_span(12u,"your next voyage.",17u,0u);
        if(feedback==ST_TRADE_NO_FUNDS){
            news_span(13u,"Not enough credits",18u,0u);st_ui_color_row(13u,ST_UI_DANGER);
        }
        news_span(17u,"A: Buy     B: Cancel",20u,0u);return;
    }
    if(!st_news_story(g,index,&story)){
        story.kind=ST_NEWS_QUIET;story.prefix=0u;story.world=g->current;
    }
#ifdef ST_NEWS_ROW_PREVIEW
    news_number(0u,5u,"HEADLINE ",(uint16_t)index+1u,"");
#else
    gotoxy(0,5);printf("HEADLINE %u",(unsigned)index+1u);
#endif
    news_span(6u,st_system_names[story.world],(uint8_t)strlen(st_system_names[story.world]),0u);
    st_ui_color_row(5u,ST_UI_INFO);
    st_ui_color_row(6u,ST_UI_INFO);
    if(st_news_detail_text(g,&story,detail)){
        wrapped(7u,detail,5u);
    }else if(story.kind==ST_NEWS_MOON){
        line(7,"Seller offers a moon");line(8,"near Utopia.");
    }else if(story.kind==ST_NEWS_TRIBBLE_BUYER){
        line(7,"Collector seeks");line(8,"to buy tribbles.");

    }else if(story.kind==ST_NEWS_MONSTER){
        line(7,"Space monster");line(8,"threatens Acamar!");
    }else if(story.kind==ST_NEWS_DRAGONFLY){
        switch(story.prefix){
            case 0u:line(7,"Experimental craft");line(8,"stolen!");break;
            case 1u:line(7,"Investigators spot");line(8,"strange craft.");break;
            case 2u:line(7,"Odd craft sighted");line(8,"in Melina orbit.");break;
            case 3u:line(7,"Strange ship seen");line(8,"in Regulas orbit.");break;
            default:line(7,"Unidentified ship:");line(8,"threat to Zalkon?");break;
        }
    }else if(story.kind==ST_NEWS_BOSS_WIN){
        line(7,story.prefix?"Stolen ship down!":"Hero slays monster!");
        line(8,story.prefix?"Dragonfly destroyed.":"Parade planned.");
    }else if(story.kind==ST_NEWS_SCARAB){
        if(!story.prefix){line(7,"Security scandal:");line(8,"test craft stolen!");}
        else if(story.prefix==1u){line(7,"Wormhole travelers");line(8,"harassed by craft!");}
        else {line(7,"Stolen craft down!");line(8,"Traffic delayed.");}
    }else if(story.kind==ST_NEWS_EXPERIMENT){
        if(!story.prefix){line(7,"Scientists cancel");line(8,"high-profile test!");}
        else if(story.prefix==1u){line(7,"Huge explosion at");line(8,"research facility!");}
        else if(story.prefix==2u){line(7,"Ship materializes");line(8,"in orbit!");}
        else {wrapped(7u,"Travelers Report Timespace Damage, Warp Problems!",5u);}

    }else if(story.kind==ST_NEWS_EVENT){
        switch(story.prefix){
            case ST_PORT_WILD_ARREST:wrapped(7u,"Notorious Criminal Jonathan Wild Arrested!",5u);break;
            case ST_PORT_MEDICINE_DELIVERY:wrapped(7u,"Disease Antidotes Arrive! Health Officials Optimistic.",5u);break;
            case ST_PORT_JAPORI:wrapped(7u,"Editorial: We Must Help Japori!",5u);break;
            case ST_PORT_ARTIFACT:wrapped(7u,"Scientist Adds Alien Artifact to Museum Collection.",5u);break;
            case ST_PORT_JAREK:wrapped(7u,"Ambassador Jarek Returns from Crisis.",5u);break;
            case ST_PORT_WILD:wrapped(7u,"Rumors Suggest Known Criminal J. Wild May Come to Kravat!",5u);break;
            case ST_PORT_GEMULON_RESCUED:wrapped(7u,"Invasion Imminent! Plans in Place to Repel Hostile Invaders.",5u);break;
            case ST_PORT_GEMULON_FAILED:wrapped(7u,"Alien Invasion Devastates Planet!",5u);break;
            case ST_PORT_INVASION:wrapped(7u,"Editorial: Who Will Warn Gemulon?",5u);break;
        }
    }else if(story.kind==ST_NEWS_CANNED){
        wrapped(7u,canned_headlines[g->galaxy.systems[g->current].market.politics][story.prefix],5u);
    }else if(story.kind==ST_NEWS_QUIET){
        line(7,"No major reports.");
    }else{
        if(story.world!=g->current)line(7,prefixes[story.prefix]);
        line(8,status_headlines[story.kind]);
    }
    /* All five original headline rows are reserved above the photo.
     * Every article gets a dedicated interior cut, including long ones. */
    st_news_art(g,&story,0u,12u);
    if(index)news_span(16u,"Up/Down: Browse",15u,0u);
    if(st_news_story(g,(uint8_t)(index+1u),&story)){
        if(!index)news_span(16u,"Down: Next",10u,0u);
        news_span(17u,"A: Next      B: Back",20u,0u);
    }else news_span(17u,"A: Close     B: Back",20u,0u);
}
