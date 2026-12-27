/* Original four-color, 8x8 tile glyphs for the Game Boy Color star map.
 * Tile art copyright (C) 2026 Starport Trader contributors.
 * Released under GPL-2.0-or-later with the game.
 */
#ifdef __SDCC
#pragma bank 3
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "interaction_profile.h"

#include "galaxy_render.h"
#include "map_projection.h"
#include "menu_motion.h"
#include "departure_guidance.h"
#include "experiment.h"
#include "trade_screen.h"
#include "port_ui.h"
#include "ui_colors.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_explore.h"
#endif
#include "ui_text_row.h"
#include "ui_controls.h"
#include "console_art.h"
#include "trade_render.h"
#include "navigator_plate.h"
#define TILE_TECH_SHADE 204u /* low/high far, low/high reachable */
#define TILE_STAR_FAR 208u
#define TILE_STAR_REACHABLE 209u
#define TILE_STAR_TARGET 210u
#define TILE_STAR_HOME 211u
#define TILE_ROUTE_HORIZONTAL 217u
#define TILE_ROUTE_VERTICAL 218u
#define TILE_ROUTE_DOWN 219u
#define TILE_ROUTE_UP 220u
#define TILE_CHART_LEFT 221u
#define TILE_CHART_RIGHT 222u
#define TILE_STAR_WORMHOLE 223u
#define TILE_STAR_BOTH 224u
#define TILE_TRACKED 225u /* gold corners and center: actual tracked world */
/* Console Q glyph is a known quest destination, not a range assertion. */
#define TILE_QUEST ('Q'-' ')
/* Bank 3 holds two 162-byte chart planes. Free the 41-byte packed
 * ordinary WRAM allocation by keeping raw base tiles next to the existing
 * technology codes. Reference builds retain the original packed base. */
#define MAP_CELLS (ST_MAP_ROWS*ST_MAP_COLUMNS)
#if defined(ST_MAP_CACHE_REFERENCE) || defined(ST_MAP_RAW_REFERENCE)
static uint8_t map_base[(MAP_CELLS+3u)/4u];
#endif
static uint8_t map_view;
#ifdef ST_MAP_VISIT_CACHE
/* The existing bank-3 planes are private to this renderer. Keep only
 * exact current world/fuel, range count and which planes are populated.
 * Galaxy creation/load and successful travel reset them explicitly. */
#define VISIT_ROUTE 1u
#define VISIT_TECH 2u
static uint8_t visit_valid,visit_world,visit_fuel,visit_routes;
void st_map_visit_reset(void) ST_RENDER_BANKED {visit_valid=0u;}
#endif
void st_map_view_reset(void) ST_RENDER_BANKED {map_view=ST_MAP_VIEW_ROUTE;}
uint8_t st_map_view_next(uint8_t jump,uint8_t jump_ready) ST_RENDER_BANKED {
    /* Preserve the first SELECT as a direct singularity shortcut when ready. */
    if(jump){map_view=ST_MAP_VIEW_TECH;return 0u;}
    if(map_view==ST_MAP_VIEW_ROUTE && jump_ready)return 1u;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(map_view==ST_MAP_VIEW_TECH)map_view=ST_MAP_VIEW_EXPLORE;
    else map_view=map_view==ST_MAP_VIEW_EXPLORE?ST_MAP_VIEW_ROUTE:ST_MAP_VIEW_TECH;
#else
    map_view=map_view==ST_MAP_VIEW_TECH?ST_MAP_VIEW_ROUTE:ST_MAP_VIEW_TECH;
#endif
    return 0u;
}
#if defined(ST_MAP_CACHE_REFERENCE) || defined(ST_MAP_RAW_REFERENCE)
static const uint8_t base_tiles[4]={0u,TILE_STAR_FAR,TILE_STAR_REACHABLE,TILE_STAR_HOME};
#endif
/* All seven custom background palettes share the chart's space color.
 * Unchanged 2bpp shapes remain legible without color perception. */
