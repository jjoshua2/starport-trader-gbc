/* Technology hue overlays on the original-coordinate local chart.
 * GPL-2.0-or-later. Each admitted marker is an exact 8x8 OBJ, with
 * a dim/near raster fallback already present in BG bank 1.
 */
#pragma bank 20
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "local_chart_markers.h"
#include "local_chart_cache.h"
#define TECH_TILE 240u
/* Same four technology families as the full technology chart.
 * Low/high levels differ in brightness. Far worlds use a muted
 * family hue; their exact tech remains available in the full chart.
 */
static const palette_color_t tech_ink[4][4]={
    {RGB(0,0,0),RGB(24,15,9),RGB(31,23,19),RGB(12,7,5)},
    {RGB(0,0,0),RGB(13,24,14),RGB(22,31,21),RGB(6,12,7)},
    {RGB(0,0,0),RGB(9,21,28),RGB(21,28,31),RGB(5,10,14)},
    {RGB(0,0,0),RGB(24,14,29),RGB(31,24,31),RGB(12,7,15)}
};
/* BG0 local text ends at tile 216. OBJ0 240..244 are free. */
static const uint8_t tech_tiles[5u*16u]={
    0,0,0,0,0,0,8,0,28,0,8,0,0,0,0,0,
    0,0,0,0,0,0,0,8,0,28,0,8,0,0,0,0,
    0,0,0,0,8,0,28,0,62,0,28,0,8,0,0,0,
    0,0,0,0,0,8,0,28,0,62,0,28,0,8,0,0,
    /* Far: one pixel at the same (4,4) coordinate as every
     * reachable cross and home diamond, not an offset 2x2 square. */
    0,0,0,0,0,0,0,0,8,8,0,0,0,0,0,0,
};
static const palette_color_t cursor_ink[4]={
    RGB(1,4,9),RGB(1,4,9),RGB(25,26,27),RGB(31,31,29)
};
/* The coordinate pixel is sprite column/row 4. An 8x8 outline
 * necessarily extends -4/+3 around it; instead use columns/rows
 * 1..7 for a symmetric 7x7 reticle, exactly +/-3 on both axes.
 * The transparent center and gold quest's +/-4 tips remain visible. */
/* Two consecutive OBJ bank-1 tiles. Selected quests retain the
 * twelve white corner pixels and eight gold pixels: each exterior
 * gold tip and its adjacent inward cardinal pixel. Mask one pixel
 * on either side of each gold bar plus the four interior diamond
 * pixels to space ink (palette index 1). Thus white corners and gold
 * bars are separated by a pixel of space on every side. The tech
 * center, true coordinate, ordinary reticle and one-OBJ budget stay.
 */
static const uint8_t cursor_tiles[2u*16u]={
    0,0,0x77,0x63,0x63,0x41,0x41,0,0,0,0x41,0,0x63,0x41,0x77,0x63,
    0,0,0x63,0x63,0x41,0x41,0,0,0,0,0,0,0x41,0x41,0x63,0x63
};
/* Four unused local BG palettes: blank/background cells using palette
 * zero retain the identical space color. The map raster remains palette
 * six, headings one, secondary text two and quest text four. */
void st_local_tech_key(void) ST_GAME_BANKED {
    static const uint8_t palette_ids[4]={0u,3u,5u,7u};
    palette_color_t colors[4];
    uint8_t i;
    colors[0]=RGB(1,4,9);
    for(i=0u;i<4u;i++){
        colors[1]=tech_ink[i][1];
        colors[2]=tech_ink[i][2];
        colors[3]=tech_ink[i][3];
        set_bkg_palette(palette_ids[i],1u,colors);
        fill_bkg_rect_attributes(5u+i*2u,1u,2u,1u,palette_ids[i]);
    }
    VBK_REG=VBK_TILES;
}
static void local_markers_begin(void){
    /* The chart owns the entire shadow OAM. Hiding just Y preserves the
     * preceding animated scene's arbitrary X/tile/attribute bytes in
     * unused slots. Clear all four bytes so warm and cold publication
     * are independent of the title/arrival/ship animation phase. */
    HIDE_SPRITES;
    memset((uint8_t *)shadow_OAM,0,40u*sizeof(shadow_OAM[0]));
    SPRITES_8x8;
    VBK_REG=VBK_TILES;
    set_sprite_data(TECH_TILE,5u,tech_tiles);
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(ST_LOCAL_QUEST_CURSOR_TILE,2u,cursor_tiles);
    VBK_REG=VBK_TILES;
    set_sprite_palette(0u,4u,tech_ink[0]);
    set_sprite_palette(7u,1u,cursor_ink);
    set_sprite_tile(ST_LOCAL_CURSOR,ST_LOCAL_CURSOR_TILE);
    set_sprite_prop(ST_LOCAL_CURSOR,S_BANK|7u);
}
/* The exact same admission rule builds both live and prepared records.
 * Output uses hardware OAM order: Y, X, tile, attributes. This function
 * touches only caller scratch and immutable game data, never live OAM. */
