/* Larger owned-hull berth artwork. No runtime scaling or save state.
 * GPL-2.0-or-later. */
#pragma bank 19
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_catalog.h"
#include "dock_hull.h"
#include "cinematic.h"
#define HANGAR_HULLS ST_BUYABLE_SHIPS
#include "dock_hull_tiles.h"
#include "dock_nameplate_tiles.h"
/* Display-only condition bands. Every missing hull point is visible;
 * no division or percentage rounding can hide light damage. */
void st_upload_dock_hull(uint8_t ship_type,uint16_t hull,uint16_t maximum) __banked {
    uint8_t state;
    if(ship_type>=ST_BUYABLE_SHIPS)return;
    state=hull>=maximum?0u:hull>maximum/2u?1u:hull>maximum/4u?2u:3u;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(224u,ST_DOCK_HULL_COUNT,dock_hull_patterns[ship_type][state]);
    set_bkg_data(242u,ST_DOCK_NAMEPLATE_COUNT,dock_nameplate_patterns[ship_type]);
    VBK_REG=VBK_TILES;
}

/* Local OBJ overlay only: approved BG hull bytes remain immutable.
 * Bank-1 tile IDs 251..254 follow the owned hull 224..241 and nameplate
 * 242..250; the plaque remains at 255. The effect owns the last two OAM slots on this page;
 * other scenes restore their own palettes and object state. */
#define ST_DOCK_FIRE_TILE 251u
#if ST_DOCK_FIRE_TILE < (242u + ST_DOCK_NAMEPLATE_COUNT) || (ST_DOCK_FIRE_TILE + 4u) > 255u
#error Dock fire overlaps the nameplate or plaque
#endif
#define ST_DOCK_FIRE_FIRST 38u
static const palette_color_t dock_fire_ink[4]={
    RGB(0,0,0),RGB(24,6,1),RGB(31,15,2),RGB(31,30,10)
};
static const uint8_t dock_fire_tiles[64u]={
    0x00,0x00,0x00,0x00,0x00,0x10,0x00,0x18,0x10,0x38,0x18,0x3c,0x24,0x18,0x10,0x00,
    0x00,0x00,0x00,0x08,0x00,0x18,0x08,0x38,0x18,0x3c,0x58,0x3c,0x24,0x18,0x10,0x00,
    0x00,0x10,0x00,0x18,0x00,0x38,0x10,0x38,0x38,0x7c,0x5a,0x3c,0x24,0x18,0x10,0x00,
    0x00,0x00,0x00,0x20,0x00,0x30,0x10,0x38,0x18,0x7c,0x5a,0x3c,0x24,0x18,0x10,0x00,
};
/* Pixel anchors inside the approved heavy/critical hull breaches,
 * relative to the 48x24 deck patch at (48,96). */
static const uint8_t dock_fire_anchors[ST_BUYABLE_SHIPS][4]={
    {18u,10u,27u,13u},
    {17u,9u,24u,11u},
    {17u,9u,28u,14u},
    {15u,9u,28u,13u},
    {15u,8u,29u,14u},
    {14u,8u,31u,14u},
    {16u,8u,23u,10u},
    {16u,7u,29u,14u},
    {14u,7u,30u,14u},
    {16u,7u,28u,14u},
};
static uint8_t fire_count,fire_clock,fire_static;

void st_dock_fire_clear(void) __banked {
    if(!fire_count)return;
    HIDE_SPRITES;
    hide_sprite(ST_DOCK_FIRE_FIRST);
    hide_sprite(ST_DOCK_FIRE_FIRST+1u);
    fire_count=0u;
}
void st_dock_fire_begin(uint8_t ship,uint16_t hull,uint16_t maximum,uint8_t reduced) __banked {
    const uint8_t *anchor;
    uint8_t i;
    if(ship>=ST_BUYABLE_SHIPS || !maximum)return;
    /* Damage indicators retain exclusive control of the object plane. */
    if(hull>maximum/2u){
        if(!reduced)st_cinematic_detail(ST_DETAIL_TRAFFIC);
        return;
    }
    /* A prior cinematic may have hidden the entire OBJ plane without
     * clearing every sprite. Hide all stale slots before enabling it. */
    HIDE_SPRITES;
    SPRITES_8x8;
    for(i=0u;i<40u;i++)hide_sprite(i);
    fire_count=hull<=maximum/4u?2u:1u;
    fire_clock=0u;fire_static=reduced;
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(ST_DOCK_FIRE_TILE,4u,dock_fire_tiles);
    VBK_REG=VBK_TILES;
    set_sprite_palette(7u,1u,dock_fire_ink);
    anchor=dock_fire_anchors[ship];
    for(i=0u;i<fire_count;i++){
        uint8_t slot=ST_DOCK_FIRE_FIRST+i;
        set_sprite_prop(slot,S_BANK|7u);
        set_sprite_tile(slot,ST_DOCK_FIRE_TILE+(i?2u:0u));
        /* GBC OAM origin offsets (+8,+16); base of flame at (3,6). */
        move_sprite(slot,53u+anchor[2u*i],106u+anchor[2u*i+1u]);
    }
    SHOW_SPRITES;
}
void st_dock_fire_tick(void) __banked {
    uint8_t frame;
    if(!fire_count || fire_static)return;
    ++fire_clock;
    if(fire_clock&7u)return;
    frame=(fire_clock>>3u)&3u;
    set_sprite_tile(ST_DOCK_FIRE_FIRST,ST_DOCK_FIRE_TILE+frame);
    if(fire_count==2u)set_sprite_tile(ST_DOCK_FIRE_FIRST+1u,
        ST_DOCK_FIRE_TILE+((frame+2u)&3u));
}
