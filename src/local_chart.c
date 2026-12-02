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
#include "local_chart_font.h"
#include "local_chart_markers.h"
#include "local_chart_cache.h"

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
#define LOCAL_THIN_BASE 96u
#define LOCAL_HEADING_BASE 191u
/* Bank 0 local HUD only: do not replace global ASCII glyphs 0..94.
 * Bank 1 owns the chart raster. Other pages retain their normal fonts. */
/* BG bank 1: sparse 234-tile raster, shared blank and rail.
 * Separate bounded OBJ technology overlays; no persistent scratch. */
typedef STLocalPoint Point;
typedef struct {uint8_t x,y,width,world,ink;} Label;
typedef struct {uint8_t pixels[COLS*16u],used[COLS];} Strip;
#define POINT_QUEST 4u
#define POINT_TRACKED 8u
#define POINT_HOME 16u
static const palette_color_t text_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t plot_ink[4]={
    RGB(1,4,9),RGB(13,17,23),RGB(10,29,31),RGB(31,26,9)
};
static const uint8_t blank_tile[16]={0};
static const uint8_t rail_tile[16]={1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
static const uint8_t pixel_mask[8]={128u,64u,32u,16u,8u,4u,2u,1u};
static const uint16_t square[43]={0u,1u,4u,9u,16u,25u,36u,49u,64u,81u,100u,121u,144u,169u,196u,225u,256u,289u,324u,361u,400u,441u,484u,529u,576u,625u,676u,729u,784u,841u,900u,961u,1024u,1089u,1156u,1225u,1296u,1369u,1444u,1521u,1600u,1681u,1764u};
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
/* Coordinates have already been projected into 0..143/0..111;
 * only offsets -4..+4 are applied. Unsigned byte wrap rejects negative
 * edges and previous/next strips without 16-bit clipped arithmetic. */
static void plot(Strip *strip,uint8_t row,uint8_t x,uint8_t y,uint8_t color){
    uint8_t local=(uint8_t)(y-(row<<3u));
    uint8_t *p,mask,col;
    if(x>=WIDTH || local>=8u)return;
    col=x>>3u;
    strip->used[col]=1u;
    p=strip->pixels+((uint16_t)col<<4u)+(local<<1u);
    mask=pixel_mask[x&7u];
    if(color&1u)p[0]|=mask;else p[0]&=(uint8_t)~mask;
    if(color&2u)p[1]|=mask;else p[1]&=(uint8_t)~mask;
}
#if !defined(ST_LOCAL_CHART_REFERENCE) && !defined(ST_LOCAL_STAMP_REFERENCE)
/* Pre-shifted rows of the exact gold square + diamond, indexed by
 * pixel alignment and |dy|. Row 5 and alternate row 6 (dy=0)
 * are the tracked extensions. Fourth byte pads to a power of two.
 * Only gold overlay pixels are set; underlying center/range is intact. */
static const uint8_t quest_stamp[8][8][4]={
    {{0x60,0xc0,0x00,0x00},{0x20,0x80,0x00,0x00},{0x31,0x80,0x00,0x00},{0x3f,0x80,0x00,0x00},{0x04,0x00,0x00,0x00},{0x04,0x00,0x00,0x00},{0xe0,0xe0,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x30,0x60,0x00,0x00},{0x10,0x40,0x00,0x00},{0x18,0xc0,0x00,0x00},{0x1f,0xc0,0x00,0x00},{0x02,0x00,0x00,0x00},{0x02,0x00,0x00,0x00},{0x70,0x70,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x18,0x30,0x00,0x00},{0x08,0x20,0x00,0x00},{0x0c,0x60,0x00,0x00},{0x0f,0xe0,0x00,0x00},{0x01,0x00,0x00,0x00},{0x01,0x00,0x00,0x00},{0x38,0x38,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x0c,0x18,0x00,0x00},{0x04,0x10,0x00,0x00},{0x06,0x30,0x00,0x00},{0x07,0xf0,0x00,0x00},{0x00,0x80,0x00,0x00},{0x00,0x80,0x00,0x00},{0x1c,0x1c,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x06,0x0c,0x00,0x00},{0x02,0x08,0x00,0x00},{0x03,0x18,0x00,0x00},{0x03,0xf8,0x00,0x00},{0x00,0x40,0x00,0x00},{0x00,0x40,0x00,0x00},{0x0e,0x0e,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x03,0x06,0x00,0x00},{0x01,0x04,0x00,0x00},{0x01,0x8c,0x00,0x00},{0x01,0xfc,0x00,0x00},{0x00,0x20,0x00,0x00},{0x00,0x20,0x00,0x00},{0x07,0x07,0x00,0x00},{0x00,0x00,0x00,0x00}},
    {{0x01,0x83,0x00,0x00},{0x00,0x82,0x00,0x00},{0x00,0xc6,0x00,0x00},{0x00,0xfe,0x00,0x00},{0x00,0x10,0x00,0x00},{0x00,0x10,0x00,0x00},{0x03,0x83,0x80,0x00},{0x00,0x00,0x00,0x00}},
    {{0x00,0xc1,0x80,0x00},{0x00,0x41,0x00,0x00},{0x00,0x63,0x00,0x00},{0x00,0x7f,0x00,0x00},{0x00,0x08,0x00,0x00},{0x00,0x08,0x00,0x00},{0x01,0xc1,0xc0,0x00},{0x00,0x00,0x00,0x00}}
};
static void stamp_quest(Strip *strip,uint8_t row,const Point *p){
    uint8_t left=(uint8_t)(p->x-5u),col=left>>3u;
    const uint8_t (*masks)[4]=quest_stamp[left&7u];
    uint8_t y=(uint8_t)(row<<3u),local,tracked=p->kind&POINT_TRACKED;
    for(local=0u;local<8u;local++,y++){
        uint8_t d=y>=p->y?y-p->y:p->y-y;
        uint8_t i,c=col;
        const uint8_t *mask;
        if(d>5u || (d==5u && !tracked))continue;
        if(!d && tracked)d=6u;
        mask=masks[d];
        for(i=0u;i<3u;i++,c=(uint8_t)((c+1u)&31u)){
            uint8_t bits=mask[i];
            if(bits && c<COLS){
                uint8_t *dst=strip->pixels+((uint16_t)c<<4u)+(local<<1u);
                strip->used[c]=1u;
                dst[0]|=bits;dst[1]|=bits;
            }
        }
    }
}
#endif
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
#ifdef ST_LOCAL_CACHE_ENABLED
/* Restore exactly the occupied runs and tile IDs published on a miss.
 * Unused tile patterns remain untouched, as in the ordinary renderer. */
static void restore_strip(Strip *strip,uint8_t row){
    uint8_t i=0u,start,base=(uint8_t)(row*COLS);
    st_local_cache_copy(strip->used,ST_LOCAL_CACHE_TILE_BYTES+base,COLS,1u);
    VBK_REG=VBK_ATTRIBUTES;
    while(i<COLS){
        if(strip->used[i]==BLANK_TILE){++i;continue;}
        start=i;
        do{++i;}while(i<COLS && strip->used[i]!=BLANK_TILE);
        st_local_cache_copy(strip->pixels+((uint16_t)start<<4u),
            (uint16_t)(base+start)<<4u,(uint16_t)(i-start)<<4u,1u);
        set_bkg_data((uint8_t)(base+start),(uint8_t)(i-start),strip->pixels+((uint16_t)start<<4u));
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u+row,COLS,1u,strip->used);
}
#endif
/* Only offscreen tracked goals get a bearing marker at the edge of
 * the fuel circle. No shaft connecting home to a suggested next hop.
 * Use the actual direction, rounded distance and a small solid tip. */
static uint8_t make_arrow(const STSystem *home,const STSystem *w,Point *arrow,uint8_t scale,uint8_t radius){
    int16_t dx=(int16_t)w->x-home->x,dy=(int16_t)w->y-home->y,x,y;
    uint8_t distance=st_travel_distance(home,w),i,n=0u;
    uint8_t ax=(uint8_t)(dx<0?-dx:dx),ay=(uint8_t)(dy<0?-dy:dy);
    int8_t sx=dx<0?-1:1,sy=dy<0?-1:1;
    x=local_x(home,w,scale);y=local_y(home,w,scale);
    if(!distance || (x>=4 && x<WIDTH-4 && y>=4 && y<HEIGHT-4))return 0u;
    radius=radius<16u?16u:radius;
    x=CX+(dx*(int16_t)(radius+2u))/distance;
    y=CY+(dy*(int16_t)(radius+2u))/distance;
    for(i=0u;i<=3u;i++){
        int8_t j;
        for(j=-(int8_t)i;j<=(int8_t)i;j++){
            arrow[n].x=(uint8_t)(x+(ax>=ay?-sx*i:j));
            arrow[n++].y=(uint8_t)(y+(ax>=ay?j:-sy*i));
        }
    }
    return n;
}
/* Keep the exact old rectangle overlap rules. Once a candidate is
 * within the chart, its padded bounds and all marker extents fit in
 * unsigned bytes. Compare expanded point centers, avoiding eight
 * 16-bit stack arguments per rectangle test. */
static uint8_t fit_label(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,
                          const Label *labels,uint8_t count,int16_t x,int16_t y,uint8_t width){
    uint8_t i,x0,x1,y0,y1;
    if(x<2 || y<2 || x+width>WIDTH-2 || y+LABEL_HEIGHT>HEIGHT-2)return 0u;
    x0=(uint8_t)(x-1);x1=(uint8_t)(x+width+1u);
    y0=(uint8_t)(y-1);y1=(uint8_t)(y+LABEL_HEIGHT+1u);
    for(i=0u;i<n;i++){
        const Point *p=&points[i];
        uint8_t margin=(p->kind&3u)==1u && !(p->kind&POINT_QUEST)?2u:5u;
        if((uint8_t)(p->x+margin)>=x0 && p->x<(uint8_t)(x1+margin) &&
           (uint8_t)(p->y+margin)>=y0 && p->y<(uint8_t)(y1+margin))return 0u;
    }
    for(i=0u;i<arrows;i++)if(arrow[i].x>=x0 && arrow[i].x<x1 &&
        arrow[i].y>=y0 && arrow[i].y<y1)return 0u;
    for(i=0u;i<count;i++){
        const Label *l=&labels[i];
        if(x0<(uint8_t)(l->x+l->width) && l->x<x1 &&
           y0<(uint8_t)(l->y+LABEL_HEIGHT) && l->y<y1)return 0u;
    }
    return 1u;
}
static uint8_t make_labels(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,Label *labels){
    uint8_t pass,i,count=0u;
    /* Stable priority independent of the cursor: tracked, home,
     * other disclosed quests, ordinary reachable worlds. */
    for(pass=0u;pass<4u;pass++)for(i=0u;i<n && count<LABEL_MAX;i++){
        const Point *p=&points[i];
        uint8_t priority=p->kind&POINT_TRACKED?0u:p->kind&POINT_HOME?1u:
            p->kind&POINT_QUEST?2u:(p->kind&3u)==2u?3u:4u;
        uint8_t width,k,side;
        int16_t x,y;
        if(priority!=pass)continue;
        width=label_widths[p->world];
        for(k=0u;k<4u;k++){
            side=k<2u?(uint8_t)(k^(p->x<CX)):k;
            if(side==0u){x=(int16_t)p->x+7;y=(int16_t)p->y-3;}
            else if(side==1u){x=(int16_t)p->x-width-6;y=(int16_t)p->y-3;}
            else if(side==2u){x=(int16_t)p->x-width/2u;y=(int16_t)p->y-13;}
            else{x=(int16_t)p->x-width/2u;y=(int16_t)p->y+7;}
            if(fit_label(points,n,arrow,arrows,labels,count,x,y,width)){
                labels[count].x=(uint8_t)x;labels[count].y=(uint8_t)y;
                labels[count].width=width;labels[count].world=p->world;
                labels[count++].ink=(p->kind&POINT_QUEST)?3u:2u;
                break;
            }
        }
    }
    return count;
}
/* Every catalog name is now one packed one-bit mask, including
 * inter-letter spacing and descenders. Shift whole name rows into the
 * tile-aligned strip; each destination byte is touched at most once.
 * Labels never overlap marker bounds. No per-glyph calls or lookups.
 * The same generated mask drives both width and pixels. */
static void draw_label(Strip *strip,uint8_t row,const Label *label){
    uint8_t r,start=0u,stop=LABEL_HEIGHT,top=row<<3u;
    uint8_t col=label->x>>3u,shift=label->x&7u,stride=(label->width+7u)>>3u;
    const uint8_t *src;
    uint8_t offset;
    if(label->y+LABEL_HEIGHT<=top || label->y>=top+8u)return;
    if(label->y<top)start=top-label->y;
    if(label->y+stop>top+8u)stop=top+8u-label->y;
    src=label_pixels+label_offsets[label->world]+(uint16_t)start*stride;
    offset=(uint8_t)((label->y+start-top)*2u);
    for(r=start;r<stop;r++,offset+=2u){
        uint8_t c=col,n=stride,carry=0u;
        uint8_t *dst=strip->pixels+((uint16_t)col<<4u)+offset;
        do{
            uint8_t bits=*src++,mask=(uint8_t)(carry|(bits>>shift));
            carry=shift?(uint8_t)(bits<<(8u-shift)):0u;
            if(mask){
                strip->used[c]=1u;
                if(label->ink&1u)dst[0]|=mask;else dst[0]&=(uint8_t)~mask;
                dst[1]|=mask;
            }
            ++c;dst+=16u;
        }while(--n);
        if(carry){
            strip->used[c]=1u;
            if(label->ink&1u)dst[0]|=carry;else dst[0]&=(uint8_t)~carry;
            dst[1]|=carry;
        }
    }
}
/* Exact shared thin glyphs with fixed HUD cells, plus medium uppercase
 * title only. Direct bounded tile writes avoid bottom-row scrolling and
 * avoid changing the global GBDK font or unrelated preview branches. */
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
    char buf[22];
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
        sprintf(buf,"%s%s",quest?"*":"",st_system_names[selected]);
        set_sprite_tile(CURSOR,quest?ST_LOCAL_QUEST_CURSOR_TILE:ST_LOCAL_CURSOR_TILE);
        FOOT_TEXT(0u,FOOTER_ROW,buf);
        x=local_x(home,dest,scale);y=local_y(home,dest,scale);
        if(x>=4 && x<WIDTH-4 && y>=4 && y<HEIGHT-4)
            move_sprite(CURSOR,(uint8_t)(CHART_X+x+4),(uint8_t)(CHART_Y+y+12));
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
 * Use three bounded foreground GDMA transfers, with a checked
 * early VBlank and the CPU fallback retained. */
#ifndef ST_LOCAL_FONT_DMA_REFERENCE
/* The hookable routine performs only the actual GDMA start; all
 * register setup and the final LY guard precede this call. */
void st_local_font_dma_transfer(uint8_t count){
    HDMA5_REG=count-1u;
}
static uint8_t font_dma_part(const uint8_t *src,uint8_t tile,uint8_t count){
    uint16_t a=(uint16_t)src,dest;
    uint8_t line,done=0u,attempt;
    if((a&15u) || a<0x4000u || a>0x8000u-(uint16_t)count*16u)return 0u;
    if(LCDC_REG&0x10u)dest=0x8000u+(uint16_t)tile*16u;
    else dest=(tile<128u?0x9000u:0x8800u)+(uint16_t)(tile&127u)*16u;
    for(attempt=0u;attempt<2u && !done;attempt++){
        line=LY_REG;
        if(attempt || line<144u || line>147u)wait_vbl_done();
        disable_interrupts();
        if(HDMA5_REG&0x80u){
            VBK_REG=VBK_TILES;
            HDMA1_REG=(uint8_t)(a>>8u);
            HDMA2_REG=(uint8_t)a;
            HDMA3_REG=(uint8_t)(dest>>8u)&0x1fu;
            HDMA4_REG=(uint8_t)dest;
            /* Check AFTER setup. A maximum 63-block transfer takes
             * <4.5 scanlines; even a write just across into line 148
             * retains margin before the next visible scanline. */
            line=LY_REG;
            if(line>=144u && line<=147u){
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
    return font_dma_part(st_local_thin_tiles,96u,32u) &&
           font_dma_part(st_local_thin_tiles+32u*16u,128u,63u) &&
           font_dma_part(st_local_medium_tiles,191u,26u);
}
#endif
static void load_local_font(void){
    VBK_REG=VBK_TILES;
#ifndef ST_LOCAL_FONT_DMA_REFERENCE
    if(try_local_font_dma())return;
#endif
    set_bkg_data(LOCAL_THIN_BASE,95u,st_local_thin_tiles);
    set_bkg_data(LOCAL_HEADING_BASE,26u,st_local_medium_tiles);
}
void st_draw_local_chart(const STGame *g,uint8_t selected,uint8_t tracked) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    Point points[ST_SYSTEMS],arrow[31];
    Label labels[LABEL_MAX];
    Strip strip;
    char buf[22];
    uint8_t bits[ST_MAP_REACHABLE_BYTES],ring[43];
    uint8_t quests[ST_MAP_QUEST_MAX],known=st_map_quest_targets(g,quests),q;
    uint8_t scale=local_scale(g),i,n=0u,arrows=0u,row,dy,rx,label_count;
#ifdef ST_LOCAL_CHART_REFERENCE
    uint8_t has_track=track_valid(g,tracked);
#else
    const STSystem *w;
    uint8_t has_track=0u;
    uint16_t origin_x=(uint16_t)(CX-scaled_delta(home->x,scale));
    uint16_t origin_y=(uint16_t)(CY-scaled_delta(home->y,scale));
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
    uint8_t key[ST_LOCAL_CACHE_KEY_BYTES],cached;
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
    sprintf(buf,"%u/%upc",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    HEAD_TEXT(12u,0u,buf,0u);
    if(has_track){
        const STSystem *goal=&g->galaxy.systems[tracked];
        sprintf(buf,"Goal: %s",st_system_names[tracked]);
        HEAD_TEXT(0u,1u,buf,0u);
        sprintf(buf,"%u pc",(unsigned)st_travel_distance(home,goal));
        HEAD_TEXT(14u,1u,buf,0u);
#ifndef ST_LOCAL_MARKER_CACHE_ENABLED
        arrows=make_arrow(home,goal,arrow,scale,radius);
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
    st_map_reachable_set(g,bits);
#ifdef ST_LOCAL_CACHE_ENABLED
    /* Coordinates are immutable during this hub/chart session; the
     * dispatcher invalidates at career/flight/other page boundaries.
     * Compare every remaining raster input, not a hash. */
    key[0]=g->current;key[1]=g->fuel;key[2]=scale;
    key[3]=has_track?tracked:ST_SYSTEMS;key[4]=known;
    memcpy(key+5u,bits,ST_MAP_REACHABLE_BYTES);
    memset(key+5u+ST_MAP_REACHABLE_BYTES,0,ST_MAP_QUEST_MAX);
    memcpy(key+5u+ST_MAP_REACHABLE_BYTES,quests,known);
    cached=st_local_cache_match(key);
#endif
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    if(!cached){
        if(has_track)arrows=make_arrow(home,&g->galaxy.systems[tracked],arrow,scale,radius);
#endif
#ifdef ST_LOCAL_CHART_REFERENCE
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *w=&g->galaxy.systems[i];
        int16_t x=local_x(home,w,scale),y=local_y(home,w,scale);
        if(x<0 || x>=WIDTH || y<0 || y>=HEIGHT)continue;
#else
    /* Advance the world pointer once per planet, reject offscreen x
     * before projecting y, and reuse the scaled origin. Unsigned wrap
     * maps negative screen coordinates outside the visible rectangle. */
    for(i=0u,w=g->galaxy.systems;i<ST_SYSTEMS;i++,++w){
        uint16_t x=origin_x+((uint16_t)w->x<<1u)+(scale==3u?w->x:0u),y;
        if(x>=WIDTH)continue;
        y=origin_y+((uint16_t)w->y<<1u)+(scale==3u?w->y:0u);
        if(y>=HEIGHT)continue;
#endif
        points[n].x=(uint8_t)x;points[n].y=(uint8_t)y;
        points[n].world=i;
        points[n].kind=i==g->current?(2u|POINT_HOME):((bits[i>>3]&(1u<<(i&7u)))?2u:1u);
        for(q=0u;q<known;q++)if(quests[q]==i){
            points[n].kind|=POINT_QUEST;
            if(i==tracked)points[n].kind|=POINT_TRACKED;
            break;
        }
        ++n;
    }
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    }
#endif
#ifdef ST_LOCAL_CACHE_ENABLED
    if(!cached){
#endif
    label_count=make_labels(points,n,arrow,arrows,labels);
    rx=radius;
    for(dy=0u;dy<=radius;dy++){
        while(rx && square[rx]+square[dy]>square[radius])--rx;
        ring[dy]=rx;
    }
#ifdef ST_LOCAL_CACHE_ENABLED
    }
#endif
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(BLANK_TILE,1u,blank_tile);
    set_bkg_data(RAIL_TILE,1u,rail_tile);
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
        uint8_t y;
#ifndef ST_LOCAL_CHART_REFERENCE
        const uint8_t top=(uint8_t)(row<<3u),end=(uint8_t)(top+8u);
        const Point *p;
#endif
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
        memset(&strip,0,sizeof(strip));
        if(!row || row==ROWS-1u)for(i=0u;i<COLS;i++){
            strip.pixels[((uint16_t)i<<4u)+(row?14u:0u)]=255u;
            strip.used[i]=1u;
        }
        if(radius)for(y=row*8u;y<row*8u+8u;y++){
            dy=(uint8_t)(y>=CY?y-CY:CY-y);
            if(dy<=radius){
                plot(&strip,row,CX-ring[dy],y,1u);
                plot(&strip,row,CX+ring[dy],y,1u);
            }
        }
#ifdef ST_LOCAL_CHART_REFERENCE
        for(i=0u;i<arrows;i++)plot(&strip,row,arrow[i].x,arrow[i].y,3u);
        for(i=0u;i<n;i++){
            const Point *p=&points[i];
            uint8_t kind=p->kind&3u;
            if((int16_t)p->y<(int16_t)row*8-5 || p->y>=row*8u+13u)continue;
#else
        /* Skip primitives whose vertical extent cannot touch this strip.
         * Preserve planet ordering, exact pixels and draw priority. */
        for(i=0u,p=arrow;i<arrows;i++,++p)
            if(p->y>=top && p->y<end)plot(&strip,row,p->x,p->y,3u);
        for(i=0u,p=points;i<n;i++,++p){
            uint8_t kind=p->kind&3u;
            uint8_t reach=(p->kind&POINT_QUEST)?((p->kind&POINT_TRACKED)?5u:4u):kind>1u?1u:0u;
            if((uint8_t)(p->y+reach)<top || p->y>=(uint8_t)(end+reach))continue;
#endif
            plot(&strip,row,p->x,p->y,kind);
            if(kind>1u){
                plot(&strip,row,p->x-1,p->y,kind);
                plot(&strip,row,p->x+1,p->y,kind);
                plot(&strip,row,p->x,p->y-1,kind);
                plot(&strip,row,p->x,p->y+1,kind);
            }
            /* Distant worlds use a centered single-pixel BG fallback.
             * Reachable cross and home diamond keep their odd extents. */
            /* Gold eight-point quest star: a 7x7 square plus a
             * rotated square (diamond) with radius four. Preserve
             * the technology-colored center and range shape. */
#if defined(ST_LOCAL_CHART_REFERENCE) || defined(ST_LOCAL_STAMP_REFERENCE)
            if(p->kind&POINT_QUEST){
                int8_t k;
                for(k=-3;k<=3;k++){
                    plot(&strip,row,p->x+k,p->y-3,3u);
                    plot(&strip,row,p->x+k,p->y+3,3u);
                    if(k>-3 && k<3){
                        plot(&strip,row,p->x-3,p->y+k,3u);
                        plot(&strip,row,p->x+3,p->y+k,3u);
                    }
                }
                for(k=-4;k<=4;k++){
                    uint8_t d=(uint8_t)(4-(k<0?-k:k));
                    plot(&strip,row,p->x+k,p->y-d,3u);
                    if(d)plot(&strip,row,p->x+k,p->y+d,3u);
                }
                if(p->kind&POINT_TRACKED){
                    plot(&strip,row,p->x-5,p->y,3u);plot(&strip,row,p->x+5,p->y,3u);
                    plot(&strip,row,p->x,p->y-5,3u);plot(&strip,row,p->x,p->y+5,3u);
                }
            }
#else
            if(p->kind&POINT_QUEST)stamp_quest(&strip,row,p);
#endif
        }
        for(i=0u;i<label_count;i++)draw_label(&strip,row,&labels[i]);
        publish_strip(&strip,row);
    }
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    if(cached)st_local_markers_restore();
    else{
        st_local_markers_draw(g,points,n);
        /* Publish validity only after both raster and marker records. */
        st_local_cache_seal(key);
    }
#else
#ifdef ST_LOCAL_CACHE_ENABLED
    if(!cached)st_local_cache_seal(key);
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
