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
#include "map_lookup_data.h"
#if defined(__SDCC) && !defined(ST_GEOMETRY_LEGACY)
#include <stddef.h>
typedef char st_projection_offsets_match[(offsetof(STSystem,x)==5u && offsetof(STSystem,y)==6u)?1:-1];
/* SM83 call(1): system pointer in DE; byte result in A.
 * Makefile checks both 256-byte projection pages in the built ROM. */
uint8_t st_map_column(const STSystem *system) __sdcccall(1) __naked {
    __asm
        ld hl,#5
        add hl,de
        ld a,(hl)
        ld hl,#_st_map_lookup
        ld l,a
        ld a,(hl)
        ret
    __endasm;
}
uint8_t st_map_row(const STSystem *system) __sdcccall(1) __naked {
    __asm
        ld hl,#6
        add hl,de
        ld a,(hl)
        ld hl,#_st_map_lookup+256
        ld l,a
        ld a,(hl)
        ret
    __endasm;
}
#else
uint8_t st_map_column(const STSystem *system){return st_map_lookup[system->x];}
uint8_t st_map_row(const STSystem *system){return st_map_lookup[256u+system->y];}
#endif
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