#define CHART_SPACE RGB(1,4,9)
static const palette_color_t map_palettes[7][4]={
    {CHART_SPACE,RGB(3,6,14),RGB(6,10,20),RGB(15,19,25)}, /* dust, distant worlds */
    {CHART_SPACE,RGB(4,14,17),RGB(8,25,28),RGB(19,31,31)},   /* reachable */
    {CHART_SPACE,RGB(12,16,19),RGB(22,26,28),RGB(31,31,29)}, /* selected */
    {CHART_SPACE,RGB(6,14,9),RGB(11,23,13),RGB(15,31,17)},   /* home */
    {CHART_SPACE,RGB(5,9,17),RGB(12,19,29),RGB(21,26,31)},   /* route */
    {CHART_SPACE,RGB(12,7,19),RGB(22,13,29),RGB(29,22,31)},   /* wormhole */
    {CHART_SPACE,RGB(15,10,3),RGB(25,18,5),RGB(31,26,9)}     /* quest */
};
/* Tile indices 208..225. No gauge tiles are used in the chart. */
static const uint8_t chart_palette[]={1,2,3,4,0,0,0,0,0,5,5,5,5,1,1,6,3,7};
/* Four hues, two foreground shades each: all eight public tech
 * levels fit without extra symbols, labels or a government legend.
 * Reachability remains the original small-square/larger-diamond shape.
 * Gray denotes overlapping worlds whose levels disagree. */
static const palette_color_t tech_palettes[5][4]={
    {CHART_SPACE,RGB(19,10,5),RGB(24,15,9),RGB(31,23,19)}, /* T0–1 */
    {CHART_SPACE,RGB(7,17,9),RGB(13,24,14),RGB(22,31,21)}, /* T2–3 */
    {CHART_SPACE,RGB(5,15,23),RGB(9,21,28),RGB(21,28,31)}, /* T4–5 */
    {CHART_SPACE,RGB(15,9,22),RGB(24,14,29),RGB(31,24,31)}, /* T6–7 */
    {CHART_SPACE,RGB(10,12,15),RGB(16,19,23),RGB(23,26,29)}
};
#define SHADE_FAR(a,b) 0,0,0,0,0,0,a,b,a,b,0,0,0,0,0,0
#define SHADE_NEAR(a,b,c,d) 0,0,0,0,a,b,c,d,c,d,a,b,0,0,0,0
static const uint8_t tech_tiles[4u*16u]={
    SHADE_FAR(0x18,0),SHADE_FAR(0x18,0x18),
    SHADE_NEAR(0x18,0,0x3c,0),SHADE_NEAR(0x18,0x18,0x3c,0x3c)
};
#undef SHADE_FAR
#undef SHADE_NEAR
static uint8_t chart_index(uint8_t x,uint8_t y);
#ifdef ST_MAP_NAV_REFERENCE
#define MAP_CELL(system) chart_index(st_map_column(system),st_map_row(system))
#else
#define MAP_CELL(system) st_map_cell(system)
#endif
/* Reuse the original chart buffer, first as cell kind + technology,
 * then as attributes. Only one 18-byte temporary tile row is needed.
 * Reference per-draw scan. Respect reachable-star collision priority. */
#ifdef ST_MAP_CACHE_REFERENCE
static void color_tech_layer(const STGame *g,uint8_t *chart,const uint8_t *bits){
    uint8_t i;
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *s=&g->galaxy.systems[i];
        uint8_t idx=MAP_CELL(s),old=chart[idx],code,near;
        if(!(old&0x80u))continue;
        near=(uint8_t)!!(bits[i>>3]&(1u<<(i&7u)));
        if(near!=((old&0x40u)!=0u))continue;
        code=st_map_tech_code(g,i);
        if((old&15u) && (old&15u)!=code)code=ST_MAP_TECH_MIXED;
        chart[idx]=(uint8_t)((old&0xc0u)|code);
    }
}
#endif
/* WRAM bank 3: offsets 0..161 technology codes, 162..323 base tiles.
 * Bank 2 belongs to automatic combat. Visit preview retains these same
 * planes across compatible openings; reference rebuilds on every entry.
 * While bank 3 is selected, never touch the bank-1 stack or call C/ISR.
 * The established combat snapshot uses the same bounded-copy pattern.
 * All callers are foreground code with IRQs enabled and bank 1 mapped. */
