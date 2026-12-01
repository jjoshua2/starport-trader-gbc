/* Original-inspired short-range chart at two or three pixels per parsec.
 * Independent native raster, no path solver, no save writes.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 19
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "local_chart.h"
#include "map_projection.h"
#include "ui_colors.h"

#define COLS 18u
#define ROWS 12u
#define WIDTH 144
#define HEIGHT 96
#define CX 72
#define CY 48
#define CHART_X 8
#define CHART_Y 16
#define CURSOR 39u
#define HOME_SPRITE 38u
#define CURSOR_TILE 255u
#define HOME_TILE 254u
#define BLANK_TILE (COLS*ROWS)
/* BG bank 1: sparse 216-tile raster plus one shared blank tile.
 * Two independent OBJ tiles for the green origin and white selection.
 * Strip pixels/dirty columns and compact point arrays are stack-local. */
typedef struct {uint8_t x,y,kind;} Point;
typedef struct {uint8_t pixels[COLS*16u],used[COLS];} Strip;
#define POINT_QUEST 4u
#define POINT_TRACKED 8u
static const palette_color_t text_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t plot_ink[4]={
    RGB(1,4,9),RGB(13,17,23),RGB(10,29,31),RGB(31,26,9)
};
static const palette_color_t cursor_ink[4]={
    RGB(1,4,9),RGB(18,19,20),RGB(25,26,27),RGB(31,31,29)
};
static const uint8_t cursor_tile[16]={
    0xe7,0xe7,0x81,0x81,0x80,0x80,0,0,0,0,0x01,0x01,0x81,0x81,0xe7,0xe7
};
static const palette_color_t home_ink[4]={
    RGB(1,4,9),RGB(6,14,9),RGB(11,23,13),RGB(15,31,17)
};
static const uint8_t home_tile[16]={
    0,0,0,0,0x08,0x08,0x1c,0x1c,0x3e,0x3e,0x1c,0x1c,0x08,0x08,0,0
};
static const uint8_t blank_tile[16]={0};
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
static void plot(Strip *strip,uint8_t row,int16_t x,int16_t y,uint8_t color){
    int16_t local=y-(int16_t)(row*8u);
    uint8_t *p,mask,col;
    if(x<0 || x>=WIDTH || local<0 || local>=8)return;
    col=(uint8_t)x>>3u;
    strip->used[col]=1u;
    p=strip->pixels+((uint16_t)col<<4u)+((uint8_t)local<<1u);
    mask=pixel_mask[(uint8_t)x&7u];
    p[0]=(uint8_t)((p[0]&~mask)|((color&1u)?mask:0u));
    p[1]=(uint8_t)((p[1]&~mask)|((color&2u)?mask:0u));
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
static void publish_strip(Strip *strip,uint8_t row){
    uint8_t i=0u,start,base=(uint8_t)(row*COLS);
    VBK_REG=VBK_ATTRIBUTES;
    while(i<COLS){
        if(!strip->used[i]){strip->used[i++]=BLANK_TILE;continue;}
        start=i;
        do{strip->used[i]=(uint8_t)(base+i);++i;}
        while(i<COLS && strip->used[i]);
        set_bkg_data((uint8_t)(base+start),(uint8_t)(i-start),strip->pixels+((uint16_t)start<<4u));
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u+row,COLS,1u,strip->used);
    fill_bkg_rect_attributes(1u,2u+row,COLS,1u,0x0eu);
}
static uint8_t make_arrow(const STSystem *home,const STSystem *w,Point *arrow,uint8_t scale){
    int16_t dx=(int16_t)w->x-home->x,dy=(int16_t)w->y-home->y;
    uint8_t ax=(uint8_t)(dx<0?-dx:dx),ay=(uint8_t)(dy<0?-dy:dy);
    uint8_t span=ax>ay?ax:ay,n=0u,i,len;
    if(!span)return 0u;
    len=span>=12u?24u:(uint8_t)(span*scale);
    if(len>24u)len=24u;
    /* Straight bearing, not a path or next-hop suggestion. */
    for(i=6u;i<=len;i++){
        arrow[n].x=(uint8_t)(CX+(dx*i)/span);
        arrow[n].y=(uint8_t)(CY+(dy*i)/span);
        ++n;
    }
    if(n){
        uint8_t shaft=n;
        /* Use actual preceding shaft pixels for a symmetric arrowhead. */
        for(i=1u;i<=3u && i<shaft;i++){
            const Point *back=&arrow[shaft-1u-i];
            arrow[n].x=(uint8_t)(back->x+(ax>=ay?0:i));
            arrow[n++].y=(uint8_t)(back->y+(ax>=ay?i:0));
            arrow[n].x=(uint8_t)(back->x-(ax>=ay?0:i));
            arrow[n++].y=(uint8_t)(back->y-(ax>=ay?i:0));
        }
    }
    return n;
}
void st_hide_local_chart(void) ST_GAME_BANKED {
    hide_sprite(CURSOR);
    hide_sprite(HOME_SPRITE);
    HIDE_SPRITES;
}
void st_move_local_target(const STGame *g,uint8_t selected) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    uint8_t valid=st_map_is_reachable(g,selected),scale=local_scale(g);
    int16_t x,y;
    hide_sprite(CURSOR);
    fill_bkg_rect(0u,14u,20u,4u,0u);
    gotoxy(0u,14u);
    if(valid){
        const STSystem *dest=&g->galaxy.systems[selected];
        printf("%s",st_system_names[selected]);
        if(track_valid(g,selected))printf(" QUEST");
        x=local_x(home,dest,scale);y=local_y(home,dest,scale);
        if(x>=4 && x<WIDTH-4 && y>=4 && y<HEIGHT-4)
            move_sprite(CURSOR,(uint8_t)(CHART_X+x+4),(uint8_t)(CHART_Y+y+12));
        gotoxy(0u,15u);
        if(st_is_wormhole_route(&g->galaxy,g->current,selected))
            printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t cost=st_travel_distance(home,dest);
            printf("Fuel:%u Left:%u",(unsigned)cost,(unsigned)(g->fuel-cost));
        }
        gotoxy(0u,16u);printf("A WARP  B: MAP");
    }else{
        printf("NO ROUTES IN RANGE");
        gotoxy(0u,16u);printf("B: MAP");
    }
    gotoxy(0u,17u);printf("U/D NEXT ST: MAP");
    st_ui_color_row(14u,valid?ST_UI_HEADING:ST_UI_INFO);
}
void st_draw_local_chart(const STGame *g,uint8_t selected,uint8_t tracked) ST_GAME_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    Point points[ST_SYSTEMS],arrow[31];
    Strip strip;
    uint8_t bits[ST_MAP_REACHABLE_BYTES],ring[43];
    uint8_t quests[ST_MAP_QUEST_MAX],known=st_map_quest_targets(g,quests),q;
    uint8_t scale=local_scale(g),i,n=0u,arrows=0u,row,dy,rx;
    uint8_t radius=g->fuel>20u?40u:(uint8_t)(scale*g->fuel);
    if(radius>42u)radius=42u;
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,text_ink);
    set_bkg_palette(6u,1u,plot_ink);
    fill_bkg_rect(0u,0u,20u,2u,0u);
    gotoxy(0u,0u);printf("LOCAL CHART");
    gotoxy(14u,0u);printf("QUEST");
    gotoxy(0u,1u);
    if(track_valid(g,tracked)){
        const STSystem *goal=&g->galaxy.systems[tracked];
        printf("Track: %s %upc",st_system_names[tracked],(unsigned)st_travel_distance(home,goal));
        arrows=make_arrow(home,goal,arrow,scale);
    }else printf("Fuel range: %u pc",(unsigned)g->fuel);
    st_ui_color_row(0u,ST_UI_HEADING);
    fill_bkg_rect_attributes(14u,0u,6u,1u,6u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(1u,ST_UI_INFO);
    st_map_reachable_set(g,bits);
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *w=&g->galaxy.systems[i];
        int16_t x=local_x(home,w,scale),y=local_y(home,w,scale);
        if(x<0 || x>=WIDTH || y<0 || y>=HEIGHT)continue;
        points[n].x=(uint8_t)x;points[n].y=(uint8_t)y;
        points[n].kind=i==g->current?2u:((bits[i>>3]&(1u<<(i&7u)))?2u:1u);
        for(q=0u;q<known;q++)if(quests[q]==i){
            points[n].kind|=POINT_QUEST;
            if(i==tracked)points[n].kind|=POINT_TRACKED;
            break;
        }
        ++n;
    }
    rx=radius;
    for(dy=0u;dy<=radius;dy++){
        while(rx && square[rx]+square[dy]>square[radius])--rx;
        ring[dy]=rx;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(BLANK_TILE,1u,blank_tile);
    VBK_REG=VBK_TILES;
    for(row=0u;row<ROWS;row++){
        uint8_t y;
        memset(&strip,0,sizeof(strip));
        if(radius)for(y=row*8u;y<row*8u+8u;y++){
            dy=(uint8_t)(y>=CY?y-CY:CY-y);
            if(dy<=radius){
                plot(&strip,row,CX-ring[dy],y,1u);
                plot(&strip,row,CX+ring[dy],y,1u);
            }
        }
        for(i=0u;i<arrows;i++)plot(&strip,row,arrow[i].x,arrow[i].y,3u);
        for(i=0u;i<n;i++){
            const Point *p=&points[i];
            uint8_t kind=p->kind&3u;
            if((int16_t)p->y<(int16_t)row*8-4 || p->y>=row*8u+12u)continue;
            plot(&strip,row,p->x,p->y,kind);
            if(kind>1u){
                plot(&strip,row,p->x-1,p->y,kind);
                plot(&strip,row,p->x+1,p->y,kind);
                plot(&strip,row,p->x,p->y-1,kind);
                plot(&strip,row,p->x,p->y+1,kind);
            }
            if(kind==1u){
                plot(&strip,row,p->x+1,p->y,1u);
                plot(&strip,row,p->x,p->y+1,1u);
                plot(&strip,row,p->x+1,p->y+1,1u);
            }
            /* Three-pixel gold corner brackets, not isolated dots.
             * Preserve the cyan/dim center as the actual range cue. */
            if(p->kind&POINT_QUEST){
                plot(&strip,row,p->x-3,p->y-3,3u);plot(&strip,row,p->x+3,p->y-3,3u);
                plot(&strip,row,p->x-3,p->y+3,3u);plot(&strip,row,p->x+3,p->y+3,3u);
                plot(&strip,row,p->x-2,p->y-3,3u);plot(&strip,row,p->x+2,p->y-3,3u);
                plot(&strip,row,p->x-2,p->y+3,3u);plot(&strip,row,p->x+2,p->y+3,3u);
                plot(&strip,row,p->x-3,p->y-2,3u);plot(&strip,row,p->x+3,p->y-2,3u);
                plot(&strip,row,p->x-3,p->y+2,3u);plot(&strip,row,p->x+3,p->y+2,3u);
                if(p->kind&POINT_TRACKED){
                    plot(&strip,row,p->x-4,p->y,3u);plot(&strip,row,p->x+4,p->y,3u);
                    plot(&strip,row,p->x,p->y-4,3u);plot(&strip,row,p->x,p->y+4,3u);
                }
            }
        }
        publish_strip(&strip,row);
    }
    VBK_REG=VBK_TILES;
    for(i=0u;i<40u;i++)hide_sprite(i);
    SPRITES_8x8;
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(CURSOR_TILE,1u,cursor_tile);
    set_sprite_data(HOME_TILE,1u,home_tile);
    VBK_REG=VBK_TILES;
    set_sprite_palette(6u,1u,home_ink);
    set_sprite_tile(HOME_SPRITE,HOME_TILE);
    set_sprite_prop(HOME_SPRITE,S_BANK|6u);
    move_sprite(HOME_SPRITE,CHART_X+CX+4,CHART_Y+CY+12);
    set_sprite_palette(7u,1u,cursor_ink);
    set_sprite_tile(CURSOR,CURSOR_TILE);
    set_sprite_prop(CURSOR,S_BANK|7u);
    SHOW_SPRITES;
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
