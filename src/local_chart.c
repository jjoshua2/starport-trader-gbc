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
#include "ui_font_tiles.h"
#include "local_chart_font.h"

#define COLS 18u
#define ROWS 14u
#define WIDTH 144
#define HEIGHT 112
#define CX 72
#define CY 56
#define CHART_X 8
#define CHART_Y 16
#define CURSOR 39u
#define HOME_SPRITE 38u
#define CURSOR_TILE 255u
#define HOME_TILE 254u
#define BLANK_TILE (COLS*ROWS)
#define RAIL_TILE (BLANK_TILE+1u)
#define FOOTER_ROW (2u+ROWS)
#define LABEL_MAX 16u
#define LABEL_HEIGHT 7u
#define LOCAL_THIN_BASE 96u
#define LOCAL_HEADING_BASE 191u
/* Bank 0 local HUD only: do not replace global ASCII glyphs 0..94.
 * Bank 1 owns the chart raster. Other pages retain their normal fonts. */
/* BG bank 1: sparse 252-tile raster, one shared blank tile and a rail.
 * Two independent OBJ tiles for the green origin and white selection.
 * Strip pixels/dirty columns and compact point arrays are stack-local. */
typedef struct {uint8_t x,y,kind,world;} Point;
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
static const palette_color_t cursor_ink[4]={
    RGB(1,4,9),RGB(18,19,20),RGB(25,26,27),RGB(31,31,29)
};
/* One white downward pointer above the manually chosen planet.
 * Never a second square/bracket that resembles a quest marker. */