#ifndef ST_MAP_CACHE_REFERENCE
#define ST_WRAM_COPY_BANK 3
#define ST_WRAM_COPY_CHUNK map_cache_chunk
#include "wram_copy.h"
static void map_cache_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore){
    while(size){
        uint16_t count=size>128u?128u:size,addr=(uint16_t)live;
        if(addr<0xd000u && 0xd000u-addr<count)count=0xd000u-addr;
        map_cache_chunk(live,(uint8_t *)(0xd000u+offset),count,restore);
        size-=count;offset+=count;live+=count;
    }
}
#endif
static void encode_tech_chart(uint8_t *chart){
    uint8_t i;
    for(i=0u;i<MAP_CELLS;i++){
        uint8_t tile=chart[i];
        /* The two variants of a dust tile encode empty (odd) and
         * distant (even). Strip the texture for the public tech key. */
        chart[i]=tile==TILE_QUEST?1u:tile<TILE_STAR_FAR?((tile&1u)?0u:0x80u):
            tile==TILE_STAR_REACHABLE?0xc0u:(uint8_t)(tile-TILE_STAR_FAR+2u);
    }
}
static void publish_tech_chart(const STGame *g,uint8_t *chart){
    uint8_t row,col,tiles[ST_MAP_COLUMNS],*cell=chart;
    encode_tech_chart(chart);
#ifdef ST_MAP_CACHE_REFERENCE
    {
        uint8_t bits[ST_MAP_REACHABLE_BYTES];
        st_map_reachable_set(g,bits);
        color_tech_layer(g,chart,bits);
    }
#else
    (void)g;
#endif
    for(row=0u;row<ST_MAP_ROWS;row++){
#ifndef ST_MAP_CACHE_REFERENCE
        map_cache_copy(tiles,(uint16_t)row*ST_MAP_COLUMNS,ST_MAP_COLUMNS,1u);
#endif
        for(col=0u;col<ST_MAP_COLUMNS;col++,cell++){
            uint8_t code=*cell;
            if(code&0x80u){
                uint8_t tech,near;
#ifndef ST_MAP_CACHE_REFERENCE
                /* Dynamic route/quest/home/target overlays take priority.
                 * Only surviving base stars consult the cached codes. */
                code=tiles[col];
#endif
                tech=code&15u;near=(uint8_t)!!(code&0x40u);
                if(!tech || tech>=ST_MAP_TECH_MIXED){
                    tiles[col]=near?TILE_STAR_REACHABLE:TILE_STAR_FAR;
                    *cell=5u;
                }else{
                    --tech;
                    tiles[col]=(uint8_t)(TILE_TECH_SHADE+2u*near+(tech&1u));
                    *cell=(uint8_t)(1u+(tech>>1));
                }
            }else{
                tiles[col]=code==0u?0u:code==1u?TILE_QUEST:code-2u+TILE_STAR_FAR;
                *cell=(code==1u || tiles[col]==TILE_TRACKED)?7u:tiles[col]==TILE_STAR_WORMHOLE?6u:0u;
            }
        }
        set_bkg_tiles(ST_MAP_X0,ST_MAP_Y0+row,ST_MAP_COLUMNS,1u,tiles);
    }
}
static void publish_chart(const STGame *g,uint8_t *chart){
    uint8_t i;
    if(map_view==ST_MAP_VIEW_TECH)publish_tech_chart(g,chart);
    else{
        set_bkg_tiles(ST_MAP_X0,ST_MAP_Y0,ST_MAP_COLUMNS,ST_MAP_ROWS,chart);
        for(i=0u;i<MAP_CELLS;i++){
            uint8_t tile=chart[i];
            chart[i]=tile>=TILE_STAR_FAR?chart_palette[tile-TILE_STAR_FAR]:
                tile==TILE_QUEST?7u:1u;
        }
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(ST_MAP_X0,ST_MAP_Y0,ST_MAP_COLUMNS,ST_MAP_ROWS,chart);
    VBK_REG=VBK_TILES;
}
static void cache_chart(uint8_t *chart){
#if defined(ST_MAP_CACHE_REFERENCE) || defined(ST_MAP_RAW_REFERENCE)
    uint8_t i,j,index=0u;
    for(i=0u;i<sizeof(map_base);++i){
        uint8_t packed=0u;
        for(j=0u;j<4u;++j){
            uint8_t tile=index<MAP_CELLS?chart[index++]:0u;
            uint8_t code=tile==TILE_STAR_HOME?3u:tile==TILE_STAR_REACHABLE?2u:!(tile&1u)?1u:0u;
            packed=(uint8_t)((packed>>2)|(code<<6));
        }
        map_base[i]=packed;
    }
#else
    map_cache_copy(chart,MAP_CELLS,MAP_CELLS,0u);
#endif
}
static void restore_chart(uint8_t *chart){
#if defined(ST_MAP_CACHE_REFERENCE) || defined(ST_MAP_RAW_REFERENCE)
    uint8_t i,j,index=0u;
    for(i=0u;i<sizeof(map_base);++i){
        uint8_t packed=map_base[i];
        for(j=0u;j<4u && index<MAP_CELLS;++j){
            chart[index]=(packed&2u)?base_tiles[packed&3u]:dust_map[index]+(packed&1u);
            ++index;
            packed>>=2;
        }
    }
#else
    map_cache_copy(chart,MAP_CELLS,MAP_CELLS,1u);
#endif
}
static const uint8_t map_tiles[64]={
    /* Dim 2x2 distant planet (palette index 1) */
    0,0, 0,0, 0,0, 0x18,0, 0x18,0, 0,0, 0,0, 0,0,
    /* Brighter reachable world, palette index 2 */
    0,0, 0,0, 0,0x18, 0,0x3c, 0,0x3c, 0,0x18, 0,0, 0,0,
    /* Selected target: hollow navigation ring (palette index 3) */
    0x18,0x18, 0x24,0x24, 0x42,0x42, 0x81,0x81,
    0x81,0x81, 0x42,0x42, 0x24,0x24, 0x18,0x18,
    /* Ship nose and two separated nacelles, pointed north. */
    0x18,0x18, 0x18,0x18, 0x3c,0x3c, 0x24,0x3c,
    0x66,0x7e, 0xc3,0xff, 0xe7,0xc3, 0x66,0
};
static const uint8_t chart_tiles[9u*16u]={
    /* Dashes for a 2bpp tile-map route overlay. */
    0,0, 0,0, 0,0, 0,0x66, 0,0, 0,0, 0,0, 0,0,
    0,0, 0,0x10, 0,0x10, 0,0, 0,0, 0,0x10, 0,0x10, 0,0,
    0,0, 0,0x40, 0,0x20, 0,0, 0,0, 0,0x04, 0,0x02, 0,0,
    0,0, 0,0x02, 0,0x04, 0,0, 0,0, 0,0x20, 0,0x40, 0,0,
    /* Recessed instrument rails: fine outer line, luminous inner tick. */
    0x09,0, 0x09,0, 0x09,0, 0x0f,0x07, 0x0f,0x07, 0x09,0, 0x09,0, 0x09,0,
    0x90,0, 0x90,0, 0x90,0, 0xf0,0xe0, 0xf0,0xe0, 0x90,0, 0x90,0, 0x90,0,
    /* Wormhole target and a ring plus center for overlapping projections. */
    0x18,0x18, 0x24,0x24, 0x40,0x42, 0x18,0x81,
    0x18,0x81, 0x02,0x42, 0x24,0x24, 0x18,0x18,
    0x18,0x18, 0x24,0x24, 0x42,0x42, 0x99,0x99,
    0x99,0x99, 0x42,0x42, 0x24,0x24, 0x18,0x18,
    /* Tracked known destination: four bright corners and center. */
    0xc3,0xc3, 0x81,0x81, 0,0, 0x18,0x18,
    0x18,0x18, 0,0, 0x81,0x81, 0xc3,0xc3
};
/* Build the nine chart rows in temporary stack space, then perform one
 * tile-map transfer. The draw order is unchanged (distant, route,
 * reachable, home, target) even where several worlds overlap. */
static uint8_t chart_index(uint8_t x,uint8_t y){
    return (uint8_t)((y-ST_MAP_Y0)*ST_MAP_COLUMNS+x-ST_MAP_X0);
}
uint8_t st_route_origin,st_route_goal;
static uint8_t mark(uint8_t *chart,const STSystem *system,uint8_t tile){
    uint8_t index=MAP_CELL(system);
    chart[index]=tile;
    return index;
}

static void draw_route(uint8_t *chart,const STSystem *from,const STSystem *to){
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
        /* Same priority as the original two-pass renderer: a route can
         * cover a distant star, but never a reachable star or home. */
        {
            uint8_t cell=chart_index((uint8_t)x,(uint8_t)y);
            if(chart[cell]!=TILE_STAR_REACHABLE && chart[cell]!=TILE_STAR_HOME)chart[cell]=tile;
        }
    }
}

