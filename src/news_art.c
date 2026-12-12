/* Original native newspaper illustrations; bank-1 tiles 0..29 only.
 * Screen-local assets; ordinary console glyphs in bank 0 are untouched.
 * GPL-2.0-or-later. */
#pragma bank 22 /* Keep art/controller out of main renderer bank 31. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news_art.h"
#include "news_picture.h"
#ifdef ST_NEWS_FULL_ART
#include "news_catalog_index.h"
#endif
#include "cinematic.h"
#include "audio.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif
static const palette_color_t photo_ink[4][4]={
    {RGB(31,30,25),RGB(14,22,25),RGB(24,19,11),RGB(2,4,10)},
    {RGB(31,30,25),RGB(10,16,25),RGB(18,24,28),RGB(2,4,10)},
    {RGB(31,30,25),RGB(16,22,25),RGB(15,23,12),RGB(2,4,10)},
    {RGB(31,30,25),RGB(15,20,24),RGB(24,17,13),RGB(2,4,10)}
};
#ifdef ST_NEWS_FULL_ART
/* Each image is 30 native patterns. Direct banked entry points keep all
 * ROM pointers in their owning bank; no global bank state or WRAM photo. */
static void upload_picture(uint16_t picture){
    uint8_t bank=0u;
    while(picture>=30u){picture-=30u;++bank;}
    switch(bank){
        case 0u:st_news_catalog_0((uint8_t)picture);break;
        case 1u:st_news_catalog_1((uint8_t)picture);break;
        case 2u:st_news_catalog_2((uint8_t)picture);break;
        case 3u:st_news_catalog_3((uint8_t)picture);break;
        case 4u:st_news_catalog_4((uint8_t)picture);break;
        case 5u:st_news_catalog_5((uint8_t)picture);break;
        case 6u:st_news_catalog_6((uint8_t)picture);break;
        case 7u:st_news_catalog_7((uint8_t)picture);break;
        case 8u:st_news_catalog_8((uint8_t)picture);break;
        case 9u:st_news_catalog_9((uint8_t)picture);break;
        case 10u:st_news_catalog_10((uint8_t)picture);break;
    }
}
/* A small planet inset gives repeated wire-service templates a different
 * world-specific editorial photograph. Never publish this inset on the
 * unpaid cover. Seven visible surface features distinguish 120 worlds.
 * This uses no hidden planet property, RNG or gameplay change. */
static void remote_planet(uint8_t world){
    static const uint8_t disc[8]={0x18u,0x3cu,0x7eu,0x7eu,0x7eu,0x7eu,0x3cu,0x18u};
    uint8_t tile[16],i;
    for(i=0u;i<8u;++i){
        uint8_t land=(uint8_t)((world & (1u<<(i%7u)))?0x24u:0x18u);
        tile[2u*i]=disc[i] & (uint8_t)~land;
        tile[2u*i+1u]=disc[i];
    }
    set_bkg_data(14u,1u,tile);
}
#endif
void st_news_art(const STGame *g,const STNewsStory *story,uint8_t cover,uint8_t row) ST_GAME_BANKED {
    uint8_t i,tiles[30],id=st_news_picture_id(story->kind,story->prefix,
        g->galaxy.systems[g->current].market.politics,story->world==g->current);
    if(row>13u)return;
    for(i=0;i<30u;++i)tiles[i]=i;
#ifdef ST_NEWS_FULL_ART
    set_bkg_palette(3u,1u,photo_ink[news_catalog_inks[id]]);
    VBK_REG=VBK_ATTRIBUTES;
    upload_picture((uint16_t)id*2u+(cover?0u:1u));
    if(!cover && story->world!=g->current)remote_planet(story->world);
#else
    /* Explicit smaller diagnostic cartridges retain the compact art
     * library. Full 128/256-bank ROMs always use the complete catalog. */
    {
        uint8_t topic=(id>=49u && id<74u)?1u:id<49u?2u:id>=74u?3u:0u;
        uint8_t kind=cover?topic:(uint8_t)(4u+4u*topic+(id&3u));
        set_bkg_palette(3u,1u,photo_ink[topic]);
        VBK_REG=VBK_ATTRIBUTES;
        st_news_compact_upload(kind);
    }
#endif
    VBK_REG=VBK_TILES;
    set_bkg_tiles(5u,row,10u,3u,tiles);
    fill_bkg_rect_attributes(5u,row,10u,3u,11u);
    VBK_REG=VBK_TILES;
}
/* Four-color triangular corner of a turning paper. Three expanding
 * diagonal stages, each held one VBlank. No persistent buffer, no
 * display blanking, no animation for reduced motion or D-pad browsing. */
static const palette_color_t fold_ink[4]={
    RGB(31,30,25),RGB(24,23,19),RGB(12,14,19),RGB(2,4,10)
};
static const uint8_t fold[3u*16u]={
    1,1,3,3,7,5,15,9,31,17,63,33,127,65,255,129,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0
};
void st_news_turn(void) ST_GAME_BANKED {
    uint8_t stage,i,j;
    if(st_cinematic_reduced_motion())return;
    set_bkg_palette(6u,1u,fold_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(32u,3u,fold);
    VBK_REG=VBK_TILES;
    for(stage=1u;stage<=3u;++stage){
        wait_vbl_done();
        for(i=0u;i<stage;++i)for(j=0u;j<stage-i;++j){
            uint8_t x=19u-j,y=14u-i;
            set_bkg_tile_xy(x,y,(uint8_t)(i+j==stage-1u?32u:33u));
            fill_bkg_rect_attributes(x,y,1u,1u,14u);
        }
        VBK_REG=VBK_TILES;
        st_audio_tick();
    }
    wait_vbl_done();
    st_audio_tick();
}

/* Dedicated newspaper controller, extracted unchanged from bank 5.
 * B takes precedence even if A is pressed simultaneously. Up/Down never
 * reveal an unpaid article; only a successful purchase marks the career
 * dirty in the caller. Reaching the last paid story and pressing A closes
 * the newspaper. No new saved fields, RNG, charge, or animation waits. */
uint8_t st_news_input(STGame *g,uint8_t key,uint8_t *index,uint8_t *feedback) ST_GAME_BANKED {
    if(key & J_B)return ST_NEWS_INPUT_EXIT;
    if(!g->news_paid){
        if(key & J_A){
#ifdef ST_ACHIEVEMENT_REVIEW
            *feedback=st_ach_live_news(g);
#else
            *feedback=st_news_buy(g);
#endif
            return *feedback==ST_TRADE_OK?ST_NEWS_INPUT_BOUGHT:ST_NEWS_INPUT_REFUSED;
        }
        return ST_NEWS_INPUT_STAY;
    }
    {
        STNewsStory story;
        if((key & J_UP) && *index)--*index;
        else if((key & (J_DOWN|J_A)) && st_news_story(g,(uint8_t)(*index+1u),&story)){
            ++*index;
            if(key & J_A)return ST_NEWS_INPUT_TURN;
        }else if(key & J_A)return ST_NEWS_INPUT_EXIT;
    }
    return ST_NEWS_INPUT_STAY;
}
