/* Shared CPU-only chart projection, labels, and strip raster.
 * The renderer owns no LCD, VRAM, OAM, game or SRAM state.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 23
#include <stdint.h>
#include <string.h>
#include "local_chart_raster.h"
#include "local_chart_font.h"
#define COLS ST_RASTER_COLS
#define ROWS ST_RASTER_ROWS
#define WIDTH ST_LOCAL_WIDTH
#define HEIGHT ST_LOCAL_HEIGHT
#define CX 72
#define CY 52
#define LABEL_MAX ST_RASTER_LABEL_MAX
#define LABEL_HEIGHT 7u
#define POINT_QUEST 4u
#define POINT_TRACKED 8u
#define POINT_HOME 16u
typedef STLocalPoint Point;
typedef STLocalLabel Label;
typedef STLocalStrip Strip;
static const uint8_t pixel_mask[8]={128u,64u,32u,16u,8u,4u,2u,1u};
static const uint16_t square[43]={0u,1u,4u,9u,16u,25u,36u,49u,64u,81u,100u,121u,144u,169u,196u,225u,256u,289u,324u,361u,400u,441u,484u,529u,576u,625u,676u,729u,784u,841u,900u,961u,1024u,1089u,1156u,1225u,1296u,1369u,1444u,1521u,1600u,1681u,1764u};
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
        uint8_t i,c=col,columns;
        const uint8_t *mask;
        if(d>5u || (d==5u && !tracked))continue;
        /* Only the center line extends into a third tile. */
        columns=d?2u:3u;
        if(!d && tracked)d=6u;
        mask=masks[d];
        for(i=0u;i<columns;i++,c=(uint8_t)((c+1u)&31u)){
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
/* Only offscreen tracked goals get a bearing marker at the edge of
 * the fuel circle. No shaft connecting home to a suggested next hop.
 * Use the actual direction, rounded distance and a small solid tip. */
uint8_t st_local_raster_arrow(const STSystem *home,const STSystem *w,Point *arrow,uint8_t scale,uint8_t radius) ST_GAME_BANKED {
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
/* Test the padded box expanded by five pixels first. Only distant,
 * non-quest dots can use the smaller two-pixel margin. Negative
 * offsets wrap past the expanded box since even the padded chart
 * fits within a byte on both axes. */
static uint8_t marker_overlap(const Point *p,uint8_t n,uint8_t x0,uint8_t y0,uint8_t width){
    uint8_t left=x0-5u,top=y0-5u;
    for(;n;--n,++p){
        uint8_t dx,dy=(uint8_t)(p->y-top);
        if(dy>=LABEL_HEIGHT+12u)continue;
        dx=(uint8_t)(p->x-left);
        if(dx>=width+12u)continue;
        if((p->kind&(POINT_QUEST|3u))!=1u)return 1u;
        if((uint8_t)(dx-3u)<width+6u && (uint8_t)(dy-3u)<LABEL_HEIGHT+6u)return 1u;
    }
    return 0u;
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
    if(marker_overlap(points,n,x0,y0,width))return 0u;
    for(i=0u;i<arrows;i++,++arrow)if(arrow->x>=x0 && arrow->x<x1 &&
        arrow->y>=y0 && arrow->y<y1)return 0u;
    for(i=0u;i<count;i++,++labels){
        const Label *l=labels;
        if(x0<(uint8_t)(l->x+l->width) && l->x<x1 &&
           y0<(uint8_t)(l->y+LABEL_HEIGHT) && l->y<y1)return 0u;
    }
    return 1u;
}

static uint8_t label_priority(const Point *p){
    return p->kind&POINT_TRACKED?0u:p->kind&POINT_HOME?1u:
        p->kind&POINT_QUEST?2u:(p->kind&3u)==2u?3u:4u;
}
static uint8_t place_label_side(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,
    Label *labels,uint8_t count,const Point *p,uint8_t k){
    uint8_t width,side;
    int16_t x,y;
    width=label_widths[p->world];
    {
        side=k<2u?(uint8_t)(k^(p->x<CX)):k;
        if(side==0u){x=(int16_t)p->x+7;y=(int16_t)p->y-3;}
        else if(side==1u){x=(int16_t)p->x-width-6;y=(int16_t)p->y-3;}
        else if(side==2u){x=(int16_t)p->x-width/2u;y=(int16_t)p->y-13;}
        else{x=(int16_t)p->x-width/2u;y=(int16_t)p->y+7;}
        if(fit_label(points,n,arrow,arrows,labels,count,x,y,width)){
            labels[count].x=(uint8_t)x;labels[count].y=(uint8_t)y;
            labels[count].width=width;labels[count].world=p->world;
            labels[count].ink=(p->kind&POINT_QUEST)?3u:2u;
            return 1u;
        }
    }
    return 0u;
}
static uint8_t place_label(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,
    Label *labels,uint8_t count,const Point *p){
    uint8_t k;
    for(k=0u;k<4u;k++)if(place_label_side(points,n,arrow,arrows,labels,count,p,k))return 1u;
    return 0u;
}
uint8_t st_local_raster_labels(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,Label *labels) ST_GAME_BANKED {
    uint8_t pass,i,count=0u;
    for(pass=0u;pass<4u;pass++)for(i=0u;i<n && count<LABEL_MAX;i++)
        if(label_priority(&points[i])==pass)
            count+=place_label(points,n,arrow,arrows,labels,count,&points[i]);
    return count;
}
#ifdef ST_LOCAL_PRECACHE_PREVIEW
/* At most one side test and twelve priority checks per idle step,
 * preserving original order and accepted prefix across calls. */
uint8_t st_local_raster_label_next(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,
    Label *labels,uint8_t *count,uint8_t *pass,uint8_t *index,uint8_t *side) ST_GAME_BANKED {
    uint8_t budget=12u;
    while(*pass<4u && *count<LABEL_MAX && budget--){
        if(*index==n){*index=0u;*side=0u;++*pass;continue;}
        if(label_priority(&points[*index])!=*pass){++*index;continue;}
        if(place_label_side(points,n,arrow,arrows,labels,*count,&points[*index],*side)){
            ++*count;++*index;*side=0u;
        }else if(++*side==4u){++*index;*side=0u;}
        return 0u;
    }
    return *pass==4u || *count==LABEL_MAX;
}
#endif
static void label_ink(uint8_t *dst,uint8_t mask,uint8_t odd){
    if(odd)dst[0]|=mask;else dst[0]&=(uint8_t)~mask;
    dst[1]|=mask;
}
/* Every catalog name is now one packed one-bit mask, including
 * inter-letter spacing and descenders. Shift whole name rows into the
 * tile-aligned strip; each destination byte is touched at most once.
 * Labels never overlap marker bounds. No per-glyph calls or lookups.
 * The same generated mask drives both width and pixels. */
static void draw_label_rows(Strip *strip,uint8_t row,const Label *label,uint8_t first,uint8_t end){
    uint8_t r,start=0u,stop=LABEL_HEIGHT,top=row<<3u;
    uint8_t col=label->x>>3u,shift=label->x&7u,stride=(label->width+7u)>>3u;
    const uint8_t *src;
    uint8_t offset,odd=label->ink&1u;
    uint8_t *base=strip->pixels+((uint16_t)col<<4u);
    if(label->y+LABEL_HEIGHT<=top+first || label->y>=top+end)return;
    if(label->y<top+first)start=top+first-label->y;
    if(label->y+stop>top+end)stop=top+end-label->y;
    src=label_pixels+label_offsets[label->world]+(uint16_t)start*stride;
    offset=(uint8_t)((label->y+start-top)*2u);
    for(r=start;r<stop;r++,offset+=2u){
        uint8_t c=col,n=stride,carry=0u;
        uint8_t *tile=base;
        do{
            /* A single word shift yields the current byte and the
             * carry into the next tile, in the same scanline. */
            uint16_t pair=(uint16_t)*src++<<(8u-shift);
            uint8_t mask=carry|(uint8_t)(pair>>8u);
            carry=(uint8_t)pair;
            if(mask){
                strip->used[c]=1u;
                label_ink(tile+offset,mask,odd);
            }
            ++c;tile+=16u;
        }while(--n);
        if(carry){
            strip->used[c]=1u;
            label_ink(tile+offset,carry,odd);
        }
    }
}
/* Exact shared thin glyphs with fixed HUD cells, plus medium uppercase
 * title only. Direct bounded tile writes avoid bottom-row scrolling and
 * avoid changing the global GBDK font or unrelated preview branches. */
uint8_t st_local_raster_project(const STGame *g,Point *points,uint8_t start,uint8_t end,
    const uint8_t *bits,const uint8_t *quests,uint8_t known,uint8_t scale,uint8_t tracked) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    uint8_t i,q,n=0u;
#ifndef ST_LOCAL_CHART_REFERENCE
    const STSystem *w;
    uint16_t origin_x=(uint16_t)(CX-scaled_delta(home->x,scale));
    uint16_t origin_y=(uint16_t)(CY-scaled_delta(home->y,scale));
#endif
#ifdef ST_LOCAL_CHART_REFERENCE
    for(i=start;i<end;i++){
        const STSystem *w=&g->galaxy.systems[i];
        int16_t x=local_x(home,w,scale),y=local_y(home,w,scale);
        if(x<0 || x>=WIDTH || y<0 || y>=HEIGHT)continue;
#else
    /* Advance the world pointer once per planet, reject offscreen x
     * before projecting y, and reuse the scaled origin. Unsigned wrap
     * maps negative screen coordinates outside the visible rectangle. */
    for(i=start,w=&g->galaxy.systems[start];i<end;i++,++w){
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
    return n;
}
static uint8_t ring_slice(uint8_t *ring,uint8_t radius,uint8_t rx,uint8_t first,uint8_t end){
    uint8_t dy;
    uint16_t limit=square[radius];
    for(dy=first;dy<end;dy++){
        uint16_t remaining=limit-square[dy];
        while(rx && square[rx]>remaining)--rx;
        *ring++=rx;
    }
    return rx;
}
void st_local_raster_ring(uint8_t *ring,uint8_t radius) ST_GAME_BANKED {
    (void)ring_slice(ring,radius,radius,0u,radius+1u);
}
/* The strip has just been zeroed. A ring pixel can only set the low
 * plane. The maximum radius of 42 keeps both endpoints in columns
 * 3..14, within the first 240 bytes. */
static void ring_pixel(Strip *strip,uint8_t x,uint8_t offset){
    uint8_t col=x>>3u;
    strip->used[col]=1u;
    strip->pixels[(uint8_t)(((x&0xf8u)<<1u)+offset)]|=pixel_mask[x&7u];
}
static void strip_base(Strip *strip,uint8_t row,uint8_t radius,const uint8_t *ring){
    uint8_t i,y;
    memset(strip,0,sizeof(*strip));
    if(!row || row==ROWS-1u){
        uint8_t *p=strip->pixels,offset=row?14u:0u;
        for(i=0u;i<COLS;i++,p+=16u)p[offset]=255u;
        memset(strip->used,1,COLS);
    }
    if(radius)for(i=0u,y=row<<3u;i<8u;++i,++y){
        uint8_t dy=y>=CY?y-CY:CY-y;
        if(dy<=radius){
            uint8_t rx=ring[dy];
            ring_pixel(strip,CX-rx,i<<1u);
            ring_pixel(strip,CX+rx,i<<1u);
        }
    }
}
static void strip_arrows(Strip *strip,uint8_t row,const Point *arrow,uint8_t arrows){
    uint8_t i;
#ifndef ST_LOCAL_CHART_REFERENCE
    const uint8_t top=(uint8_t)(row<<3u),end=(uint8_t)(top+8u);
    const Point *p;
#endif
#ifdef ST_LOCAL_CHART_REFERENCE
        for(i=0u;i<arrows;i++)plot(strip,row,arrow[i].x,arrow[i].y,3u);
#else
        for(i=0u,p=arrow;i<arrows;i++,++p)
            if(p->y>=top && p->y<end)plot(strip,row,p->x,p->y,3u);
#endif
}
static void strip_points(Strip *strip,uint8_t row,const Point *points,uint8_t n){
    uint8_t i;
#ifndef ST_LOCAL_CHART_REFERENCE
    const uint8_t top=(uint8_t)(row<<3u),end=(uint8_t)(top+8u);
    const Point *p;
#endif
#ifdef ST_LOCAL_CHART_REFERENCE
        for(i=0u;i<n;i++){
            const Point *p=&points[i];
            uint8_t kind=p->kind&3u;
            if((int16_t)p->y<(int16_t)row*8-5 || p->y>=row*8u+13u)continue;
#else
        for(i=0u,p=points;i<n;i++,++p){
            /* Reject even the largest tracked star outside this strip. */
            if((uint8_t)(p->y+5u-top)>=18u)continue;
            uint8_t kind=p->kind&3u;
            uint8_t reach=(p->kind&POINT_QUEST)?((p->kind&POINT_TRACKED)?5u:4u):kind>1u?1u:0u;
            if((uint8_t)(p->y+reach)<top || p->y>=(uint8_t)(end+reach))continue;
#endif
            plot(strip,row,p->x,p->y,kind);
            if(kind>1u){
                plot(strip,row,p->x-1,p->y,kind);
                plot(strip,row,p->x+1,p->y,kind);
                plot(strip,row,p->x,p->y-1,kind);
                plot(strip,row,p->x,p->y+1,kind);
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
                    plot(strip,row,p->x+k,p->y-3,3u);
                    plot(strip,row,p->x+k,p->y+3,3u);
                    if(k>-3 && k<3){
                        plot(strip,row,p->x-3,p->y+k,3u);
                        plot(strip,row,p->x+3,p->y+k,3u);
                    }
                }
                for(k=-4;k<=4;k++){
                    uint8_t d=(uint8_t)(4-(k<0?-k:k));
                    plot(strip,row,p->x+k,p->y-d,3u);
                    if(d)plot(strip,row,p->x+k,p->y+d,3u);
                }
                if(p->kind&POINT_TRACKED){
                    plot(strip,row,p->x-5,p->y,3u);plot(strip,row,p->x+5,p->y,3u);
                    plot(strip,row,p->x,p->y-5,3u);plot(strip,row,p->x,p->y+5,3u);
                }
            }
#else
            if(p->kind&POINT_QUEST)stamp_quest(strip,row,p);
#endif
        }
}
static void strip_labels(Strip *strip,uint8_t row,const Label *labels,uint8_t label_count){
    uint8_t top=row<<3u;
    /* A seven-pixel label touches this strip only for y in [top-6,top+7].
     * Reject the others before setting up the font mask and shift. */
    for(;label_count;--label_count,++labels)
        if((uint8_t)(labels->y+LABEL_HEIGHT-1u-top)<8u+LABEL_HEIGHT-1u)
            draw_label_rows(strip,row,labels,0u,8u);
}
void st_local_raster_strip(Strip *strip,uint8_t row,uint8_t radius,const uint8_t *ring,
    const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,const Label *labels,uint8_t label_count) ST_GAME_BANKED {
    strip_base(strip,row,radius,ring);
    strip_arrows(strip,row,arrow,arrows);
    strip_points(strip,row,points,n);
    strip_labels(strip,row,labels,label_count);
}
#ifdef ST_LOCAL_PRECACHE_PREVIEW
void st_local_raster_base(Strip *strip,uint8_t row,uint8_t radius,const uint8_t *ring) ST_GAME_BANKED {
    strip_base(strip,row,radius,ring);
}
void st_local_raster_arrows(Strip *strip,uint8_t row,const Point *arrow,uint8_t n) ST_GAME_BANKED {
    strip_arrows(strip,row,arrow,n);
}
void st_local_raster_points(Strip *strip,uint8_t row,const Point *points,uint8_t n) ST_GAME_BANKED {
    strip_points(strip,row,points,n);
}
uint8_t st_local_raster_ring_slice(uint8_t *ring,uint8_t radius,uint8_t rx,uint8_t first,uint8_t end) ST_GAME_BANKED {
    return ring_slice(ring,radius,rx,first,end);
}
void st_local_raster_label_rows(Strip *strip,uint8_t row,const Label *label,uint8_t first,uint8_t end) ST_GAME_BANKED {
    draw_label_rows(strip,row,label,first,end);
}
#endif
