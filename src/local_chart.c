/* Original-inspired short-range chart at two or three pixels per parsec.
 * Independent native raster, no path solver, no save writes.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 21 /* Reserve bank 19 for native berth hull assets (#293). */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "local_chart.h"
#include "map_projection.h"
#include "ui_colors.h"
#include "local_chart_font_data.h"
#include "local_chart_raster.h"
#include "local_chart_markers.h"
#include "local_chart_cache.h"
#include "local_chart_prepare.h"
#ifdef ST_LOCAL_PACKED_CACHE
#include "local_chart_pack.h"
#endif

#define COLS 18u
#define ROWS 13u
#define WIDTH ST_LOCAL_WIDTH
#define HEIGHT ST_LOCAL_HEIGHT
#define CX 72
#define CY 52
#define CHART_X ST_LOCAL_X
#define CHART_Y ST_LOCAL_Y
#define CURSOR ST_LOCAL_CURSOR
#define BLANK_TILE (COLS*ROWS)
#define RAIL_TILE (BLANK_TILE+1u)
#define FOOTER_ROW (2u+ROWS)
#define LABEL_MAX 16u
#define LABEL_HEIGHT 7u
/* Opt-in experiment: the production console already owns the same
 * canonical 95 thin glyphs in bank 0, tile IDs 0..94. Do not duplicate
 * them in a page-local font. This is not enabled on legacy profiles. */
#if defined(ST_LOCAL_RESIDENT_FONT_PREVIEW) && defined(ST_UI_FONT_PREVIEW)
#define ST_LOCAL_RESIDENT_FONT
#define LOCAL_THIN_BASE 0u
#else
#define LOCAL_THIN_BASE 96u
#endif
#define LOCAL_HEADING_BASE 191u
/* The resident font shares the canonical char-minus-32 tile IDs with
 * the already-tested bounded trade/finance numeric row formatter.
 * Keep the individual-packet and nonresident diagnostics unchanged. */
#if defined(ST_LOCAL_RESIDENT_FONT) && !defined(ST_LOCAL_PACKET_REFERENCE) && !defined(ST_LOCAL_HUD_FORMAT_REFERENCE)
#define ST_LOCAL_DIRECT_HUD
#include "ui_text_row.h"
#endif
/* Bank 1 owns the chart raster. Other pages retain their normal fonts. */
/* BG bank 1: sparse 234-tile raster, shared blank and rail.
 * Separate bounded OBJ technology overlays; no persistent scratch. */
typedef STLocalPoint Point;
typedef STLocalLabel Label;
typedef STLocalStrip Strip;
#define POINT_QUEST 4u
#define POINT_TRACKED 8u
#define POINT_HOME 16u
static const palette_color_t text_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t plot_ink[4]={
    RGB(1,4,9),RGB(13,17,23),RGB(10,29,31),RGB(31,26,9)
};
#ifdef ST_LOCAL_PACKED_CACHE
/* Four consecutive static patterns in chart-owned BG1 slots 234..237. */
static const uint8_t fixed_tiles[64]={
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,
    255,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,0
};
#else
static const uint8_t blank_tile[16]={0};
static const uint8_t rail_tile[16]={1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
#endif
/* Capacity-based zoom remains stable through refueling. A 14pc tank
 * fits a 42px radius plus cursor; longer tanks use two pixels/parsec. */
static uint8_t local_scale(const STGame *g){
    return st_game_fuel_tanks(g)<=14u?3u:2u;
}
static uint8_t track_valid(const STGame *g,uint8_t tracked){
    uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds),i;
    for(i=0u;i<n;i++)if(worlds[i]==tracked)return 1u;
    return 0u;
}
static int16_t scaled_delta(int16_t d,uint8_t scale){
    return d+d+(scale==3u?d:0);
}
static int16_t local_x(const STSystem *home,const STSystem *w,uint8_t scale){
    return CX+scaled_delta((int16_t)w->x-home->x,scale);
}
static int16_t local_y(const STSystem *home,const STSystem *w,uint8_t scale){
    return CY+scaled_delta((int16_t)w->y-home->y,scale);
}
/* Upload only occupied tiles, in adjacent runs. Every empty cell maps
 * to the same known zero tile, never a stale pattern from another page. */
