/* Shared temporary spatial grid for generation and starting-port search.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * No persistent state or ROM-bank-local data. */
#ifndef ST_GALAXY_GRID_H
#define ST_GALAXY_GRID_H
#include "galaxy.h"

#if defined(__SDCC) && !defined(ST_PLACEMENT_REFERENCE) && !defined(ST_HEADROOM_REFERENCE) && !defined(ST_STARTUP_REFERENCE)
#define ST_FAST_PLACEMENT 1
#endif

/* Placement-only spatial index, not part of STGalaxy or the save schema.
 * A cell is 16x16; all worlds closer than 13 lie in the candidate's
 * intersecting cells. Use 8-bit indices and a sentinel, not pointers.
 * Padded rows: 112 heads + 120 links + 240 cached coordinates =
 * 472 bytes of temporary stack, no persistent WRAM.
 * Accepted planets are inserted once; failed tech/placement rolls never are.
 */
#define ST_CELL_COLS ((ST_GALAXY_WIDTH+15u)/16u)
#define ST_CELL_ROWS ((ST_GALAXY_HEIGHT+15u)/16u)
#if defined(ST_HEADROOM_REFERENCE) || defined(ST_STARTUP_REFERENCE)
#define ST_CELL_STRIDE ST_CELL_COLS
#else
#define ST_CELL_STRIDE 16u
#endif
#define ST_CELL_COUNT (ST_CELL_STRIDE*ST_CELL_ROWS)
#define ST_PLACEMENT_CLOSE 1u
#define ST_PLACEMENT_REJECT 2u
typedef struct {
#ifdef ST_FAST_PLACEMENT
    /* Two aligned pages: head/next in page P; x/y in page P+1.
     * Each 128-byte lane is addressed by setting/clearing bit 7 of L. */
    uint8_t head[128],next[128],x[128],y[128];
#else
    uint8_t head[ST_CELL_COUNT],next[ST_SYSTEMS];
#ifndef ST_STARTUP_REFERENCE
    /* Temporary compact coordinate cache avoids stride-28 multiplication
     * to inspect each candidate neighbor. Never part of a saved galaxy. */
    uint8_t x[ST_SYSTEMS],y[ST_SYSTEMS];
#endif
#endif
} STPlacementGrid;

/* Cheap axis prefilter; keep unsigned differences exact on the 8-bit CPU. */
static inline uint8_t coord_delta(uint8_t a,uint8_t b){
    return a>=b ? (uint8_t)(a-b) : (uint8_t)(b-a);
}
static uint8_t placement_cell(const STSystem *w){
    return (uint8_t)((w->y>>4)*ST_CELL_STRIDE+(w->x>>4));
}

#endif
