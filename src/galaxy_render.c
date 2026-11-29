/* Original four-color, 8x8 tile glyphs for the Game Boy Color star map.
 * Tile art copyright (C) 2026 Starport Trader contributors.
 * Released under GPL-2.0-or-later with the game.
 */
#ifdef __SDCC
#pragma bank 3
#endif
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "galaxy_render.h"
#include "map_projection.h"
#define TILE_STAR_FAR 208u
#define TILE_STAR_REACHABLE 209u
#define TILE_STAR_TARGET 210u
#define TILE_STAR_HOME 211u
#define TILE_GAUGE_EMPTY 212u
#define TILE_ROUTE_HORIZONTAL 217u
#define TILE_ROUTE_VERTICAL 218u
#define TILE_ROUTE_DOWN 219u
#define TILE_ROUTE_UP 220u
#define TILE_CHART_LEFT 221u
#define TILE_CHART_RIGHT 222u
#define TILE_STAR_WORMHOLE 223u
#define TILE_STAR_BOTH 224u
#define GAUGE_WIDTH 8u
#define GAUGE_STEPS 4u
static const uint8_t map_tiles[64]={
    /* Dim 2x2 distant planet (palette index 1) */
    0,0, 0,0, 0,0, 0x18,0, 0x18,0, 0,0, 0,0, 0,0,
    /* Brighter reachable world, palette index 2 */
    0,0, 0,0, 0,0x18, 0,0x3c, 0,0x3c, 0,0x18, 0,0, 0,0,
    /* Selected target: hollow navigation ring (palette index 3) */
    0x18,0x18, 0x24,0x24, 0x42,0x42, 0x81,0x81,
    0x81,0x81, 0x42,0x42, 0x24,0x24, 0x18,0x18,
    /* Home ship: filled diamond (palette index 3) */
    0,0, 0x18,0x18, 0x3c,0x3c, 0x7e,0x7e,
    0x7e,0x7e, 0x3c,0x3c, 0x18,0x18, 0,0
};
static const uint8_t chart_tiles[8u*16u]={
    /* Dashes for a 2bpp tile-map route overlay. */
    0,0, 0,0, 0,0, 0,0x66, 0,0, 0,0, 0,0, 0,0,
    0,0, 0,0x10, 0,0x10, 0,0, 0,0, 0,0x10, 0,0x10, 0,0,
    0,0, 0,0x40, 0,0x20, 0,0, 0,0, 0,0x04, 0,0x02, 0,0,
    0,0, 0,0x02, 0,0x04, 0,0, 0,0, 0,0x20, 0,0x40, 0,0,
    /* Side rails. */
    0x01,0, 0x01,0, 0x01,0, 0x05,0, 0x01,0, 0x01,0, 0x01,0, 0x01,0,
    0x80,0, 0x80,0, 0x80,0, 0xa0,0, 0x80,0, 0x80,0, 0x80,0, 0x80,0,
    /* Wormhole target and a ring plus center for overlapping projections. */
    0x18,0x18, 0x24,0x24, 0x40,0x42, 0x18,0x81,
    0x18,0x81, 0x02,0x42, 0x24,0x24, 0x18,0x18,
    0x18,0x18, 0x24,0x24, 0x42,0x42, 0x99,0x99,
    0x99,0x99, 0x42,0x42, 0x24,0x24, 0x18,0x18
};
/* Repeating two-color segments with one-quarter fill increments. */
static const uint8_t gauge_tiles[5u*16u]={
    0,0, 0,0, 0x7e,0, 0,0, 0,0, 0x7e,0, 0,0, 0,0,
    0,0, 0,0, 0x7e,0, 0x40,0x40, 0,0x40, 0x7e,0, 0,0, 0,0,
    0,0, 0,0, 0x7e,0, 0x70,0x70, 0,0x70, 0x7e,0, 0,0, 0,0,
    0,0, 0,0, 0x7e,0, 0x7c,0x7c, 0,0x7c, 0x7e,0, 0,0, 0,0,
    0,0, 0,0, 0x7e,0, 0x7e,0x7e, 0,0x7e, 0x7e,0, 0,0, 0,0
};
static void mark(const STSystem *system,uint8_t tile){
    set_bkg_tile_xy(st_map_column(system),st_map_row(system),tile);
}

static void draw_route(const STSystem *from,const STSystem *to){
    int8_t x=(int8_t)st_map_column(from),y=(int8_t)st_map_row(from);
    int8_t finish_x=(int8_t)st_map_column(to),finish_y=(int8_t)st_map_row(to);
    int8_t dx=(int8_t)(finish_x-x),dy=(int8_t)(finish_y-y);
    int8_t step_x=dx<0 ? -1 : 1,step_y=dy<0 ? -1 : 1;
    int8_t error;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    error=(int8_t)(dx-dy);
    while(x!=finish_x || y!=finish_y){
        int8_t twice=(int8_t)(2*error);
        uint8_t horizontal=(uint8_t)(twice>-dy);
        uint8_t vertical=(uint8_t)(twice<dx);
        uint8_t tile;
        if(horizontal){x+=step_x;error-=dy;}
        if(vertical){y+=step_y;error+=dx;}
        if(x==finish_x && y==finish_y)break;
        if(horizontal && vertical)tile=step_x==step_y ? TILE_ROUTE_DOWN : TILE_ROUTE_UP;
        else tile=horizontal ? TILE_ROUTE_HORIZONTAL : TILE_ROUTE_VERTICAL;
        set_bkg_tile_xy((uint8_t)x,(uint8_t)y,tile);
    }
}