#ifdef ST_LOCAL_PACKED_CACHE
static void publish_strip(Strip *strip,uint8_t row,uint8_t *next){
    uint8_t n=st_local_pack_tiles(strip->pixels,strip->used,COLS,row,*next);
    if(n){
        st_local_cache_copy(strip->pixels,(uint16_t)*next<<4u,(uint16_t)n<<4u,0u);
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_data(*next,n,strip->pixels);
        *next+=n;
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u+row,COLS,1u,strip->used);
    st_local_cache_copy(strip->used,ST_LOCAL_CACHE_TILE_BYTES+(uint16_t)row*COLS,COLS,0u);
}
#else
static void publish_strip(Strip *strip,uint8_t row){
    uint8_t i=0u,start,base=(uint8_t)(row*COLS);
    VBK_REG=VBK_ATTRIBUTES;
    while(i<COLS){
        if(!strip->used[i]){strip->used[i++]=BLANK_TILE;continue;}
        start=i;
        do{strip->used[i]=(uint8_t)(base+i);++i;}
        while(i<COLS && strip->used[i]);
#ifdef ST_LOCAL_CACHE_ENABLED
        st_local_cache_copy(strip->pixels+((uint16_t)start<<4u),
            (uint16_t)(base+start)<<4u,(uint16_t)(i-start)<<4u,0u);
#endif
        set_bkg_data((uint8_t)(base+start),(uint8_t)(i-start),strip->pixels+((uint16_t)start<<4u));
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u+row,COLS,1u,strip->used);
#ifdef ST_LOCAL_CACHE_ENABLED
    st_local_cache_copy(strip->used,ST_LOCAL_CACHE_TILE_BYTES+base,COLS,0u);
#endif
#ifdef ST_LOCAL_CHART_REFERENCE
    fill_bkg_rect_attributes(1u,2u+row,COLS,1u,0x0eu);
#endif
}
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
/* Restore exactly the occupied runs and tile IDs published on a miss.
 * Unused tile patterns remain untouched, as in the ordinary renderer. */
static void restore_strip(Strip *strip,uint8_t row){
    uint8_t i=0u,start,base=(uint8_t)(row*COLS);
    st_local_cache_copy(strip->used,ST_LOCAL_CACHE_TILE_BYTES+base,COLS,1u);
    VBK_REG=VBK_ATTRIBUTES;
    while(i<COLS){
#ifdef ST_LOCAL_PACKED_CACHE
        if(strip->used[i]>=BLANK_TILE){++i;continue;}
        start=i;
        do{++i;}while(i<COLS && strip->used[i]<BLANK_TILE);
        st_local_cache_copy(strip->pixels,(uint16_t)strip->used[start]<<4u,
            (uint16_t)(i-start)<<4u,1u);
        set_bkg_data(strip->used[start],(uint8_t)(i-start),strip->pixels);
#else
        if(strip->used[i]==BLANK_TILE){++i;continue;}
        start=i;
        do{++i;}while(i<COLS && strip->used[i]!=BLANK_TILE);
        st_local_cache_copy(strip->pixels+((uint16_t)start<<4u),
            (uint16_t)(base+start)<<4u,(uint16_t)(i-start)<<4u,1u);
        set_bkg_data((uint8_t)(base+start),(uint8_t)(i-start),strip->pixels+((uint16_t)start<<4u));
#endif
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u+row,COLS,1u,strip->used);
}
#endif
/* Encode the same glyph IDs into caller-owned tile rows, retaining
 * tile zero for unwritten cells (not the custom space glyph). */
