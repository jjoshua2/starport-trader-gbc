/* Read-only world counts, marker collision rules and navigation. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 77
#endif
#include "achievement_explore.h"
#include <string.h>
#if ST_MAP_COLUMNS != 18u || ST_MAP_ROWS != 9u || ST_GALAXY_WIDTH != 150 || ST_GALAXY_HEIGHT != 110
#error Regenerate exploration projection tables
#endif
/* The same clamped integer projection as map_projection.c. Tables are
 * local to this bank, avoiding 120 bank switches or multiplies per redraw. */
static const uint8_t columns[150]={
    0u,0u,0u,0u,0u,0u,0u,0u,0u,1u,1u,1u,1u,1u,1u,
    1u,1u,2u,2u,2u,2u,2u,2u,2u,2u,3u,3u,3u,3u,3u,
    3u,3u,3u,3u,4u,4u,4u,4u,4u,4u,4u,4u,5u,5u,5u,
    5u,5u,5u,5u,5u,6u,6u,6u,6u,6u,6u,6u,6u,6u,7u,
    7u,7u,7u,7u,7u,7u,7u,8u,8u,8u,8u,8u,8u,8u,8u,
    9u,9u,9u,9u,9u,9u,9u,9u,9u,10u,10u,10u,10u,10u,10u,
    10u,10u,11u,11u,11u,11u,11u,11u,11u,11u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,13u,13u,13u,13u,13u,13u,13u,13u,14u,14u,14u,
    14u,14u,14u,14u,14u,15u,15u,15u,15u,15u,15u,15u,15u,15u,16u,
    16u,16u,16u,16u,16u,16u,16u,17u,17u,17u,17u,17u,17u,17u,17u,
};
static const uint8_t rows[110]={
    0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,36u,36u,36u,36u,36u,
    36u,36u,36u,36u,36u,36u,36u,54u,54u,54u,54u,54u,54u,54u,54u,
    54u,54u,54u,54u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,
    72u,72u,90u,90u,90u,90u,90u,90u,90u,90u,90u,90u,90u,90u,108u,
    108u,108u,108u,108u,108u,108u,108u,108u,108u,108u,108u,126u,126u,126u,126u,
    126u,126u,126u,126u,126u,126u,126u,126u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,
};
static uint8_t cell(const STSystem *s){
    return columns[s->x<ST_GALAXY_WIDTH?s->x:ST_GALAXY_WIDTH-1u]+
           rows[s->y<ST_GALAXY_HEIGHT?s->y:ST_GALAXY_HEIGHT-1u];
}
uint8_t st_explore_cell(const STSystem *s) ST_MAP_BANKED {return cell(s);}
static uint8_t bit(const uint8_t *bits,uint8_t world){
    return (uint8_t)((bits[world>>3]>>(world&7u))&1u);
}
void st_explore_chart(const STGame *g,uint8_t target,STExploreChart *out) ST_MAP_BANKED {
    uint8_t i,home,near,seen,kind,at,reachable[ST_MAP_REACHABLE_BYTES];
    const STSystem *s;
    memset(out,0,sizeof(*out));
    if(!g || g->current>=ST_SYSTEMS)return;
    (void)st_map_reachable_set(g,reachable);
    s=g->galaxy.systems;
    for(i=0u;i<ST_SYSTEMS;i++,s++){
        seen=bit(g->visited,i);out->seen+=seen;
        if(i==g->current)continue;
        near=bit(reachable,i);
        if(near && !seen)out->reachable_new++;
        kind=near?(seen?ST_EXPLORE_NEAR_SEEN:ST_EXPLORE_NEAR_NEW):
                  (seen?ST_EXPLORE_FAR_SEEN:ST_EXPLORE_FAR_NEW);
        at=cell(s);
        if(kind>out->cells[at])out->cells[at]=kind;
    }
    home=cell(&g->galaxy.systems[g->current]);out->cells[home]=ST_EXPLORE_HOME;
    if(target<ST_SYSTEMS && bit(reachable,target)){
        out->selected_valid=1u;out->selected_seen=bit(g->visited,target);
        at=cell(&g->galaxy.systems[target]);
        out->cells[at]=at==home?ST_EXPLORE_BOTH:ST_EXPLORE_TARGET;
    }
}
uint8_t st_explore_next(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED {
    uint8_t i,idx,reachable[ST_MAP_REACHABLE_BYTES];
    if(!g || g->current>=ST_SYSTEMS)return previous;
    idx=previous<ST_SYSTEMS?previous:g->current;
    (void)st_map_reachable_set(g,reachable);
    for(i=0u;i<ST_SYSTEMS;i++){
        if(forward){if(++idx==ST_SYSTEMS)idx=0u;}
        else idx=idx?idx-1u:ST_SYSTEMS-1u;
        if(bit(reachable,idx) && !bit(g->visited,idx))return idx;
    }
    return previous;
}
