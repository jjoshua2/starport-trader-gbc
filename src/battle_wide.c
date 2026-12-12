/* Full-area automatic combat scene. GPL-2.0-or-later.
 * Ordinary catalog hulls only. Detailed/rare/terminal contacts still use
 * the existing compact scene. All inputs and turn timing stay in main.
 */
#pragma bank 17
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "cinematic.h"
#include "wide_battle_tiles.h"
#ifdef ST_WIDE_PACKED_ART
#include "wide_mask_decode.h"
#endif

#define WIDE_PLAYER 128u
#define WIDE_ENEMY 156u
#define WIDE_EFFECT 184u

/* 8x16 mode: two rows of seven cells each, disjoint vertical bands.
 * 28 hull objects, four transient effects and up to eight shield corners.
 * Each player scanline: seven hulls + two aura cells + at most one
 * hit/thrust cell. Y bands remain fixed, so horizontal motion cannot
 * cause a scanline overflow. Enemy shield state is not persistent. */
static uint8_t wide_flip,player_x,enemy_x,player_step,enemy_step;
static uint8_t aura_ring,aura_x;
#define WIDE_AURA 208u
/* Native 8x16 corner motifs; use OBJ X/Y flips for the other edges. */
static const uint8_t aura_patterns[128u]={
    /* energy */
    0x01,0x01,0x00,0x06,0x00,0x08,0x00,0x10,0x00,0x20,0x00,0x20,0x00,0x40,0x00,0x40,
    0x80,0x00,0x00,0x80,0x00,0x80,0x00,0x80,0x00,0x80,0x00,0x80,0x80,0x00,0x80,0x00,
    /* reflective */
    0x03,0x03,0x00,0x0c,0x02,0x10,0x04,0x20,0x08,0x40,0x10,0x40,0x10,0x80,0x20,0x80,
    0x20,0x80,0x20,0x80,0x20,0x80,0x20,0x80,0x20,0x80,0x20,0x80,0x20,0x80,0x20,0x80,
    /* lightning */
    0x01,0x01,0x02,0x06,0x08,0x08,0x10,0x30,0x10,0x10,0x20,0x60,0x20,0x20,0x40,0x40,
    0x40,0xc0,0x40,0x40,0x80,0x80,0x40,0x40,0x80,0x80,0x40,0xc0,0x40,0x40,0x80,0x80,
    /* low */
    0x01,0x00,0x02,0x00,0x00,0x00,0x10,0x00,0x20,0x00,0x00,0x00,0x00,0x00,0x40,0x00,
    0x80,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x80,0x00,
};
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
/* A revealed motion beat changes only OAM X positions, not VRAM data,
 * tile selection or palette. Vertical staging stays identical. */
static void move_wide_ship(uint8_t first,uint8_t x,uint8_t y){
    uint8_t row,col;
    for(row=0u;row<2u;row++)for(col=0u;col<7u;col++)
        move_sprite(first+row*7u+col,x+8u+col*8u,y+16u+row*16u);
}
static uint8_t ship_step(uint8_t ship){
    uint8_t size=st_shiptypes[ship].size;
    return size<=1u?4u:size<=2u?2u:1u;
}
/* Optional measured compression path. Raw remains the default on the
 * expanded ROM; no decode or new scratch allocation on default builds. */
static void load_wide_hull(uint8_t tile,uint8_t hull){
#ifndef ST_WIDE_PACKED_ART
    set_sprite_data(tile,28u,wide_hulls[hull]);
#else
    const uint8_t *src=wide_hull_packed+wide_hull_offsets[hull];
    uint8_t chunk[64u],batch;
    for(batch=0u;batch<7u;batch++){
#ifdef ST_WIDE_C_REFERENCE
        src=wide_decode_c(src,chunk);
#else
        src=wide_decode_asm(src,chunk);
#endif
        set_sprite_data(tile,4u,chunk);
        tile+=4u;
    }
#endif
}
#ifdef ST_WIDE_DIRECT_DMA
/* Foreground only, LCD stays on, no HBlank DMA. The linker places the
 * data-only object first in bank 17. A bad alignment or unsafe window
 * falls back to the ordinary library copy; never round the pointer down.
 * The fixed-bank VBlank handler does not change ROM/VRAM banks.
 */
