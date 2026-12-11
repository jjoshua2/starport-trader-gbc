/* Starting-port selection, extracted unchanged from galaxy.c.
 * Original algorithm: Space Trader 1.2.2, Pieter Spronck (C) 2000-2005.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Only entered during career creation. Keep the cold search and fallback
 * in switchable ROM bank 2, with fixed-bank RNG and catalog still resident. */
#ifdef __SDCC
#pragma bank 2
#endif
#include "galaxy_grid.h"
#include <string.h>
#ifndef __SDCC
#include <assert.h>
#endif

/* The same 16x16 spatial index also accelerates the initial port search.
 * Rebuild after the location shuffle. Only cells intersecting a 14-unit
 * bounding square can contain direct routes. Palm Traveler.c uses the
 * stricter squared tank radius and does not count wormholes for the initial
 * port's three-neighbor rule. Retain a direct scan for synthetic maps. */
#if ST_GNAT_FUEL_TANK != 14
#error Regenerate exact starting radius table when changing Gnat range
#endif
static const uint8_t start_y[15]={14u,13u,13u,13u,13u,13u,12u,12u,11u,10u,9u,8u,7u,5u,0u};
static uint8_t start_connected_scan(const STGalaxy *g,uint8_t index){
    const STSystem *a=&g->systems[index],*b=g->systems;
    uint8_t i,count=0u;
    for(i=0u;i<ST_SYSTEMS;i++,b++){
        uint8_t dx=coord_delta(a->x,b->x);
        if(i!=index && dx<=14u && coord_delta(a->y,b->y)<=start_y[dx] && ++count>=3u)
            return 1u;
    }
    return 0u;
}
static uint8_t build_start_grid(const STGalaxy *g,STPlacementGrid *grid){
    uint8_t i;
    const STSystem *w=g->systems;
    memset(grid->head,ST_SYSTEMS,sizeof(grid->head));
    for(i=0u;i<ST_SYSTEMS;i++,w++){
        uint8_t cell;
        if(w->x>=ST_GALAXY_WIDTH || w->y>=ST_GALAXY_HEIGHT)return 0u;
        cell=placement_cell(w);
        grid->next[i]=grid->head[cell];
        grid->head[cell]=i;
#ifndef ST_STARTUP_REFERENCE
        grid->x[i]=w->x;grid->y[i]=w->y;
#endif
    }
    return 1u;
}
static uint8_t start_connected(const STGalaxy *g,const STPlacementGrid *grid,uint8_t index,uint8_t indexed){
    const STSystem *w=&g->systems[index];
    uint8_t x,y,row,count=0u,found;
    uint8_t minx,miny,maxx,maxy;
    if(!indexed)return start_connected_scan(g,index);
    minx=w->x>=14u?(uint8_t)((w->x-14u)>>4):0u;
    miny=w->y>=14u?(uint8_t)((w->y-14u)>>4):0u;
    maxx=(uint8_t)((w->x+14u)>>4);
    maxy=(uint8_t)((w->y+14u)>>4);
    if(maxx>=ST_CELL_COLS)maxx=ST_CELL_COLS-1u;
    if(maxy>=ST_CELL_ROWS)maxy=ST_CELL_ROWS-1u;
    row=(uint8_t)(miny*ST_CELL_STRIDE);
    for(y=miny;y<=maxy;y++,row+=ST_CELL_STRIDE){
        for(x=minx;x<=maxx;x++){
            uint8_t j=grid->head[row+x];
            while(j<ST_SYSTEMS){
                if(j!=index){
#ifdef ST_STARTUP_REFERENCE
                    const STSystem *other=&g->systems[j];
                    uint8_t dx=coord_delta(other->x,w->x);
                    if(dx<=14u && coord_delta(other->y,w->y)<=start_y[dx]){
#else
                    uint8_t dx=coord_delta(grid->x[j],w->x);
                    if(dx<=14u && coord_delta(grid->y[j],w->y)<=start_y[dx]){
#endif
                        if(++count>=3u)goto complete;
                    }
                }
                j=grid->next[j];
            }
        }
    }
complete:
    found=count>=3u;
#ifndef __SDCC
    assert(found==start_connected_scan(g,index));
#endif
    return found;
}
static uint8_t find_start_fallback(STGalaxy *g){
    uint8_t i,chosen=ST_SYSTEMS;
    STPlacementGrid grid;
    uint8_t indexed=build_start_grid(g,&grid);
    uint16_t possibilities=0;
#ifdef ST_START_GRID_LEGACY
    indexed=0u; /* Diagnostic control: use original candidate scan. */
#endif
    for(i=0;i<ST_SYSTEMS;i++){
        const STWorldMarket *w=&g->systems[i].market;
        if(w->tech<1 || w->tech>=6 || st_fixed_quest_world(i))continue;
        /* Exact original starting ship range is Gnat fuel tank size 14. */
        if(!start_connected(g,&grid,i,indexed))continue;
        ++possibilities;
        if(st_random(g,possibilities)==0)chosen=i;
    }
    if(chosen==ST_SYSTEMS){
        /* Prefer a connected port of any tech level before accepting an
         * isolated world. Only consume a fallback draw when needed. */
        uint8_t candidate=(uint8_t)st_random(g,ST_SYSTEMS);
        for(i=0;i<ST_SYSTEMS;i++){
            if(!st_fixed_quest_world(candidate)){
                if(chosen==ST_SYSTEMS)chosen=candidate;
                if(start_connected(g,&grid,candidate,indexed))return candidate;
            }
            candidate=(uint8_t)((candidate+1u)%ST_SYSTEMS);
        }
    }
    return chosen;
}
uint8_t st_find_start(STGalaxy *g) ST_GALAXY_START_BANKED {
#if !defined(ST_STARTUP_REFERENCE) && !defined(ST_START_GRID_LEGACY)
    uint8_t attempt;
    /* Each proposal is uniform among all 120 worlds. Conditioning on
     * the original eligibility predicate is uniform among eligible worlds,
     * just like reservoir sampling. Usually 1-3 trials; a bounded
     * fallback retains behavior even for pathological synthetic maps. */
    for(attempt=0u;attempt<12u;attempt++){
        uint8_t i=(uint8_t)st_random(g,ST_SYSTEMS);
        uint8_t tech=g->systems[i].market.tech;
        if(tech>=1u && tech<6u && !st_fixed_quest_world(i) &&
           start_connected_scan(g,i))return i;
    }
#endif
    return find_start_fallback(g);
}
