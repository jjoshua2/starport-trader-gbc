/* Full-area automatic combat scene. GPL-2.0-or-later.
 * Ordinary catalog hulls only. Detailed/rare/terminal contacts still use
 * the existing compact scene. All inputs and turn timing stay in main.
 */
#pragma bank 11
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "cinematic.h"
#include "wide_battle_tiles.h"

#define WIDE_PLAYER 128u
#define WIDE_ENEMY 156u
#define WIDE_EFFECT 184u

/* 8x16 mode: two rows of seven cells each, disjoint vertical bands.
 * 28 hull objects, four effects; <=9 on any scanline even during retreat. */
static uint8_t wide_flip;
static const uint8_t star_map[220u]={
    11u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,9u,9u,9u,11u,10u,9u,
    9u,10u,9u,9u,9u,9u,9u,9u,9u,11u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,
    9u,11u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,9u,9u,11u,9u,
    9u,9u,9u,10u,9u,9u,9u,9u,9u,9u,11u,9u,10u,9u,9u,9u,9u,9u,9u,9u,
    9u,9u,11u,9u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,9u,11u,
    9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,9u,11u,9u,9u,10u,9u,9u,9u,9u,9u,
    9u,9u,9u,11u,9u,9u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,
    9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,9u,11u,9u,9u,9u,10u,9u,9u,9u,
    9u,9u,9u,9u,11u,9u,9u,9u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,
    10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,9u,9u,9u,11u,9u,9u,9u,9u,10u,9u,
    9u,10u,9u,9u,9u,11u,9u,9u,9u,9u,10u,9u,9u,9u,9u,9u,9u,9u,9u,10u,
};
static const uint8_t stars[48u]={
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0x20,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0x08,0,0x1c,0x08,0x08,0,0,0,0,0,0,0
};
static const palette_color_t panels[2][4]={
    {RGB(2,4,10),RGB(7,13,20),RGB(14,22,26),RGB(28,31,29)},
    {RGB(4,9,14),RGB(9,16,22),RGB(18,24,26),RGB(31,29,22)}
};
static void wide_ship(uint8_t first,uint8_t tile,uint8_t palette,uint8_t x,uint8_t y,uint8_t flip){
    uint8_t row,col,id;
    for(row=0u;row<2u;row++)for(col=0u;col<7u;col++){
        id=first+row*7u+col;
        set_sprite_tile(id,tile+2u*(row*7u+(flip?6u-col:col)));
        set_sprite_prop(id,S_BANK|palette|(flip?S_FLIPX:0u));
        move_sprite(id,x+8u+col*8u,y+16u+row*16u);
    }
}
/* No full-hull WRAM buffer: expand four tiles at a time, in stack-local
 * 64-byte batches. Source and routine stay in bank 11. Only scene entry
 * uses this decoder; no per-round decompression or gameplay calls. */
static void load_wide_hull(uint8_t tile,uint8_t hull){
#ifdef ST_WIDE_RAW_ART
    set_sprite_data(tile,28u,wide_hulls[hull]);
#else
    const uint8_t *src=wide_hull_packed+wide_hull_offsets[hull];
    uint8_t chunk[64u],batch,group,i,mask,*dst;
    for(batch=0u;batch<7u;batch++){
        dst=chunk;
        for(group=0u;group<8u;group++){
            mask=*src++;
            for(i=0u;i<8u;i++){
                *dst++=(mask&1u)?*src++:0u;
                mask>>=1u;
            }
        }
        set_sprite_data(tile,4u,chunk);
        tile+=4u;
    }
#endif
}
void st_battle_wide_open(const STGame *g) __banked {
    uint8_t i,kind=g->encounter.kind;
    uint8_t enemy=g->encounter.session.opponent.ship.ship_type;
    HIDE_SPRITES;
    for(i=0u;i<40u;i++)hide_sprite(i);
    SPRITES_8x16;
    st_battle_base_palettes();
    st_battle_style(g,kind==ST_ENC_PIRATE?1u:kind==ST_ENC_POLICE?2u:3u);
    set_bkg_palette(3u,2u,panels[0]);
    VBK_REG=VBK_ATTRIBUTES;
    load_wide_hull(WIDE_PLAYER,g->ship_type);
    load_wide_hull(WIDE_ENEMY,enemy);
    set_sprite_data(WIDE_EFFECT,24u,wide_fx);
    set_bkg_data(9u,3u,stars);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,3u,20u,11u,star_map);
    fill_bkg_rect_attributes(0u,3u,20u,11u,0x0bu);
    fill_bkg_rect(0u,0u,20u,3u,0u);
    fill_bkg_rect(0u,14u,20u,4u,0u);
    fill_bkg_rect_attributes(0u,0u,20u,3u,4u);
    fill_bkg_rect_attributes(0u,14u,20u,4u,4u);
    fill_bkg_rect(0u,3u,12u,1u,0u);
    fill_bkg_rect_attributes(0u,3u,12u,1u,0u);
    VBK_REG=VBK_TILES;
    gotoxy(0u,3u);printf("%s",st_shiptypes[enemy].name);
    wide_flip=0u;
    wide_ship(0u,WIDE_PLAYER,0u,8u,80u,0u);
    wide_ship(14u,WIDE_ENEMY,3u,96u,24u,1u);
    SHOW_SPRITES;
}
static uint8_t wide_tile(uint8_t old){
    if(old==221u)return 184u;
    if(old==250u)return 186u;
    if(old==222u)return 188u;
    if(old==223u)return 190u;
    if(old==219u)return 192u;
    if(old==220u)return 194u;
    return 196u+2u*(old-252u);
}
static void fx(uint8_t id,uint8_t tile,uint8_t prop,uint8_t x,uint8_t y){
    set_sprite_tile(id,tile);
    set_sprite_prop(id,S_BANK|prop);
    move_sprite(id,x+8u,y+16u);
}
void st_battle_wide_effects(uint8_t frame,uint8_t action,uint8_t flags,uint8_t reduced,
                            uint8_t own_shot,uint8_t enemy_shot,uint8_t own_ring) __banked {
    uint8_t flip=(uint8_t)(action==ST_ENC_ACTION_FLEE && frame<16u && !reduced);
    if(flip!=wide_flip){
        wide_flip=flip;
        wide_ship(0u,WIDE_PLAYER,0u,8u,80u,flip);
    }
    if(flip)fx(28u,204u+2u*((frame>>2u)&1u),4u|S_FLIPX,64u,96u);
    else hide_sprite(28u);
    if(!reduced && action && frame==4u && (flags&3u))
        fx(29u,wide_tile(enemy_shot),4u|S_FLIPX,80u,56u);
    else if(!reduced && action==ST_ENC_ACTION_ATTACK && frame<8u)
        fx(29u,wide_tile(own_shot),4u,64u+frame*8u,64u-frame*2u);
    else hide_sprite(29u);
    if(action && (frame<8u || reduced) && (flags&3u))
        fx(30u,wide_tile((flags&2u)?220u:own_ring),(flags&2u)?4u:2u,64u,80u);
    else hide_sprite(30u);
    if(action && (frame<8u || reduced) && (flags&12u))
        fx(31u,wide_tile((flags&8u)?220u:219u),(flags&8u)?4u:2u,88u,32u);
    else hide_sprite(31u);
}
