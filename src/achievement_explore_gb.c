/* Original native exploration markers, independent of the route/tech cache.
 * GPL-2.0-or-later. Achievement review requires a 256-bank cartridge. */
#pragma bank 77
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "achievement_explore.h"
#include "ui_colors.h"
#include "ui_controls.h"
#define EXP_TILE 208u
#define SPACE RGB(1,4,9)
static const palette_color_t ink[4][4]={
    {SPACE,RGB(10,14,21),RGB(17,21,26),RGB(22,26,29)},
    {SPACE,RGB(5,15,19),RGB(10,24,27),RGB(18,31,31)},
    {SPACE,RGB(6,15,9),RGB(13,24,15),RGB(19,31,21)},
    {SPACE,RGB(15,10,3),RGB(25,18,6),RGB(31,27,15)}
};
/* Solid = visited, hollow = unvisited at both range levels. Shape and
 * brightness convey range independently. Home/target never masquerade
 * as an ordinary world; the selected status is spelled out in the HUD. */
static const uint8_t patterns[7u*16u]={
    0,0,0,0,0,0,0x18,0,0x18,0,0,0,0,0,0,0,
    0,0,0,0,0x18,0,0x24,0,0x24,0,0x18,0,0,0,0,0,
    0,0,0,0,0,0x18,0,0x3c,0,0x3c,0,0x18,0,0,0,0,
    0,0,0,0x18,0,0x24,0,0x42,0,0x42,0,0x24,0,0x18,0,0,
    0,0,0x18,0x18,0x3c,0x3c,0x7e,0x7e,0x7e,0x7e,0x3c,0x3c,0x18,0x18,0,0,
    0x81,0x81,0x42,0x42,0,0,0x18,0x18,0x18,0x18,0,0,0x42,0x42,0x81,0x81,
    0x81,0x81,0x42,0x42,0x18,0x18,0x3c,0x3c,0x3c,0x3c,0x18,0x18,0x42,0x42,0x81,0x81
};
static const uint8_t attrs[8]={0u,1u,1u,2u,2u,3u,4u,4u};
static void legend(uint8_t x,uint8_t kind,const char *label){
    set_bkg_tile_xy(x,3u,EXP_TILE+kind-1u);
    set_bkg_attribute_xy(x,3u,attrs[kind]);
    gotoxy(x+1u,3u);printf("%s",label);
}
void st_draw_explore(const STGame *g,uint8_t target,uint8_t initial) ST_MAP_BANKED {
    STExploreChart chart;
    uint8_t i;
    st_explore_chart(g,target,&chart);
    VBK_REG=VBK_TILES;
    if(initial){
        st_ui_colors_claim();
        set_bkg_palette(1u,4u,ink[0]);
        set_bkg_data(EXP_TILE,7u,patterns);
        gotoxy(0u,2u);printf("EXPLORE SEL:VIEW");
        fill_bkg_rect_attributes(0u,2u,20u,1u,2u);
        legend(0u,ST_EXPLORE_NEAR_NEW,"New");
        legend(5u,ST_EXPLORE_NEAR_SEEN,"Seen");
        legend(11u,ST_EXPLORE_HOME,"Here");
        legend(17u,ST_EXPLORE_TARGET,"Go");
        gotoxy(0u,13u);printf("Seen:%u/120 Left:%u",(unsigned)chart.seen,(unsigned)(ST_SYSTEMS-chart.seen));
    }
    /* In-place conversion retains only one chart plane on the stack. */
    for(i=0u;i<ST_EXPLORE_CELLS;i++)if(chart.cells[i])chart.cells[i]+=EXP_TILE-1u;
    set_bkg_tiles(ST_MAP_X0,ST_MAP_Y0,ST_MAP_COLUMNS,ST_MAP_ROWS,chart.cells);
    for(i=0u;i<ST_EXPLORE_CELLS;i++)chart.cells[i]=chart.cells[i]?attrs[chart.cells[i]-EXP_TILE+1u]:0u;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(ST_MAP_X0,ST_MAP_Y0,ST_MAP_COLUMNS,ST_MAP_ROWS,chart.cells);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,14u,20u,3u,0u);
    if(chart.selected_valid){
        gotoxy(0u,14u);printf("%s %s",st_system_names[target],chart.selected_seen?"SEEN":"NEW");
        gotoxy(0u,15u);
        if(st_is_wormhole_route(&g->galaxy,g->current,target))printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(g)));
        else{
            uint8_t fuel=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[target]);
            printf("Fuel:%u Left:%u",(unsigned)fuel,(unsigned)(g->fuel-fuel));
        }
    }else{gotoxy(0u,14u);printf("NO ROUTES IN RANGE");}
    gotoxy(0u,16u);
    if(chart.reachable_new)printf("U/D All  L/R New");
    else printf("U/D All  No new");
    if(initial)st_ui_action_footer(chart.selected_valid?ST_CTL_ROUTE:ST_CTL_NONE,ST_CTL_BACK,7u);
}