void st_draw_galaxy_map(const STGame *g,uint8_t selected) ST_RENDER_BANKED {
    const STSystem *home=&g->galaxy.systems[g->current];
    uint8_t i,routes=0;
    uint8_t show_target=selected<ST_SYSTEMS && selected!=g->current;
    uint8_t valid=st_map_is_reachable(g,selected);
    set_bkg_data(TILE_STAR_FAR,4u,map_tiles);
    set_bkg_data(TILE_ROUTE_HORIZONTAL,8u,chart_tiles);
    gotoxy(0,2);printf("GALAXY NAVIGATOR");
    set_bkg_tile_xy(0,3,TILE_STAR_HOME);
    gotoxy(1,3);printf("Here");
    set_bkg_tile_xy(6,3,TILE_STAR_REACHABLE);
    gotoxy(7,3);printf("Range");
    set_bkg_tile_xy(13,3,TILE_STAR_TARGET);
    gotoxy(14,3);printf("Target");
    fill_bkg_rect(0,ST_MAP_Y0,1,ST_MAP_ROWS,TILE_CHART_LEFT);
    fill_bkg_rect(19,ST_MAP_Y0,1,ST_MAP_ROWS,TILE_CHART_RIGHT);
    /* Render distant stars first. Give reachable planets priority when
     * multiple systems fall in the same 8x8 coarse projection cell.
     */
    for(i=0;i<ST_SYSTEMS;i++){
        if(i==g->current || (show_target && i==selected))continue;
        mark(&g->galaxy.systems[i],TILE_STAR_FAR);
    }
    if(valid)draw_route(home,&g->galaxy.systems[selected]);
    for(i=0;i<ST_SYSTEMS;i++){
        if(!st_map_is_reachable(g,i))continue;
        ++routes;
        if(i!=selected)mark(&g->galaxy.systems[i],TILE_STAR_REACHABLE);
    }
    mark(home,TILE_STAR_HOME);
    gotoxy(0,13);printf("Routes:%u  F:%u/%u",(unsigned)routes,
                        (unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    if(show_target){
        const STSystem *dest=&g->galaxy.systems[selected];
        uint8_t wormhole=st_is_wormhole_route(&g->galaxy,g->current,selected);
        uint8_t overlap=st_map_column(home)==st_map_column(dest) &&
                        st_map_row(home)==st_map_row(dest);
        mark(dest,overlap ? TILE_STAR_BOTH : (wormhole ? TILE_STAR_WORMHOLE : TILE_STAR_TARGET));
        gotoxy(0,14);printf("%s",st_system_names[selected]);
        gotoxy(0,15);
        if(!valid){
            printf("Fuel needed:%u",(unsigned)st_travel_distance(home,dest));
            gotoxy(0,16);printf("OUT OF RANGE");
        }else if(wormhole)printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t fuel_cost=st_travel_distance(home,dest);
            printf("Fuel:%u  Left:%u",(unsigned)fuel_cost,(unsigned)(g->fuel-fuel_cost));
        }
        if(valid){gotoxy(0,16);printf("A: WARP  B: BACK");}
        gotoxy(0,17);printf("%s",valid ? "UP/DN: NEXT PLANET" :
                                   (routes ? "UP/DN MOVE  B BACK" : "B: BACK"));
    }else{
        gotoxy(0,14);printf("NO ROUTES IN RANGE");
        gotoxy(0,17);printf("B: BACK");
    }
}

static void draw_gauge(uint8_t row,uint16_t value,uint16_t capacity){
    uint8_t tiles[GAUGE_WIDTH],i;
    uint8_t filled=0;
    if(capacity){
        if(value>capacity)value=capacity;
        filled=(uint8_t)((value*(GAUGE_WIDTH*GAUGE_STEPS)+capacity/2u)/capacity);
    }
    for(i=0;i<GAUGE_WIDTH;i++){
        uint8_t segments=filled>GAUGE_STEPS ? GAUGE_STEPS : filled;
        tiles[i]=(uint8_t)(TILE_GAUGE_EMPTY+segments);
        filled-=segments;
    }
    set_bkg_tiles(12u,row,GAUGE_WIDTH,1u,tiles);
}

void st_draw_ship_gauges(const STGame *g) ST_RENDER_BANKED {
    set_bkg_data(TILE_GAUGE_EMPTY,5u,gauge_tiles);
    draw_gauge(4u,st_game_hold(g),st_game_cargo_bays(g));
    draw_gauge(5u,g->fuel,st_game_fuel_tanks(g));
    draw_gauge(6u,g->hull,st_shiptypes[g->ship_type].hull_strength);
}