static inline uint8_t marker_record(const STGame *g,const STLocalPoint *p,uint8_t pass,uint8_t *lines,uint8_t *record){
    uint8_t home=(uint8_t)(p->world==g->current);
    uint8_t near=(uint8_t)((p->kind&3u)==2u),y,tech,tile;
    if((home?0u:near?1u:2u)!=pass)return 0u;
    if(p->x<4u || p->x>=ST_LOCAL_WIDTH-4u || p->y<4u || p->y>=ST_LOCAL_HEIGHT-4u)return 0u;
    for(y=0u;y<8u;y++)if(lines[y]>=9u)return 0u;
    for(y=0u;y<8u;y++)++lines[y];
    tech=g->galaxy.systems[p->world].market.tech;
    if(tech>=ST_TECH_LEVELS)tech=0u;
    tile=home?(uint8_t)(TECH_TILE+2u+(tech&1u)):
        near?(uint8_t)(TECH_TILE+(tech&1u)):TECH_TILE+4u;
    record[0]=(uint8_t)(ST_LOCAL_Y+p->y+12u);
    record[1]=(uint8_t)(ST_LOCAL_X+p->x+4u);
    record[2]=tile;record[3]=tech>>1u;
    return 1u;
}
#if defined(ST_LOCAL_MARKER_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
uint8_t st_local_marker_record(const STGame *g,const STLocalPoint *p,uint8_t pass,uint8_t *lines,uint8_t *record) ST_GAME_BANKED {
    return marker_record(g,p,pass,lines,record);
}
#endif
void st_local_markers_draw(const STGame *g,const STLocalPoint *points,uint8_t n) ST_GAME_BANKED {
    uint8_t scanlines[ST_LOCAL_HEIGHT],i,pass,slot=1u;
    uint8_t record[4];
    memset(scanlines,0,sizeof(scanlines));
    local_markers_begin();
    /* Home, reachable, distant; reserve one sprite per scanline for
     * the selection cursor. Invalid/edge points retain their BG mark. */
    for(pass=0u;pass<3u;pass++)for(i=0u;i<n && slot<40u;i++){
        const STLocalPoint *p=&points[i];
        /* Check y before forming the scanline pointer. The shared helper
         * repeats the edge check for its eight-byte-window contract. */
        if(p->y<4u || p->y>=ST_LOCAL_HEIGHT-4u)continue;
        if(!marker_record(g,p,pass,scanlines+p->y-4u,record))continue;
        set_sprite_tile(slot,record[2]);
        set_sprite_prop(slot,record[3]);
        move_sprite(slot,record[1],record[0]);
        ++slot;
    }
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    /* Snapshot only admitted slots from GBDK's fixed C000 shadow OAM.
     * No per-world record construction and no bank-1 ferry for pixels.
     * Leave the moving selection (slot 0) and hidden suffix live. */
    {
        uint8_t count=slot-1u;
        st_local_marker_copy(&count,0u,1u,0u);
        st_local_marker_copy((uint8_t *)&shadow_OAM[1],1u,(uint16_t)count*4u,0u);
    }
#endif
    SHOW_SPRITES;
}
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
/* The complete admitted OAM prefix is valid only under the raster
 * cache's exact key and dispatcher lifetime. GBDK shadow OAM lives
 * in fixed WRAM; the bank-6 copy never leaves the stack remapped.
 * Clear every slot just as on a miss, then restore only the admitted
 * prefix. Hidden slots have canonical zero records on both paths. */
typedef char oam_record_size[(sizeof(shadow_OAM[0])==4u)?1:-1];
void st_local_markers_restore(void) ST_GAME_BANKED {
    uint8_t count;
    st_local_marker_copy(&count,0u,1u,1u);
    if(count>39u)count=39u;
    local_markers_begin();
    st_local_marker_copy((uint8_t *)&shadow_OAM[1],1u,(uint16_t)count*4u,1u);
    SHOW_SPRITES;
}
#endif