static uint8_t dma_source_ok(const uint8_t *p,uint16_t size){
    uint16_t a=(uint16_t)p;
    return !(a&15u) && a>=0x4000u && a<=0x8000u-size;
}
/* Public symbol for the opt-in A/B emulator hook; same-bank call only. */
void st_wide_dma_transfer(const uint8_t *p,uint8_t tile,uint8_t count){
    uint16_t a=(uint16_t)p;
    HDMA1_REG=(uint8_t)(a>>8u);
    HDMA2_REG=(uint8_t)a;
    HDMA3_REG=tile>>4u;
    HDMA4_REG=tile<<4u;
    HDMA5_REG=count-1u;
}
/* A full sound callback can return on LY 148, too late for two
 * hulls. Use the local chart's last-visible-line rendezvous instead.
 * Keep IRQs enabled until line 143 and abandon a missed window. */
static uint8_t approach_vblank(void){
    uint8_t line=LY_REG;
    while(line>146u){
        if(!(LCDC_REG&0x80u))return 0u;
        line=LY_REG;
    }
    while(line<143u){
        if(!(LCDC_REG&0x80u))return 0u;
        line=LY_REG;
    }
    return line<=146u;
}
static uint8_t try_wide_dma(uint8_t player,uint8_t enemy){
    const uint8_t *p=wide_hulls[player],*e=wide_hulls[enemy];
    uint8_t fx_done=0u,ships_done=0u;
    if(!dma_source_ok(p,448u) || !dma_source_ok(e,448u) ||
       !dma_source_ok(wide_fx,384u) || !(HDMA5_REG&0x80u))return 0u;
    if(!approach_vblank())return 0u;
    disable_interrupts();
    while(LY_REG==143u && (LCDC_REG&0x80u)){}
    /* Recheck with the same conservative two-hull deadline. */
    if((LCDC_REG&0x80u) && (HDMA5_REG&0x80u) && LY_REG>=144u && LY_REG<=146u){
        st_wide_dma_transfer(p,WIDE_PLAYER,28u);
        st_wide_dma_transfer(e,WIDE_ENEMY,28u);
        ships_done=1u;
        /* 24 effect blocks need about two more scanlines. */
        if(LY_REG>=144u && LY_REG<=149u){
            st_wide_dma_transfer(wide_fx,WIDE_EFFECT,24u);
            fx_done=1u;
        }
    }
    enable_interrupts();
    if(ships_done && !fx_done)set_sprite_data(WIDE_EFFECT,24u,wide_fx);
    return ships_done;
}
#endif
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
#ifdef ST_WIDE_DIRECT_DMA
    if(!try_wide_dma(g->ship_type,enemy))