/* Draw the dynamic overlay from a clean base chart. The selected world
 * is always drawn last, including when it shares home's coarse tile. */
/* Mark only revealed targets, preserving the home and selected-world
 * symbols. Q is deliberately independent of fuel range: L/R can only
 * select the subset actually reachable. The base chart cache is untouched. */
static uint8_t quest_overlay(const STGame *g,uint8_t *chart,const uint8_t *worlds,
                            uint8_t count,uint8_t selected,uint8_t tracked,uint8_t *selected_quest){
    uint8_t i,near=0u;
    *selected_quest=0u;
    for(i=0u;i<count;i++){
        uint8_t world=worlds[i];
        uint8_t cell=MAP_CELL(&g->galaxy.systems[world]);
        if(world==selected)*selected_quest=1u;
        if(st_map_is_reachable(g,world))near=1u;
        if(chart[cell]!=TILE_STAR_HOME && chart[cell]!=TILE_TRACKED)
            chart[cell]=world==tracked?TILE_TRACKED:TILE_QUEST;
    }
    return near;
}
static void map_hint(uint8_t y,const char *hint){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_append(row,0u,hint);
    set_bkg_tiles(0u,y,ST_TEXT_COLUMNS,1u,row);
}

static void draw_map_target(const STGame *g,uint8_t selected,uint8_t jump,
                            uint8_t tracked,uint8_t *chart,uint8_t partial){
    const STSystem *home=&g->galaxy.systems[g->current];
    uint8_t valid=jump ? selected<ST_SYSTEMS && selected!=g->current : st_map_is_reachable(g,selected);
    uint8_t worlds[ST_MAP_QUEST_MAX],known=st_map_quest_targets(g,worlds),near=0u,selected_quest=0u;
    st_route_goal=MAP_CELLS;
    if(valid){
        const STSystem *dest=&g->galaxy.systems[selected];
        uint8_t wormhole=st_is_wormhole_route(&g->galaxy,g->current,selected);
        uint8_t overlap=st_map_column(home)==st_map_column(dest) &&
                        st_map_row(home)==st_map_row(dest);
        draw_route(chart,home,dest);
        if(known)near=quest_overlay(g,chart,worlds,known,selected,tracked,&selected_quest);
        st_route_goal=mark(chart,dest,overlap ? TILE_STAR_BOTH : (wormhole ? TILE_STAR_WORMHOLE : TILE_STAR_TARGET));
        publish_chart(g,chart);
        if(partial)fill_bkg_rect(0,14,20,2u,0u);
        gotoxy(0,14);printf("%s",st_system_names[selected]);
        if(map_view==ST_MAP_VIEW_TECH)printf(" T%u",(unsigned)dest->market.tech);
        fill_bkg_rect_attributes(0u,14u,20u,1u,selected_quest?7u:wormhole?6u:
            map_view==ST_MAP_VIEW_ROUTE?3u:(uint8_t)(1u+(dest->market.tech>>1)));
        fill_bkg_rect_attributes(0u,15u,20u,1u,wormhole && !jump?6u:0u);
        gotoxy(0,15);
        if(jump)printf("Free single-use jump");
        else if(wormhole)printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t fuel_cost=st_travel_distance(home,dest);
            printf("Fuel:%u  Left:%u",(unsigned)fuel_cost,(unsigned)(g->fuel-fuel_cost));
        }
        /* Destination moves never change the shortcut set or the caps.
         * The five-cell quest flag retains a blank cell on each side. */
        if(!partial){
            map_hint(16u,jump?"U/D: 1    L/R: 10":known?(near?"U/D All  L/R Quest":"U/D All    Q: Far"):"Up/Dn: Next planet");
            st_ui_action_footer(ST_CTL_ROUTE,ST_CTL_BACK,0x80u);
            if(known)fill_bkg_rect_attributes(8u,17u,5u,1u,7u);
            VBK_REG=VBK_TILES;
        }
        if(known){
            gotoxy(8,17);printf(selected_quest?"Quest":"     ");
        }
    }else{
        STDepartureGuidance guidance;
        if(known)(void)quest_overlay(g,chart,worlds,known,selected,tracked,&selected_quest);
        publish_chart(g,chart);
        if(partial)fill_bkg_rect(0,14,20,4,0u);
        fill_bkg_rect_attributes(0u,14u,20u,2u,0u);
        st_departure_map_guidance(g,&guidance);
        gotoxy(0,14);printf("%s",guidance.reason);
        map_hint(15u,guidance.hint);
        if(known){gotoxy(0,16);printf("Q: Quest dest.");}
#ifdef ST_ACHIEVEMENT_REVIEW
        st_ui_action_footer(g->fuel<st_game_fuel_tanks(g)?ST_CTL_SERVICE:ST_CTL_NONE,ST_CTL_BACK,0x80u);
#else
        st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x80u);