static uint8_t local_text_tiles(uint8_t *tiles,uint8_t x,const char *value,uint8_t heading){
    uint8_t n=x;
    while(*value && n<20u){
        uint8_t ch=(uint8_t)*value++;
        if(ch<' ' || ch>126u)ch='?';
        tiles[n++]=heading && ch>='A' && ch<='Z'?
            LOCAL_HEADING_BASE+ch-'A':LOCAL_THIN_BASE+ch-' ';
    }
    return n-x;
}
#ifdef ST_LOCAL_PACKET_REFERENCE
static void local_text(uint8_t x,uint8_t row,const char *value,uint8_t heading){
    uint8_t tiles[20],n=local_text_tiles(tiles,x,value,heading);
    VBK_REG=VBK_TILES;
    if(n)set_bkg_tiles(x,row,n,1u,tiles+x);
}
#endif
/* The canonical thin digit glyphs use both bitplanes. Copy the exact
 * shapes into single-plane low/high digits so the key matches the
 * technology marker hues without allocating another sprite. */
static void local_tech_legend(uint8_t known
#ifndef ST_LOCAL_PACKET_REFERENCE
    ,uint8_t *row
#endif
){
    uint8_t digits[8u*16u],i,j;
#ifdef ST_LOCAL_PACKET_REFERENCE
    uint8_t ids[8];
#endif
    const uint8_t *src=st_local_thin_tiles+('0'-' ')*16u;
    for(i=0u;i<8u;i++){
#ifdef ST_LOCAL_PACKET_REFERENCE
        ids[i]=ST_LOCAL_TECH_DIGITS+i;
#else
        row[5u+i]=ST_LOCAL_TECH_DIGITS+i;
#endif
        for(j=0u;j<8u;j++,src+=2u){
            uint8_t index=(uint8_t)(i*16u+j*2u);
            digits[index]=(i&1u)?0u:src[0];
            digits[index+1u]=(i&1u)?src[1]:0u;
        }
    }
    VBK_REG=VBK_TILES;
    set_bkg_data(ST_LOCAL_TECH_DIGITS,8u,digits);
#ifdef ST_LOCAL_PACKET_REFERENCE
    local_text(0u,1u,"Tech",0u);
    set_bkg_tiles(5u,1u,8u,1u,ids);
    local_text(14u,1u,known?"*Quest":"+ Warp",0u);
#else
    local_text_tiles(row,0u,"Tech",0u);
    local_text_tiles(row,14u,known?"*Quest":"+ Warp",0u);
#endif
    st_local_tech_key();
    if(known)fill_bkg_rect_attributes(14u,1u,6u,1u,ST_UI_CAUTION);
    VBK_REG=VBK_TILES;
}
void st_hide_local_chart(void) ST_GAME_BANKED {
    uint8_t i;
    HIDE_SPRITES;
    for(i=0u;i<40u;i++)hide_sprite(i);
}
void st_move_local_target(const STGame *g,uint8_t selected) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    uint8_t valid=st_map_is_reachable(g,selected),scale=local_scale(g);
    int16_t x,y;
#ifndef ST_LOCAL_DIRECT_HUD
    char buf[22];
#endif
#ifndef ST_LOCAL_PACKET_REFERENCE
    uint8_t rows[3u*20u];
#endif
    hide_sprite(CURSOR);
#ifndef ST_LOCAL_PACKET_REFERENCE
    memset(rows,0,sizeof(rows));
#define FOOT_TEXT(x,y,v) local_text_tiles(rows+(uint8_t)((y)-FOOTER_ROW)*20u,x,v,0u)
#else
#define FOOT_TEXT(x,y,v) local_text(x,y,v,0u)
    fill_bkg_rect(0u,FOOTER_ROW,20u,3u,0u);
