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

/* Local traffic shares the courier's two OBJ slots, palette and bank.
 * The first flyby prepares the plane. Only the local patterns change.
 * Coordinates are screen pixels, keeping y=48..55 free for notices. */
static const uint8_t port_tiles[][16]={
    /* Gulls */
    {0x81,0x81,0x42,0x42,0x24,0x24,0x18,0x18,0,0,0,0,0,0,0,0},
    {0,0,0xe7,0xe7,0x18,0x18,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0x18,0x18,0x24,0x24,0x42,0x42,0,0,0,0,0,0},
    /* Grain trailer and tractor */
    {0,0,0x36,0x36,0x5d,0x7f,0x80,0x7f,0x40,0x7f,0x7f,0,0x22,0x11,0x33,0},
    {0x38,0x38,0x2a,0x10,0x2a,0x10,0x7e,0x3f,0xd8,0x27,0xbf,0x40,0xe5,0x02,0x07,0},
    /* Pennants */
    {0xf8,0x7c,0xcf,0x7f,0xc2,0x7e,0xf8,0x7c,0x80,0,0x80,0,0x80,0,0x80,0},
    {0xe1,0x73,0xdf,0x7f,0xc0,0x7e,0xe4,0x7c,0x80,0,0x80,0,0x80,0,0x80,0},
    {0xc2,0x46,0xff,0x7f,0xc7,0x7f,0xcc,0x7c,0x80,0,0x80,0,0x80,0,0x80,0},
    /* Steam */
    {0,0,0,0,0,0,0x10,0x10,0x30,0x38,0,0x10,0,0,0,0},
    {0,0,0x18,0x18,0x34,0x3c,0x60,0x7e,0,0x3c,0,0x18,0,0,0,0},
    {0,0x18,0,0x64,0x08,0x4a,0,0x0c,0,0x64,0,0x38,0,0,0,0},
    {0,0x20,0,0x04,0,0x80,0,0x01,0,0x20,0,0x04,0,0,0,0},
    /* Winch cable and cargo */
    {0x10,0,0x10,0,0x10,0,0x10,0,0x10,0,0x10,0,0x10,0,0x10,0},
    {0x10,0,0x38,0x10,0x44,0,0xff,0x7e,0xd1,0x6e,0xc9,0x76,0xc5,0x7a,0xff,0},
    /* Light on the glass */
    {0,0x02,0x02,0x02,0x02,0x06,0x04,0x06,0x04,0x0e,0x08,0x0c,0x08,0x1c,0x10,0x18},
    {0,0x10,0x20,0x30,0x20,0x20,0x40,0x60,0,0x40,0,0x80,0,0,0,0},
    /* Express */
    {0,0,0x0f,0x0f,0x10,0x1f,0x26,0x39,0x7f,0x60,0xe0,0xff,0xff,0,0,0x30},
    {0,0,0xfe,0xfe,0x01,0xff,0x6d,0x92,0xff,0,0x01,0xff,0xff,0,0,0x06},
    /* Orbital pods */
    {0,0,0x38,0,0x7c,0x38,0xc6,0x7c,0x7c,0,0x20,0x30,0,0,0,0},
    {0,0,0,0,0x38,0,0x6c,0x38,0x38,0,0,0x10,0,0,0,0},
};
static void port_sprite(uint8_t id,uint8_t x,uint8_t y,uint8_t tile){
    set_sprite_tile(id,tile);
    move_sprite(id,x+8u,y+16u);
}
void st_dock_activity(uint8_t tech,uint8_t elapsed) __banked {
    /* One local pass every eight seconds. Most motion is half speed,
     * but compute long flights per frame to avoid a three-pixel hitch. */
    uint8_t step=elapsed>>1u;
    static const uint8_t flap[]={0,1,2,1};
    static const uint8_t ripple[]={5,6,7,6};
    static const uint8_t arc[]={0,2,3,4,5,6,7,7,7,7,6,5,4,3,2,0};
    uint8_t x,y,i;
    if(!elapsed){
        VBK_REG=VBK_ATTRIBUTES;
        set_sprite_data(0u,sizeof(port_tiles)/16u,port_tiles[0]);
        VBK_REG=VBK_TILES;
    }
    switch(tech){
    case 0u: /* Two birds beating their wings out of step. */
        x=elapsed+step;
        y=39u-arc[step>>2u];
        port_sprite(0u,x-8u,y,flap[(step>>2u)&3u]);
        port_sprite(1u,x-16u,y+3u,flap[((step>>2u)+1u)&3u]);
        break;
    case 1u: /* Freight on the field road behind the berth. */
        x=elapsed+step;
        port_sprite(0u,x-16u,80u,3u);
        port_sprite(1u,x-8u,80u,4u);
        break;
    case 2u:
        port_sprite(0u,109u,56u,ripple[(step>>3u)&3u]);
        port_sprite(1u,147u,56u,ripple[((step>>3u)+1u)&3u]);
        break;
    case 3u: /* Two staggered puffs from the pipe manifold. */
        for(i=0u;i<2u;i++){
            uint8_t age=step-i*16u;
            if(age<48u)port_sprite(i,120u+(age>>3u),81u-(age>>1u),8u+age/12u);
            else hide_sprite(i);
        }
        break;
    case 4u: /* Lower a crate from the boom, then rewind. */
        y=73u+arc[step>>2u];
        port_sprite(0u,48u,y-8u,12u);
        port_sprite(1u,48u,y,13u);
        break;
    case 5u: /* A narrow reflection travels across the glazed concourse. */
        x=120u+(step>>1u);
        port_sprite(0u,x,70u,14u);
        port_sprite(1u,x,78u,15u);
        break;
    case 6u:
        /* The express overtakes the farm traffic. Keep it off screen
         * during the extra lead-in, without wrapping the sprite X. */
        if(elapsed<20u || elapsed>=108u){HIDE_SPRITES;return;}
        x=160u-2u*(elapsed-20u);
        port_sprite(0u,x,28u,16u);
        port_sprite(1u,x+8u,28u,17u);
        break;
    case 7u: /* Two transfers leave the orbital hub along its spokes. */
        x=step>>1u;
        y=37u-(step>>3u);
        port_sprite(0u,62u-x,y,18u);
        port_sprite(1u,62u+x,y,19u);
        break;
    }
    SHOW_SPRITES;
}
