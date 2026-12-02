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
    uint8_t i;
    for(i=0u;i<40u;i++)hide_sprite(i);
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
void st_local_markers_draw(const STGame *g,const STLocalPoint *points,uint8_t n) ST_GAME_BANKED {
    uint8_t scanlines[ST_LOCAL_HEIGHT],i,pass,slot=1u;
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    uint8_t records[ST_LOCAL_MARKER_CACHE_BYTES];
#endif
    memset(scanlines,0,sizeof(scanlines));
    local_markers_begin();
    /* Home first, then all reachable stops, then distant worlds.
     * Reserve OAM slot zero and one slot on every scanline for the
     * independent moving reticle. Never exceed the hardware limit of
     * ten sprites per line. Clipped or crowded stars retain BG shape. */
    for(pass=0u;pass<3u;pass++)for(i=0u;i<n && slot<40u;i++){
        const STLocalPoint *p=&points[i];
        uint8_t home=(uint8_t)(p->world==g->current);
        uint8_t near=(uint8_t)((p->kind&3u)==2u),y,tech,tile;
        if((home?0u:near?1u:2u)!=pass)continue;
        if(p->x<4u || p->x>=ST_LOCAL_WIDTH-4u || p->y<4u || p->y>=ST_LOCAL_HEIGHT-4u)continue;
        for(y=p->y-4u;y<p->y+4u;y++)if(scanlines[y]>=9u)break;
        if(y!=p->y+4u)continue;
        for(y=p->y-4u;y<p->y+4u;y++)++scanlines[y];
        tech=g->galaxy.systems[p->world].market.tech;
        if(tech>=ST_TECH_LEVELS)tech=0u;
        tile=home?(uint8_t)(TECH_TILE+2u+(tech&1u)):
            near?(uint8_t)(TECH_TILE+(tech&1u)):TECH_TILE+4u;
        set_sprite_tile(slot,tile);
        set_sprite_prop(slot,tech>>1u);
        move_sprite(slot,(uint8_t)(ST_LOCAL_X+p->x+4u),(uint8_t)(ST_LOCAL_Y+p->y+12u));
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
        /* Preserve the admission order and exact tile/palette. Each
         * world fits in one byte; five tile variants and four palettes
         * require only five bits. Unadmitted slots remain hidden. */
        records[slot*2u-1u]=p->world;
        records[slot*2u]=(uint8_t)((tile-TECH_TILE)|((tech>>1u)<<3u));
#endif
        ++slot;
    }
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    records[0]=slot-1u;
    /* Only the initialized prefix is live. Unused slots are always
     * hidden and a stale suffix is never read by the restore loop. */
    st_local_cache_copy(records,ST_LOCAL_MARKER_CACHE_OFFSET,(uint16_t)(slot*2u-1u),0u);
#endif
    SHOW_SPRITES;
}
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
/* Only the already admitted markers are projected on a hit. The
 * raster key and dispatcher guarantee unchanged galaxy geometry,
 * technology, fuel, quests and scale. Keep normal sprite setup and
 * hide all unused slots exactly as on a miss; selection remains live. */
void st_local_markers_restore(const STGame *g,uint8_t scale) ST_GAME_BANKED {
    uint8_t records[ST_LOCAL_MARKER_CACHE_BYTES],slot,count;
    const STSystem *home=&g->galaxy.systems[g->current];
    st_local_cache_copy(records,ST_LOCAL_MARKER_CACHE_OFFSET,sizeof(records),1u);
    count=records[0];
    if(count>39u)count=39u;
    local_markers_begin();
    for(slot=1u;slot<=count;slot++){
        uint8_t world=records[slot*2u-1u],style=records[slot*2u];
        const STSystem *w;
        int16_t dx,dy,x,y;
        if(world>=ST_SYSTEMS || (style&7u)>4u || (style>>3u)>3u)continue;
        w=&g->galaxy.systems[world];
        dx=(int16_t)w->x-home->x;dy=(int16_t)w->y-home->y;
        x=ST_LOCAL_WIDTH/2+dx+dx+(scale==3u?dx:0);
        y=ST_LOCAL_HEIGHT/2+dy+dy+(scale==3u?dy:0);
        if(x<4 || x>=ST_LOCAL_WIDTH-4 || y<4 || y>=ST_LOCAL_HEIGHT-4)continue;
        set_sprite_tile(slot,TECH_TILE+(style&7u));
        set_sprite_prop(slot,style>>3u);
        move_sprite(slot,(uint8_t)(ST_LOCAL_X+x+4),(uint8_t)(ST_LOCAL_Y+y+12));
    }
    SHOW_SPRITES;
}
#endif