#endif
    if(valid){
        const STSystem *dest=&g->galaxy.systems[selected];
        uint8_t quest=track_valid(g,selected);
#ifdef ST_LOCAL_DIRECT_HUD
        uint8_t pos;
        st_text_append(rows,st_text_append(rows,0u,quest?"*":""),st_system_names[selected]);
#else
        sprintf(buf,"%s%s",quest?"*":"",st_system_names[selected]);
        FOOT_TEXT(0u,FOOTER_ROW,buf);
#endif
        set_sprite_tile(CURSOR,quest?ST_LOCAL_QUEST_CURSOR_TILE:ST_LOCAL_CURSOR_TILE);
        x=local_x(home,dest,scale);y=local_y(home,dest,scale);
        if(x>=4 && x<WIDTH-4 && y>=4 && y<HEIGHT-4)
            move_sprite(CURSOR,(uint8_t)(CHART_X+x+4),(uint8_t)(CHART_Y+y+12));
#ifdef ST_LOCAL_DIRECT_HUD
        if(st_is_wormhole_route(&g->galaxy,g->current,selected)){
            pos=st_text_append(rows,11u,"WH ");
            pos=st_text_u16(rows,pos,(uint16_t)(25u*st_game_fuel_cost(g)));
            st_text_append(rows,pos,"cr");
        }else{
            uint8_t cost=st_travel_distance(home,dest);
            pos=st_text_u16(rows,11u,cost);
            pos=st_text_append(rows,pos,"pc ");
            pos=st_text_u16(rows,pos,(uint16_t)(g->fuel-cost));
            st_text_append(rows,pos,"L");
        }
        pos=st_text_u16(rows+20u,st_text_append(rows+20u,0u,"T"),dest->market.tech);
        st_text_append(rows+20u,st_text_append(rows+20u,pos," "),st_politics[dest->market.politics].name);
#else
        if(st_is_wormhole_route(&g->galaxy,g->current,selected))
            sprintf(buf,"WH %ucr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t cost=st_travel_distance(home,dest);
            sprintf(buf,"%upc %uL",(unsigned)cost,(unsigned)(g->fuel-cost));
        }
        FOOT_TEXT(11u,FOOTER_ROW,buf);
        /* Original public chart metadata, not resource/status/stock.
         * The longest canonical government name fits in 19 cells. */
        sprintf(buf,"T%u %s",(unsigned)dest->market.tech,st_politics[dest->market.politics].name);
        FOOT_TEXT(0u,16u,buf);
#endif
        FOOT_TEXT(0u,17u,"U/D Pick A:Go B:Port");
    }else{
        FOOT_TEXT(0u,FOOTER_ROW,"NO ROUTES IN RANGE");
        FOOT_TEXT(0u,17u,"B: PORT");
    }
#ifndef ST_LOCAL_PACKET_REFERENCE
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,FOOTER_ROW,20u,3u,rows);
#endif
#undef FOOT_TEXT
    st_ui_color_row(FOOTER_ROW,valid?ST_UI_HEADING:ST_UI_INFO);
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_color_row(17u,ST_UI_INFO);
}
/* Font patterns are installed by the chart, not assumed resident:
 * other pages may reuse BG0 VRAM. The data-only object precedes this
 * renderer in bank 21. Never round a misaligned source address down.
 * The CGB signed tile window wraps from 0x97ff to 0x8800 at tile 128.
 * Coalesce the adjacent thin tail and medium capitals when their
 * actual linked ROM addresses permit it. Keep the three-part and
 * CPU fallbacks, with a stricter VBlank guard for the longer transfer. */
#if !defined(ST_LOCAL_FONT_DMA_REFERENCE) && !defined(ST_LOCAL_RESIDENT_FONT)
/* The hookable routine performs only the actual GDMA start; all
 * register setup and the final LY guard precede this call. */
void st_local_font_dma_transfer(uint8_t count){
    HDMA5_REG=count-1u;
}
#ifndef ST_LOCAL_FONT_COALESCE_REFERENCE
/* The 89-block tail occupies about 6.25 scanlines at normal speed.
 * Wait with IRQs enabled until the last visible line, not the end
 * of an arbitrarily long VBlank callback. Never remap the live stack. */
