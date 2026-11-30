#ifdef __SDCC
#pragma bank 3
#endif
#include "map_projection.h"
/* Constant exact pixel projections, including defensive clamping.
 * 512 bytes in bank 3 replace hundreds of software multiply/divide
 * operations during a single Navigator redraw. */
#if ST_MAP_X0 != 1u || ST_MAP_Y0 != 4u || ST_MAP_COLUMNS != 18u || ST_MAP_ROWS != 9u || ST_GALAXY_WIDTH != 150u || ST_GALAXY_HEIGHT != 110u
#error Regenerate map projection tables after changing geometry
#endif
static const uint8_t column_for_x[256]={
    1u,1u,1u,1u,1u,1u,1u,1u,1u,2u,2u,2u,2u,2u,2u,2u,
    2u,3u,3u,3u,3u,3u,3u,3u,3u,4u,4u,4u,4u,4u,4u,4u,
    4u,4u,5u,5u,5u,5u,5u,5u,5u,5u,6u,6u,6u,6u,6u,6u,
    6u,6u,7u,7u,7u,7u,7u,7u,7u,7u,7u,8u,8u,8u,8u,8u,
    8u,8u,8u,9u,9u,9u,9u,9u,9u,9u,9u,10u,10u,10u,10u,10u,
    10u,10u,10u,10u,11u,11u,11u,11u,11u,11u,11u,11u,12u,12u,12u,12u,
    12u,12u,12u,12u,13u,13u,13u,13u,13u,13u,13u,13u,13u,14u,14u,14u,
    14u,14u,14u,14u,14u,15u,15u,15u,15u,15u,15u,15u,15u,16u,16u,16u,
    16u,16u,16u,16u,16u,16u,17u,17u,17u,17u,17u,17u,17u,17u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
};
static const uint8_t row_for_y[256]={
    4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,5u,5u,5u,
    5u,5u,5u,5u,5u,5u,5u,5u,5u,6u,6u,6u,6u,6u,6u,6u,
    6u,6u,6u,6u,6u,7u,7u,7u,7u,7u,7u,7u,7u,7u,7u,7u,
    7u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,9u,9u,
    9u,9u,9u,9u,9u,9u,9u,9u,9u,9u,10u,10u,10u,10u,10u,10u,
    10u,10u,10u,10u,10u,10u,11u,11u,11u,11u,11u,11u,11u,11u,11u,11u,
    11u,11u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
};
uint8_t st_map_column(const STSystem *system){return column_for_x[system->x];}
uint8_t st_map_row(const STSystem *system){return row_for_y[system->y];}
uint8_t st_map_is_reachable(const STGame *g,uint8_t next) ST_MAP_BANKED {
    if(next>=ST_SYSTEMS || next==g->current)return 0;
    const STSystem *a=&g->galaxy.systems[g->current],*b=&g->galaxy.systems[next];
    uint8_t dx=a->x>=b->x?a->x-b->x:b->x-a->x;
    uint8_t dy=a->y>=b->y?a->y-b->y:b->y-a->y;
    /* A direct route cannot fit if either axis alone exceeds the tank.
     * Most distant systems thus avoid both 16-bit multiplications.
     * Still check the directed wormhole route regardless of distance. */
    if(dx<=g->fuel && dy<=g->fuel && st_within_travel_range(a,b,g->fuel))return 1;
    return st_is_wormhole_route(&g->galaxy,g->current,next);
}
