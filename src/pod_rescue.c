/* Native rescue cutaway. No waits, game mutations or random draws.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 79
#include <gb/gb.h>
#include <gb/cgb.h>
#include "pod_ui.h"
#include "pod_rescue_tiles.h"
#include "ship_catalog.h"

static const palette_color_t obj_inks[]={
    0,RGB(6,10,17),RGB(15,22,27),RGB(31,31,28),
    0,RGB(1,10,18),RGB(1,25,29),RGB(22,31,31),
    0,RGB(15,5,7),RGB(31,13,5),RGB(31,28,14)
};
/* 3x4 capsule, three ignition points, then eight radial fragments.
 * The initial sparks retire before the capsule covers their scanline. */
static const uint8_t materials[]={0,0,0,0,1,0,2,2,2,2,2,2};
static const int8_t dx[]={-3,-2,1,3,4,-4,-1,2};
static const int8_t dy[]={-2,2,-3,2,-1,1,3,3};

void st_eject_begin(void) ST_MAIN_BANKED {
    uint8_t i,hull=st_lost_hull<ST_BUYABLE_SHIPS?st_lost_hull:0u;
    HIDE_SPRITES;
    SPRITES_8x8;
    for(i=0u;i<40u;++i)hide_sprite(i);
    set_sprite_palette(0u,3u,obj_inks);
    set_sprite_data(0u,sizeof(rescue_obj)/16u,rescue_obj);
    for(i=0u;i<12u;i++){set_sprite_tile(i,i);set_sprite_prop(i,materials[i]);}
    for(i=12u;i<20u;i++){set_sprite_tile(i,12u);set_sprite_prop(i,2u);}
    /* BG1 0..95 alternates two 8x6 blast buffers. The first image
     * is a 6x4 enlargement of the destroyed ship's flight silhouette. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,24u,hulls+(uint16_t)hull*384u);
    fill_bkg_rect(4u,8u,6u,4u,9u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(4u,8u,6u,4u,hull_map);
    for(i=20u;i<40u;i++){
        set_sprite_tile(i,i%5u?14u:12u);
        set_sprite_prop(i,i%3u?0u:1u);
        move_sprite(i,10u+(uint8_t)(i*47u)%150u,26u+(uint8_t)(i*29u)%93u);
    }
    SHOW_SPRITES;
}
static void explosion(uint8_t n){
    uint8_t first=n&1u?0u:48u;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(first,48u,blast+(uint16_t)n*768u);
    if(!n)fill_bkg_rect(3u,7u,8u,6u,10u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(3u,7u,8u,6u,blast_map+first);
}
void st_eject_tick(uint8_t t) ST_MAIN_BANKED {
    uint8_t i,x,y,u;
    if(t<24u){
        if(t==3u)move_sprite(12u,54u,91u);
        if(t==10u)move_sprite(13u,71u,94u);
        if(t==16u)move_sprite(14u,62u,86u);
        return;
    }
    u=t-24u;
    if(!u){
        for(i=12u;i<20u;i++)set_sprite_tile(i,13u);
    }
    /* Spring separation, thrust, then coast above the debris. */
    x=52u+(u<76u?u*3u/4u:57u);
    y=u<32u?80u-(u*3u/2u):32u-(u-32u)/9u;
    for(i=0u;i<12u;i++)move_sprite(i,x+8u*(i%3u),y+8u*(i/3u));
    if(u&4u)hide_sprite(10u);
    if(u<64u){
        for(i=0u;i<8u;i++){
            int16_t px=60+dx[i]*(int16_t)(u>>1u);
            int16_t py=92+dy[i]*(int16_t)(u>>1u);
            if(px<8 || px>160 || py<24 || py>120)hide_sprite(i+12u);
            else move_sprite(i+12u,(uint8_t)px,(uint8_t)py);
        }
    }else if(u==64u)for(i=12u;i<20u;i++)hide_sprite(i);
    if(u<66u && u%6u==0u)explosion(u/6u);
}