#endif
    }
}

#ifdef ST_ACHIEVEMENT_REVIEW
static void draw_galaxy_base(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked){
#else
void st_draw_galaxy_map_mode(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED {
#endif
    uint8_t i,routes,mask=1u,chart[ST_MAP_ROWS*ST_MAP_COLUMNS];
    uint8_t bits[ST_MAP_REACHABLE_BYTES],*byte=bits;
    const STSystem *system=g->galaxy.systems;

    st_ui_colors_claim();
    {
        static const palette_color_t console[4]={CHART_SPACE,RGB(3,9,16),RGB(8,17,23),RGB(28,31,29)};
        static const uint8_t plate[20]={181,182,183,184,185,186,187,188,189,190,
            191,192,193,194,195,196,197,198,199,200};
        set_bkg_palette(0u,1u,console);
        set_bkg_data(181u,20u,nav_plate[jump?1u:0u]);
        set_bkg_tiles(0u,0u,20u,1u,plate);
    }
    set_bkg_palette(1u,7u,map_palettes[0]);
    set_bkg_data(TILE_STAR_FAR,4u,map_tiles);
    set_bkg_data(TILE_ROUTE_HORIZONTAL,9u,chart_tiles);
    if(tracked<ST_SYSTEMS){
        uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds);
        for(i=0u;i<n;i++)if(worlds[i]==tracked){
            uint8_t distance=st_travel_distance(&g->galaxy.systems[g->current],
                                               &g->galaxy.systems[tracked]),pos;
            /* A full row keeps every catalog name distinct from the selected
             * route below. Even a ten-letter name leaves a blank cell before
             * a three-digit distance. Reuse chart scratch before building it. */
            memset(chart,0,ST_TEXT_COLUMNS);
            st_text_append(chart,0u,"T: ");
            st_text_append(chart,3u,st_system_names[tracked]);
            pos=st_text_u16(chart,distance>=100u?14u:distance>=10u?15u:16u,distance);
            st_text_append(chart,pos," pc");
            set_bkg_tiles(0u,1u,ST_TEXT_COLUMNS,1u,chart);
            fill_bkg_rect_attributes(0u,1u,ST_TEXT_COLUMNS,1u,7u);VBK_REG=VBK_TILES;break;
        }
    }
    map_hint(2u,map_view==ST_MAP_VIEW_TECH?"TECH LEVEL SEL: View":"GALAXY MAP SEL: View");
    if(map_view==ST_MAP_VIEW_ROUTE){
        set_bkg_data(97u,30u,dust_tiles);
        set_bkg_tile_xy(0,3,TILE_STAR_HOME);
        gotoxy(1,3);printf("Here");
        set_bkg_tile_xy(6,3,TILE_STAR_REACHABLE);
        gotoxy(7,3);printf("Range");
        set_bkg_tile_xy(13,3,TILE_STAR_TARGET);
        gotoxy(14,3);printf("Target");
    }else{
        set_bkg_palette(1u,5u,tech_palettes[0]);
        set_bkg_data(TILE_TECH_SHADE,4u,tech_tiles);
        for(i=0u;i<8u;i++){
            set_bkg_tile_xy(i*2u,3u,TILE_TECH_SHADE+2u+(i&1u));
            set_bkg_attribute_xy(i*2u,3u,1u+(i>>1));
            gotoxy(i*2u+1u,3u);putchar('0'+i);
        }
        set_bkg_tile_xy(16u,3u,TILE_STAR_REACHABLE);
        set_bkg_attribute_xy(16u,3u,5u);
        gotoxy(17u,3u);putchar('?');
    }
    fill_bkg_rect(0,ST_MAP_Y0,1,ST_MAP_ROWS,TILE_CHART_LEFT);
    fill_bkg_rect(19,ST_MAP_Y0,1,ST_MAP_ROWS,TILE_CHART_RIGHT);
    fill_bkg_rect_attributes(0u,2u,20u,1u,map_view==ST_MAP_VIEW_ROUTE?2u:3u);
    fill_bkg_rect_attributes(0u,13u,20u,1u,map_view==ST_MAP_VIEW_ROUTE?5u:3u);
    if(map_view==ST_MAP_VIEW_ROUTE){
        set_bkg_attribute_xy(0u,3u,4u);
        set_bkg_attribute_xy(6u,3u,2u);
        set_bkg_attribute_xy(13u,3u,3u);
    }
    fill_bkg_rect_attributes(0u,ST_MAP_Y0,1u,ST_MAP_ROWS,map_view==ST_MAP_VIEW_ROUTE?1u:5u);
    fill_bkg_rect_attributes(19u,ST_MAP_Y0,1u,ST_MAP_ROWS,map_view==ST_MAP_VIEW_ROUTE?1u:5u);
    /* Retain target-independent planes only inside the exact landed
     * context. Quest and destination overlays, fees and HUD stay live.
     * First technology entry may populate both planes, so the route
     * base is also ready. No background work or new WRAM allocation. */
#ifdef ST_MAP_VISIT_CACHE
    if(visit_world!=g->current || visit_fuel!=g->fuel)visit_valid=0u;
    if(visit_valid&(map_view==ST_MAP_VIEW_TECH?VISIT_TECH:VISIT_ROUTE)){
        restore_chart(chart);
        routes=visit_routes;
    }else{
#endif
    routes=st_map_reachable_set(g,bits);
#ifndef ST_MAP_CACHE_REFERENCE
    if(map_view==ST_MAP_VIEW_TECH){
        /* Build the base color codes in the same projection pass. A
         * reachable star always displaces a distant one; equal-priority
         * disagreements become MIXED. Dynamic overlays come later. */
        memset(chart,0,sizeof(chart));
        for(i=0u;i<ST_SYSTEMS;i++,system++){
            if(i!=g->current){
                uint8_t cell=MAP_CELL(system);
                uint8_t kind=(*byte&mask)?0xc0u:0x80u,old=chart[cell];
                if((old&0xc0u)<=kind){
                    uint8_t tech=system->market.tech<ST_TECH_LEVELS?
                        (uint8_t)(system->market.tech+1u):ST_MAP_TECH_MIXED;
                    if((old&0xc0u)==kind && (old&15u)!=tech)tech=ST_MAP_TECH_MIXED;
                    chart[cell]=(uint8_t)(kind|tech);
                }
            }
            mask<<=1;
            if(!mask){mask=1u;++byte;}
        }
        mark(chart,&g->galaxy.systems[g->current],0u);
        map_cache_copy(chart,0u,MAP_CELLS,0u);
        for(i=0u;i<MAP_CELLS;i++){
            uint8_t code=chart[i];
            chart[i]=(code&0x40u)?TILE_STAR_REACHABLE:
                dust_map[i]+(code>>7);
        }
    }else
#endif
    {
        /* Cache the final base tiles. No texture pass on cursor moves. */
        memcpy(chart,dust_map,MAP_CELLS);
        for(i=0;i<ST_SYSTEMS;i++,system++){
            if(i!=g->current){
                uint8_t cell=MAP_CELL(system);
                if(*byte&mask)chart[cell]=TILE_STAR_REACHABLE;
                else if(chart[cell]!=TILE_STAR_REACHABLE)chart[cell]=dust_map[cell]+1u;
            }
            mask<<=1;
            if(!mask){mask=1u;++byte;}
        }
    }
    st_route_origin=mark(chart,&g->galaxy.systems[g->current],TILE_STAR_HOME);
    cache_chart(chart);
#ifdef ST_MAP_VISIT_CACHE
    visit_world=g->current;visit_fuel=g->fuel;visit_routes=routes;
    visit_valid|=VISIT_ROUTE;
    if(map_view==ST_MAP_VIEW_TECH)visit_valid|=VISIT_TECH;
    }
#endif
    gotoxy(0,13);
    if(jump)printf("SEL: Tech view");
    else if(g->experiment_status==ST_EX_READY && map_view==ST_MAP_VIEW_ROUTE)printf("SEL: Singularity");
    else printf("Routes:%u  F:%u/%u",(unsigned)routes,
                        (unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    draw_map_target(g,selected,jump,tracked,chart,0u);
}

#ifdef ST_ACHIEVEMENT_REVIEW
static void move_galaxy_base(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked){
#else
void st_move_galaxy_target(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED {
#endif
    uint8_t chart[ST_MAP_ROWS*ST_MAP_COLUMNS];
    /* Target-only moves occur on an already-drawn, stationary map.
     * Full entries validate the visit context before retaining either
     * base plane; overlays are never cached. */
    restore_chart(chart);
    draw_map_target(g,selected,jump,tracked,chart,1u);
}

#ifdef ST_ACHIEVEMENT_REVIEW
/* Separate stack frames: the exploration view never nests its chart
 * scratch buffer inside the ordinary route/tech renderer. */
void st_draw_galaxy_map_mode(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED {
    if(map_view==ST_MAP_VIEW_EXPLORE){st_route_goal=MAP_CELLS;st_draw_explore(g,selected,1u);}
    else draw_galaxy_base(g,selected,jump,tracked);
}
void st_move_galaxy_target(const STGame *g,uint8_t selected,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED {
    if(map_view==ST_MAP_VIEW_EXPLORE){st_route_goal=MAP_CELLS;st_draw_explore(g,selected,0u);}
    else move_galaxy_base(g,selected,jump,tracked);
}
uint8_t st_map_side_target(const STGame *g,uint8_t selected,uint8_t forward,uint8_t local) ST_RENDER_BANKED {
    if(!local && map_view==ST_MAP_VIEW_EXPLORE)return st_explore_next(g,selected,forward);
    return st_map_next_quest(g,selected,forward);
}
#endif
void st_draw_galaxy_map(const STGame *g,uint8_t selected) ST_RENDER_BANKED {
    st_draw_galaxy_map_mode(g,selected,0u,ST_SYSTEMS);
}

/* Rebuilt on entry and destination changes using the normal visited-world
 * visibility rules. Price-mode toggles reuse the current destination's quotes. */
static uint16_t average_prices[ST_GOODS];

static void average_fields(const STGame *g,uint8_t difference){
    uint8_t good,pos,row[ST_TEXT_COLUMNS]={0};
    uint16_t price,buy;
    VBK_REG=VBK_TILES;
    st_text_append(row,0u,difference?"Vs local buy (est.)":"Average price (est.)");
    set_bkg_tiles(0u,4u,ST_TEXT_COLUMNS,1u,row);
    for(good=0u;good<ST_GOODS;good++){
        /* Replace the whole field so shorter values also erase old signs/digits. */
        uint8_t field[8]={0};
        price=average_prices[good];
        buy=difference?st_game_port_buy_price(g,good):0u;
        if(!price || (difference && !buy))pos=st_text_append(row,0u,"---");
        else {
            pos=0u;
            if(price<buy){
                row[pos++]='-'-' ';
                price=buy-price;
            }else {
                price-=buy;
                if(difference && price)row[pos++]='+'-' ';
            }
            pos=st_text_u16(row,pos,price);
        }
        /* Sign plus a uint16_t always fits. One cell of right padding. */
        memcpy(field+7u-pos,row,pos);
        set_bkg_tiles(12u,(uint8_t)(5u+good),8u,1u,field);
    }
}

void st_update_average_prices(const STGame *g,uint8_t difference) ST_RENDER_BANKED {
    average_fields(g,difference);
}

void st_draw_average_prices(const STGame *g,uint8_t target,uint8_t difference) ST_RENDER_BANKED {
    uint8_t good;
    uint16_t price;
    st_ui_colors_begin(1u);
    st_console_heading(0u,ST_HEAD_PRICES);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(2u,ST_UI_HEADING);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(15u,ST_UI_INFO);
    /* Current-port names use at most ten cells; leave a one-cell gap. */
    gotoxy(11,1);printf("U/D:World");
    gotoxy(0,2);printf("AVG: %s",st_system_names[target]);
    if(st_game_visited(g,target))
        st_draw_resource_line(3u,g->galaxy.systems[target].market.resource);
    else {gotoxy(0,3);printf("Resources unknown");}
    for(good=0u;good<ST_GOODS;good++){
#ifdef ST_ACHIEVEMENT_REVIEW
        uint16_t port_price=st_game_port_buy_price(g,good);
#else
#define port_price (g->buy_price[good])
#endif
        price=st_game_average_price(g,target,good);
        average_prices[good]=price;
        gotoxy(1,(uint8_t)(5u+good));
        putchar(price>port_price && port_price &&
            g->galaxy.systems[g->current].stock[good] ? '*' : ' ');
        printf("%s",good==ST_GOOD_CRYSTALS?"Crystals":st_goods[good].name);
    }
    average_fields(g,difference);
#ifndef ST_ACHIEVEMENT_REVIEW
#undef port_price
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
    gotoxy(0,15);printf("* Below avg L/R: +/-");
    gotoxy(0,16);printf("Free:%u",(unsigned)(st_game_cargo_bays(g)-st_game_hold(g)));
    gotoxy(8,16);printf("SEL:Buy here");
#else
    gotoxy(0,15);printf("* Buy below average");
    gotoxy(0,16);printf("Free bays: %u",(unsigned)(st_game_cargo_bays(g)-st_game_hold(g)));
#endif
    st_draw_goods_icons(5u,0u);
#ifdef ST_ACHIEVEMENT_REVIEW
    st_ui_action_footer(ST_CTL_ROUTE,ST_CTL_BACK,7u);
#else
    st_ui_action_footer(ST_CTL_PRICES,ST_CTL_BACK,7u);
#endif
}