static uint8_t font_dma_wait_long(void){
    uint8_t line=LY_REG;
    if(line>=143u && line<=145u)return 1u;
    while(line>=146u){
        if(!(LCDC_REG&0x80u))return 0u;
        line=LY_REG;
    }
    while(line<143u){
        if(!(LCDC_REG&0x80u))return 0u;
        line=LY_REG;
    }
    return line<=145u;
}
#endif
static uint8_t font_dma_part(const uint8_t *src,uint8_t tile,uint8_t count){
    uint16_t a=(uint16_t)src,dest;
    uint8_t line,done=0u,attempt;
    if((a&15u) || a<0x4000u || a>0x8000u-(uint16_t)count*16u)return 0u;
    if(LCDC_REG&0x10u)dest=0x8000u+(uint16_t)tile*16u;
    else dest=(tile<128u?0x9000u:0x8800u)+(uint16_t)(tile&127u)*16u;
    for(attempt=0u;attempt<2u && !done;attempt++){
#ifndef ST_LOCAL_FONT_COALESCE_REFERENCE
        if(count>64u){
            if(!font_dma_wait_long())continue;
        }else
#endif
        {
            line=LY_REG;
            if(attempt || line<144u || line>147u)wait_vbl_done();
        }
        disable_interrupts();
        if((LCDC_REG&0x80u) && (HDMA5_REG&0x80u)){
            VBK_REG=VBK_TILES;
            HDMA1_REG=(uint8_t)(a>>8u);
            HDMA2_REG=(uint8_t)a;
            HDMA3_REG=(uint8_t)(dest>>8u)&0x1fu;
            HDMA4_REG=(uint8_t)dest;
            /* Final check AFTER register setup. For the coalesced
             * 89 blocks only start in LY 144..145 (even crossing into
             * 146 retains margin). For the original <=63 blocks keep
             * the existing 144..147 guard. */
            line=LY_REG;
#ifndef ST_LOCAL_FONT_COALESCE_REFERENCE
            if(count>64u){
                while(line==143u && (LCDC_REG&0x80u))line=LY_REG;
            }
#endif
            if((LCDC_REG&0x80u) && line>=144u &&
               line<=(count>64u?145u:147u)){
                st_local_font_dma_transfer(count);
                done=(HDMA5_REG&0x80u)!=0u;
            }
        }
        enable_interrupts();
    }
    return done;
}
static uint8_t try_local_font_dma(void){
    if(_cpu!=CGB_TYPE || (KEY1_REG&0x80u) || !(LCDC_REG&0x80u) ||
       !(HDMA5_REG&0x80u) || (SVBK_REG&7u)>1u)return 0u;
#ifndef ST_LOCAL_FONT_COALESCE_REFERENCE
    /* The linker report from the tested #349 build places thin at
     * 21:4000 and medium at 21:45f0, exactly adjacent. Check the
     * actual linked addresses on every build; do not assume ordering
     * or read a pointer beyond its C object (hardware DMA only). */
    if((uint16_t)st_local_medium_tiles==(uint16_t)st_local_thin_tiles+1520u &&
       font_dma_part(st_local_thin_tiles,96u,32u) &&
       font_dma_part(st_local_thin_tiles+32u*16u,128u,89u))
        return 1u;
#endif
    return font_dma_part(st_local_thin_tiles,96u,32u) &&
           font_dma_part(st_local_thin_tiles+32u*16u,128u,63u) &&
           font_dma_part(st_local_medium_tiles,191u,26u);
}
#endif
static void load_local_font(void){
    VBK_REG=VBK_TILES;
#ifndef ST_LOCAL_RESIDENT_FONT
#ifndef ST_LOCAL_FONT_DMA_REFERENCE
    if(try_local_font_dma())return;
#endif
    set_bkg_data(LOCAL_THIN_BASE,95u,st_local_thin_tiles);
#endif
    /* Upload only the page-local medium companion when the shared
     * thin font is enabled. No added residency flag or cache state. */
    set_bkg_data(LOCAL_HEADING_BASE,26u,st_local_medium_tiles);
}
void st_draw_local_chart(const STGame *g,uint8_t selected,uint8_t tracked) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    Point points[ST_SYSTEMS],arrow[31];
    Label labels[LABEL_MAX];
    Strip strip;
