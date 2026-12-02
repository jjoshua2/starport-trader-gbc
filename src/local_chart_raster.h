/* CPU-only native chart raster; shared by synchronous and prepared paths. */
#ifndef ST_LOCAL_CHART_RASTER_H
#define ST_LOCAL_CHART_RASTER_H
#include "local_chart_markers.h"
#define ST_RASTER_COLS 18u
#define ST_RASTER_ROWS 13u
#define ST_RASTER_LABEL_MAX 16u
#define ST_RASTER_ARROW_MAX 31u
#define ST_RASTER_RING_MAX 43u
typedef struct {uint8_t x,y,width,world,ink;} STLocalLabel;
typedef struct {uint8_t pixels[ST_RASTER_COLS*16u],used[ST_RASTER_COLS];} STLocalStrip;
uint8_t st_local_raster_project(const STGame *g,STLocalPoint *points,uint8_t start,uint8_t end,
    const uint8_t *bits,const uint8_t *quests,uint8_t known,uint8_t scale,uint8_t tracked) ST_GAME_BANKED;
uint8_t st_local_raster_arrow(const STSystem *home,const STSystem *w,STLocalPoint *arrow,uint8_t scale,uint8_t radius) ST_GAME_BANKED;
uint8_t st_local_raster_labels(const STLocalPoint *points,uint8_t n,const STLocalPoint *arrow,uint8_t arrows,STLocalLabel *labels) ST_GAME_BANKED;
void st_local_raster_ring(uint8_t *ring,uint8_t radius) ST_GAME_BANKED;
void st_local_raster_strip(STLocalStrip *strip,uint8_t row,uint8_t radius,const uint8_t *ring,
    const STLocalPoint *points,uint8_t n,const STLocalPoint *arrow,uint8_t arrows,
    const STLocalLabel *labels,uint8_t label_count) ST_GAME_BANKED;
#ifdef ST_LOCAL_PRECACHE_PREVIEW
uint8_t st_local_raster_label_next(const STLocalPoint *points,uint8_t n,const STLocalPoint *arrow,
    uint8_t arrows,STLocalLabel *labels,uint8_t *count,uint8_t *pass,uint8_t *index,uint8_t *side) ST_GAME_BANKED;
void st_local_raster_base(STLocalStrip *strip,uint8_t row,uint8_t radius,const uint8_t *ring) ST_GAME_BANKED;
void st_local_raster_arrows(STLocalStrip *strip,uint8_t row,const STLocalPoint *arrow,uint8_t n) ST_GAME_BANKED;
void st_local_raster_points(STLocalStrip *strip,uint8_t row,const STLocalPoint *points,uint8_t n) ST_GAME_BANKED;
uint8_t st_local_raster_ring_slice(uint8_t *ring,uint8_t radius,uint8_t rx,uint8_t first,uint8_t end) ST_GAME_BANKED;
void st_local_raster_label_rows(STLocalStrip *strip,uint8_t row,const STLocalLabel *label,uint8_t first,uint8_t end) ST_GAME_BANKED;
#endif
#endif