static const uint8_t cursor_tile[16]={
    0x3e,0x3e,0x1c,0x1c,0x08,0x08,0,0,0,0,0,0,0,0,0,0
};
static const palette_color_t home_ink[4]={
    RGB(1,4,9),RGB(6,14,9),RGB(11,23,13),RGB(15,31,17)
};
static const uint8_t home_tile[16]={
    0,0,0,0,0x08,0x08,0x1c,0x1c,0x3e,0x3e,0x1c,0x1c,0x08,0x08,0,0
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
static uint8_t overlaps(int16_t x,int16_t y,int16_t w,int16_t h,
                         int16_t ax,int16_t ay,int16_t aw,int16_t ah){
    return x<ax+aw && ax<x+w && y<ay+ah && ay<y+h;
}
/* Labels move; stars never do. Reserve actual marker/white cursor
 * bounds, the bearing indicator and previously placed text. If none
 * of four positions fits, omit the label (name remains in the HUD). */
static uint8_t fit_label(const Point *points,uint8_t n,const Point *arrow,uint8_t arrows,
                          const Label *labels,uint8_t count,int16_t x,int16_t y,uint8_t width){
    uint8_t i;
    if(x<2 || y<2 || x+width>WIDTH-2 || y+LABEL_HEIGHT>HEIGHT-2)return 0u;
    for(i=0u;i<n;i++){
        const Point *p=&points[i];
        uint8_t margin=(p->kind&3u)==1u && !(p->kind&POINT_QUEST)?2u:5u;
        if(overlaps(x-1,y-1,width+2u,LABEL_HEIGHT+2u,(int16_t)p->x-margin,
            (int16_t)p->y-margin,2u*margin+1u,2u*margin+1u))return 0u;
    }
    for(i=0u;i<arrows;i++)if(overlaps(x-1,y-1,width+2u,LABEL_HEIGHT+2u,
        arrow[i].x,arrow[i].y,1,1))return 0u;
    for(i=0u;i<count;i++)if(overlaps(x-1,y-1,width+2u,LABEL_HEIGHT+2u,
        labels[i].x,labels[i].y,labels[i].width,LABEL_HEIGHT))return 0u;
    return 1u;
}
static const uint8_t *label_glyph(uint8_t ch){
    if(ch>='A' && ch<='Z')return label_font[ch-'A'];
    if(ch>='a' && ch<='z')return label_font[26u+ch-'a'];
    return label_font[0u];
}
static uint8_t label_width(const char *name){
    uint8_t width=0u;
    while(*name)width+=(uint8_t)(label_glyph((uint8_t)*name++)[0]+1u);
    return width?width-1u:0u;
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
        width=label_width(st_system_names[p->world]);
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
/* Blend a whole glyph row into at most two tile bytes, rather than
 * re-running the clipped point plotter for every individual lit pixel.
 * make_labels has already checked the full rectangle and map bounds. */
static void label_mask(Strip *strip,uint8_t col,uint8_t offset,uint8_t mask,uint8_t ink){
    uint8_t *p;
    if(!mask)return;
    strip->used[col]=1u;
    p=strip->pixels+((uint16_t)col<<4u)+offset;
    if(ink&1u)p[0]|=mask;else p[0]&=(uint8_t)~mask;
    if(ink&2u)p[1]|=mask;else p[1]&=(uint8_t)~mask;
}
static void draw_label(Strip *strip,uint8_t row,const Label *label){
    uint8_t r,start=0u,stop=LABEL_HEIGHT,x=label->x,top=row*8u;
    const char *name=st_system_names[label->world];
    if(label->y+LABEL_HEIGHT<=top || label->y>=top+8u)return;
    if(label->y<top)start=top-label->y;
    if(label->y+stop>top+8u)stop=top+8u-label->y;
    while(*name){
        const uint8_t *glyph=label_glyph((uint8_t)*name++);
        uint8_t col=x>>3u,shift=x&7u,offset=(uint8_t)((label->y+start-top)*2u);
        for(r=start;r<stop;r++,offset+=2u){
            uint8_t bits=glyph[r+1u];
            if(!bits)continue;
            label_mask(strip,col,offset,bits>>shift,label->ink);
            if(shift && shift+glyph[0]>8u)
                label_mask(strip,col+1u,offset,(uint8_t)(bits<<(8u-shift)),label->ink);
        }
        x+=glyph[0]+1u;
    }
}
/* Exact shared thin glyphs with fixed HUD cells, plus medium uppercase
 * title only. Direct bounded tile writes avoid bottom-row scrolling and
 * avoid changing the global GBDK font or unrelated preview branches. */
static void local_text(uint8_t x,uint8_t row,const char *value,uint8_t heading){
    uint8_t tiles[20],n=0u;
    while(*value && n<20u-x){
        uint8_t ch=(uint8_t)*value++;
        if(ch<' ' || ch>126u)ch='?';
        tiles[n++]=heading && ch>='A' && ch<='Z'?
            LOCAL_HEADING_BASE+ch-'A':LOCAL_THIN_BASE+ch-' ';
    }
    VBK_REG=VBK_TILES;
    if(n)set_bkg_tiles(x,row,n,1u,tiles);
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
    char buf[22];
    hide_sprite(CURSOR);
    fill_bkg_rect(0u,FOOTER_ROW,20u,2u,0u);
    if(valid){
        const STSystem *dest=&g->galaxy.systems[selected];
        sprintf(buf,"%s%s",track_valid(g,selected)?"*":"",st_system_names[selected]);
        local_text(0u,FOOTER_ROW,buf,0u);
        x=local_x(home,dest,scale);y=local_y(home,dest,scale);
        if(x>=4 && x<WIDTH-4 && y>=4 && y<HEIGHT-4)
            move_sprite(CURSOR,(uint8_t)(CHART_X+x+4),(uint8_t)(CHART_Y+y+12));
        if(st_is_wormhole_route(&g->galaxy,g->current,selected))
            sprintf(buf,"WH %ucr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t cost=st_travel_distance(home,dest);
            sprintf(buf,"%upc %uL",(unsigned)cost,(unsigned)(g->fuel-cost));
        }
        local_text(11u,FOOTER_ROW,buf,0u);
        local_text(0u,17u,"U/D Pick A:Go B:Map",0u);
    }else{
        local_text(0u,FOOTER_ROW,"NO ROUTES IN RANGE",0u);
        local_text(0u,17u,"B: MAP",0u);
    }
    st_ui_color_row(FOOTER_ROW,valid?ST_UI_HEADING:ST_UI_INFO);
    st_ui_color_row(17u,ST_UI_INFO);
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
    uint8_t radius=g->fuel>20u?40u:(uint8_t)(scale*g->fuel);
    if(radius>42u)radius=42u;
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,text_ink);
    set_bkg_palette(6u,1u,plot_ink);
    VBK_REG=VBK_TILES;
    set_bkg_data(LOCAL_THIN_BASE,95u,ui_font_tiles);
    set_bkg_data(LOCAL_HEADING_BASE,26u,ui_heading_tiles);
    fill_bkg_rect(0u,0u,20u,2u,0u);
    local_text(0u,0u,"NAV / LOCAL",1u);
    sprintf(buf,"%u/%upc",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    local_text(12u,0u,buf,0u);
    if(track_valid(g,tracked)){
        const STSystem *goal=&g->galaxy.systems[tracked];
        sprintf(buf,"Goal: %s",st_system_names[tracked]);
        local_text(0u,1u,buf,0u);
        sprintf(buf,"%u pc",(unsigned)st_travel_distance(home,goal));
        local_text(14u,1u,buf,0u);
        arrows=make_arrow(home,goal,arrow,scale,radius);
    }else if(known){
        local_text(0u,1u,"Cyan:warp",0u);
        local_text(10u,1u,"Gold:quest",0u);
    }else local_text(0u,1u,"Cyan: in range",0u);
    st_ui_color_row(0u,ST_UI_HEADING);
    fill_bkg_rect_attributes(12u,0u,8u,1u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
    st_ui_color_row(1u,track_valid(g,tracked)?ST_UI_CAUTION:ST_UI_INFO);
    if(known && !track_valid(g,tracked)){
        fill_bkg_rect_attributes(10u,1u,10u,1u,ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }
    st_map_reachable_set(g,bits);
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *w=&g->galaxy.systems[i];
        int16_t x=local_x(home,w,scale),y=local_y(home,w,scale);
        if(x<0 || x>=WIDTH || y<0 || y>=HEIGHT)continue;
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
    label_count=make_labels(points,n,arrow,arrows,labels);
    rx=radius;
    for(dy=0u;dy<=radius;dy++){
        while(rx && square[rx]+square[dy]>square[radius])--rx;
        ring[dy]=rx;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(BLANK_TILE,1u,blank_tile);
    set_bkg_data(RAIL_TILE,1u,rail_tile);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,2u,1u,ROWS,RAIL_TILE);
    fill_bkg_rect(19u,2u,1u,ROWS,RAIL_TILE);
    fill_bkg_rect_attributes(0u,2u,1u,ROWS,0x0eu);
    fill_bkg_rect_attributes(19u,2u,1u,ROWS,0x2eu);
    VBK_REG=VBK_TILES;
    for(row=0u;row<ROWS;row++){
        uint8_t y;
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
        for(i=0u;i<label_count;i++)draw_label(&strip,row,&labels[i]);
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