#ifndef ST_LOCAL_DIRECT_HUD
    char buf[22];
#else
    uint8_t pos;
#endif
    uint8_t bits[ST_MAP_REACHABLE_BYTES],ring[43];
    uint8_t quests[ST_MAP_QUEST_MAX],known=st_map_quest_targets(g,quests),q;
    uint8_t scale=local_scale(g),n=0u,arrows=0u,row,label_count;
#ifdef ST_LOCAL_CHART_REFERENCE
    uint8_t has_track=track_valid(g,tracked);
#else
    uint8_t has_track=0u;
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
    uint8_t key[ST_LOCAL_CACHE_KEY_BYTES],cached;
#ifdef ST_LOCAL_PARTIAL_ENABLED
    uint8_t prepared=0u;
#endif
#ifdef ST_LOCAL_PACKED_CACHE
    uint8_t next_tile=0u;
#endif
#ifndef ST_LOCAL_CACHE_DMA_REFERENCE
    uint8_t dma_restored=0u;
#endif
    typedef char cache_geometry[(COLS==ST_LOCAL_CACHE_COLS && ROWS==ST_LOCAL_CACHE_ROWS)?1:-1];
#endif
    uint8_t radius=g->fuel>20u?40u:(uint8_t)(scale*g->fuel);
    if(radius>42u)radius=42u;
#ifndef ST_LOCAL_CHART_REFERENCE
    /* The already disclosed target list also determines tracking validity. */
    for(q=0u;q<known;q++)if(quests[q]==tracked){has_track=1u;break;}
#endif
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,text_ink);
    set_bkg_palette(6u,1u,plot_ink);
    load_local_font();
#ifndef ST_LOCAL_PACKET_REFERENCE
    /* Reuse the strip scratch until raster generation begins. */
    memset(strip.pixels,0,40u);
#define HEAD_TEXT(x,y,v,h) local_text_tiles(strip.pixels+(y)*20u,x,v,h)
#else
#define HEAD_TEXT(x,y,v,h) local_text(x,y,v,h)
    fill_bkg_rect(0u,0u,20u,2u,0u);
#endif
    HEAD_TEXT(0u,0u,"NAV / LOCAL",1u);
#ifdef ST_LOCAL_DIRECT_HUD
    pos=st_text_u16(strip.pixels,12u,g->fuel);
    pos=st_text_append(strip.pixels,pos,"/");
    pos=st_text_u16(strip.pixels,pos,st_game_fuel_tanks(g));
    st_text_append(strip.pixels,pos,"pc");