#endif
    {
        load_wide_hull(WIDE_PLAYER,g->ship_type);
        load_wide_hull(WIDE_ENEMY,enemy);
        set_sprite_data(WIDE_EFFECT,24u,wide_fx);
    }
    /* Always load the neutral energy arc for observed enemy absorption.
     * Other styles are needed only if our ship has an installed shield. */
    set_sprite_data(WIDE_AURA,st_game_shield_total(g,1u)?8u:2u,aura_patterns);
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
    wide_flip=0u;player_x=8u;enemy_x=96u;
    player_step=ship_step(g->ship_type);enemy_step=ship_step(enemy);
    aura_ring=255u;aura_x=player_x;
    wide_ship(0u,WIDE_PLAYER,0u,player_x,80u,0u);
    wide_ship(14u,WIDE_ENEMY,3u,enemy_x,24u,1u);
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
static void update_aura(uint8_t ring){
    uint8_t tile,i;
    if(ring==aura_ring && player_x==aura_x)return;
    aura_ring=ring;aura_x=player_x;
    if(ring==255u){
        for(i=32u;i<36u;i++)hide_sprite(i);
        return;
    }
    tile=WIDE_AURA+(ring==252u?2u:ring==253u?4u:ring==254u?6u:0u);
    fx(32u,tile,2u,player_x-8u,80u);
    fx(33u,tile,2u|S_FLIPX,player_x+56u,80u);
    fx(34u,tile,2u|S_FLIPY,player_x-8u,96u);
    fx(35u,tile,2u|S_FLIPX|S_FLIPY,player_x+56u,96u);
}
void st_battle_wide_effects(uint8_t frame,uint8_t action,uint8_t flags,uint8_t reduced,
                            uint8_t own_shot,uint8_t enemy_shot,uint8_t own_ring) __banked {
    uint8_t flip=(uint8_t)(action==ST_ENC_ACTION_FLEE && frame<16u && !reduced);
    uint8_t beat=(uint8_t)(action && !reduced && (frame==4u || frame==8u || frame==12u));
    uint8_t px=8u,ex=96u;
    if(beat){
        /* Small ships close faster; large ships barely drift. No RNG or
         * hidden opponent data and no motion until the accepted reveal. */
        if(action==ST_ENC_ACTION_ATTACK)px+=frame==12u?player_step>>1u:player_step;
        ex-=frame==12u?enemy_step>>1u:enemy_step;
    }
    if(flip!=wide_flip){
        wide_flip=flip;
        wide_ship(0u,WIDE_PLAYER,0u,px,80u,flip);
    }else if(px!=player_x)move_wide_ship(0u,px,80u);
    if(ex!=enemy_x)move_wide_ship(14u,ex,24u);
    player_x=px;enemy_x=ex;
    update_aura(own_ring);
    /* Avoid drawing thrust and shield corner on the same pixels. */
    if(flip)fx(28u,204u+2u*((frame>>2u)&1u),4u|S_FLIPX,player_x+48u,96u);
    else hide_sprite(28u);
    /* The wide battle is a committed-round visualization: a launch
     * and crossing beat followed by an impact beat. Keep both projectiles
     * inside the 24px corridor (56..79), outside the 7+2 hull/arc bands.
     * A return shot is shown only when damage to us was actually revealed.
     * Slot 36 becomes the upper-left enemy arc on the impact beat. */
    if(!reduced && action==ST_ENC_ACTION_ATTACK && frame<8u){
        fx(29u,wide_tile(own_shot),4u,frame?80u:player_x+56u,frame?60u:64u);
    }else hide_sprite(29u);
    if(!reduced && action && frame<8u && (flags&3u)){
        fx(36u,wide_tile(enemy_shot),4u|S_FLIPX,frame?72u:enemy_x-8u,frame?60u:56u);
    }else hide_sprite(36u);
    /* Impacts occupy the second half of the existing 16-frame sequence.
     * Reduced motion renders the same revealed results without shots. */
    if(action && ((frame>=8u && frame<16u) || reduced)){
        if(flags&3u)fx(30u,wide_tile((flags&2u)?220u:own_ring),(flags&2u)?4u:2u,player_x+48u,80u);
        else hide_sprite(30u);
        if(flags&8u)fx(31u,194u,4u,enemy_x+8u,32u);
        else hide_sprite(31u);
        if(flags&4u){
            /* Observable absorption only. Neutral blue arcs don't reveal
             * the opponent's equipment class or remaining capacity.
             * In either row: seven hull + two arcs + one hull spark. */
            fx(36u,WIDE_AURA,2u,enemy_x-8u,24u);
            fx(37u,WIDE_AURA,2u|S_FLIPX,enemy_x+56u,24u);
            fx(38u,WIDE_AURA,2u|S_FLIPY,enemy_x-8u,40u);
            fx(39u,WIDE_AURA,2u|S_FLIPX|S_FLIPY,enemy_x+56u,40u);
        }else{
            hide_sprite(36u);hide_sprite(37u);hide_sprite(38u);hide_sprite(39u);
        }
    }else{
        hide_sprite(30u);hide_sprite(31u);
        hide_sprite(37u);hide_sprite(38u);hide_sprite(39u);
    }
}
