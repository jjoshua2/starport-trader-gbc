#ifdef __SDCC
#pragma bank 3
#endif
#include "map_projection.h"
uint8_t st_map_column(const STSystem *system){
    uint8_t tile=(uint8_t)(ST_MAP_X0+((uint16_t)system->x*ST_MAP_COLUMNS)/ST_GALAXY_WIDTH);
    return tile>=ST_MAP_X0+ST_MAP_COLUMNS ? (uint8_t)(ST_MAP_X0+ST_MAP_COLUMNS-1u) : tile;
}
uint8_t st_map_row(const STSystem *system){
    uint8_t tile=(uint8_t)(ST_MAP_Y0+((uint16_t)system->y*ST_MAP_ROWS)/ST_GALAXY_HEIGHT);
    return tile>=ST_MAP_Y0+ST_MAP_ROWS ? (uint8_t)(ST_MAP_Y0+ST_MAP_ROWS-1u) : tile;
}
uint8_t st_map_is_reachable(const STGame *g,uint8_t next) ST_MAP_BANKED {
    if(next>=ST_SYSTEMS || next==g->current)return 0;
    if(st_is_wormhole_route(&g->galaxy,g->current,next))return 1;
    return st_within_travel_range(&g->galaxy.systems[g->current],&g->galaxy.systems[next],g->fuel);
}