#else
    sprintf(buf,"%u/%upc",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    HEAD_TEXT(12u,0u,buf,0u);
#endif
    if(has_track){
        const STSystem *goal=&g->galaxy.systems[tracked];
#ifdef ST_LOCAL_DIRECT_HUD
        st_text_append(strip.pixels+20u,st_text_append(strip.pixels+20u,0u,"Goal: "),st_system_names[tracked]);
        pos=st_text_u16(strip.pixels+20u,14u,st_travel_distance(home,goal));
        st_text_append(strip.pixels+20u,pos," pc");
#else
        sprintf(buf,"Goal: %s",st_system_names[tracked]);
        HEAD_TEXT(0u,1u,buf,0u);
        sprintf(buf,"%u pc",(unsigned)st_travel_distance(home,goal));
        HEAD_TEXT(14u,1u,buf,0u);
#endif
#ifndef ST_LOCAL_MARKER_CACHE_ENABLED
        arrows=st_local_raster_arrow(home,goal,arrow,scale,radius);
#endif
    }
    st_ui_color_row(0u,ST_UI_HEADING);
    fill_bkg_rect_attributes(12u,0u,8u,1u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
    st_ui_color_row(1u,has_track?ST_UI_CAUTION:ST_UI_INFO);
    if(!has_track)local_tech_legend(known
#ifndef ST_LOCAL_PACKET_REFERENCE
        ,strip.pixels+20u
#endif
    );
#ifndef ST_LOCAL_PACKET_REFERENCE
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,2u,strip.pixels);
#endif
#undef HEAD_TEXT
#ifndef ST_LOCAL_CONTEXT_CACHE_ENABLED
    st_map_reachable_set(g,bits);
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
    /* Geometry, tech and directed wormholes are immutable within a
     * landed visit; lifecycle/flight boundaries reset the cache.
     * The context contains every variable raster input. A prepared
     * marker hit needs neither live projection nor another range scan. */
    key[0]=g->current;key[1]=g->fuel;key[2]=scale;
    key[3]=has_track?tracked:ST_SYSTEMS;key[4]=known;
    memset(key+5u+ST_MAP_REACHABLE_BYTES,0,ST_MAP_QUEST_MAX);
    memcpy(key+5u+ST_MAP_REACHABLE_BYTES,quests,known);
#ifdef ST_LOCAL_CONTEXT_CACHE_ENABLED
    cached=st_local_cache_match_context(key);
    if(!cached){
#ifdef ST_LOCAL_PARTIAL_ENABLED
        prepared=st_local_precache_take_plan(key,points,&n,arrow,&arrows,labels,&label_count,ring);
        if(!prepared){
#endif
            st_map_reachable_set(g,bits);
            memcpy(key+5u,bits,ST_MAP_REACHABLE_BYTES);
#ifdef ST_LOCAL_PARTIAL_ENABLED
        }
#endif
    }
#else
    memcpy(key+5u,bits,ST_MAP_REACHABLE_BYTES);
    cached=st_local_cache_match(key);
#endif
#endif
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    if(!cached
#ifdef ST_LOCAL_PARTIAL_ENABLED
       && !prepared
#endif
    ){
        if(has_track)arrows=st_local_raster_arrow(home,&g->galaxy.systems[tracked],arrow,scale,radius);
#endif
    n=st_local_raster_project(g,points,0u,ST_SYSTEMS,bits,quests,known,scale,tracked);
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    }
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
    if(!cached
#ifdef ST_LOCAL_PARTIAL_ENABLED
       && !prepared
#endif
    ){
#endif
    label_count=st_local_raster_labels(points,n,arrow,arrows,labels);
    st_local_raster_ring(ring,radius);
#ifdef ST_LOCAL_CACHE_ENABLED
    }
#endif
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_LOCAL_PACKED_CACHE
    set_bkg_data(BLANK_TILE,4u,fixed_tiles);
#else
    set_bkg_data(BLANK_TILE,1u,blank_tile);
    set_bkg_data(RAIL_TILE,1u,rail_tile);
#endif
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,2u,1u,ROWS,RAIL_TILE);
    fill_bkg_rect(19u,2u,1u,ROWS,RAIL_TILE);
    fill_bkg_rect_attributes(0u,2u,1u,ROWS,0x0eu);
    fill_bkg_rect_attributes(19u,2u,1u,ROWS,0x2eu);
#ifndef ST_LOCAL_CHART_REFERENCE
    /* Every chart cell uses the same bank-1 palette, including blanks. */
    fill_bkg_rect_attributes(1u,2u,COLS,ROWS,0x0eu);
#endif
    VBK_REG=VBK_TILES;
#if defined(ST_LOCAL_CACHE_ENABLED) && !defined(ST_LOCAL_CACHE_DMA_REFERENCE)
    if(cached)dma_restored=st_local_cache_try_dma();
#ifndef ST_LOCAL_PACKET_REFERENCE
    if(dma_restored){
        /* 234 contiguous cached tile IDs fit in the existing 288-byte
         * strip buffer. The GBDK rectangular writer still skips the
         * offscreen map columns and preserves the rails. */
        st_local_cache_copy(strip.pixels,ST_LOCAL_CACHE_TILE_BYTES,COLS*ROWS,1u);
        set_bkg_tiles(1u,2u,COLS,ROWS,strip.pixels);
    }
#endif
#endif
    for(row=0u;row<ROWS;row++){
 #ifdef ST_LOCAL_CACHE_ENABLED
        if(cached){
#ifndef ST_LOCAL_CACHE_DMA_REFERENCE
            if(dma_restored){
#ifdef ST_LOCAL_PACKET_REFERENCE
                st_local_cache_copy(strip.used,ST_LOCAL_CACHE_TILE_BYTES+(uint16_t)row*COLS,COLS,1u);
                set_bkg_tiles(1u,2u+row,COLS,1u,strip.used);
#endif
                continue;
            }
#endif
            restore_strip(&strip,row);continue;
        }
#endif
#ifdef ST_LOCAL_PARTIAL_ENABLED
        if(prepared && row<prepared-1u){
            restore_strip(&strip,row);
#ifdef ST_LOCAL_PACKED_CACHE
            /* Dense IDs are assigned monotonically. Reconstruct the
             * append cursor from the last dynamic ID of each COMPLETE
             * row already read by restore_strip. Never use the idle
             * Meta.next_tile: the incomplete row may have published
             * one or two batches that must be overwritten. */
            {
                uint8_t i=COLS;
                while(i){
                    uint8_t id=strip.used[--i];
                    if(id<BLANK_TILE){next_tile=id+1u;break;}
                }
            }
#endif
            continue;
        }
#endif
        st_local_raster_strip(&strip,row,radius,ring,points,n,arrow,arrows,labels,label_count);
#ifdef ST_LOCAL_PACKED_CACHE
        publish_strip(&strip,row,&next_tile);
#else
        publish_strip(&strip,row);
#endif
    }
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    if(cached)st_local_markers_restore();
    else{
        st_local_markers_draw(g,points,n);
        ST_LOCAL_SEAL(key,next_tile);
    }
#else
#ifdef ST_LOCAL_CACHE_ENABLED
    if(!cached)ST_LOCAL_SEAL(key,next_tile);
#endif
    st_local_markers_draw(g,points,n);
#endif
    st_move_local_target(g,selected);
}
void st_draw_tracking(const STGame *g,uint8_t cursor,uint8_t tracked) ST_GAME_BANKED {
    uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds),i;
    set_bkg_palette(0u,1u,text_ink);
    st_ui_colors_begin(1u);
    gotoxy(0u,3u);printf("TRACK DESTINATION");
    st_ui_color_row(3u,ST_UI_HEADING);
    if(!n){gotoxy(0u,5u);printf("No revealed targets");}
    for(i=0u;i<n;i++){
        gotoxy(0u,5u+i);printf("%c %s",i==cursor?'>':' ',st_system_names[worlds[i]]);
        if(worlds[i]==tracked){gotoxy(18u,5u+i);putchar('*');}
        if(i==cursor)st_ui_color_row(5u+i,ST_UI_HEADING);
    }
    gotoxy(0u,15u);printf("START on map: local");
    gotoxy(0u,16u);printf("SELECT: CLEAR");
    gotoxy(0u,17u);printf("A: TRACK B: BACK");
}
uint8_t st_tracking_key(const STGame *g,uint8_t key,uint8_t *cursor,uint8_t *tracked) ST_GAME_BANKED {
    uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds);
    if(key&J_B)return 1u;
    if(key&J_SELECT){*tracked=ST_SYSTEMS;return 1u;}
    if(!n)return 0u;
    if(key&J_UP)*cursor=*cursor?*cursor-1u:n-1u;
    else if(key&J_DOWN)*cursor=(uint8_t)((*cursor+1u)%n);
    else if(key&J_A){*tracked=worlds[*cursor];return 1u;}
    return 0u;
}
