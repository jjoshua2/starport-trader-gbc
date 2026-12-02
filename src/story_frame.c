/* Native star-metal frame for narrative panels. GPL-2.0-or-later.
 * Small page-local patterns, shared by guides and event illustrations. */
#pragma bank 31
#include <gb/gb.h>
#include <gb/cgb.h>
#include "story_frame.h"
#define ST_FRAME_SIDE 240u
#define ST_FRAME_TOP 241u
#define ST_FRAME_RAIL 242u
#define ST_FRAME_STAR 243u
#define ST_FRAME_FOOT 244u
static const uint8_t frame_tiles[80]={
    0x40,0x00,0x40,0x00,0x10,0x40,0x40,0x00,0x40,0x00,0x50,0x40,0x40,0x00,0x40,0x00,
    0x00,0x00,0x7f,0x00,0x40,0x3f,0x40,0x00,0x40,0x00,0x10,0x40,0x40,0x00,0x40,0x00,
    0x00,0x00,0x00,0x00,0xff,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x10,0x00,0x28,0x10,0x54,0x38,0xbb,0x7c,0x54,0x38,0x28,0x10,0x10,0x00,0x00,0x00,
    0x40,0x00,0x40,0x00,0x10,0x40,0x40,0x3f,0x7f,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
static const uint8_t frame_rail[20]={
    244u,242u,242u,243u,242u,242u,242u,242u,242u,243u,
    243u,242u,242u,242u,242u,242u,243u,242u,242u,244u
};
void st_story_frame(uint8_t first,uint8_t last,uint8_t rail) __banked {
    uint8_t height;
    if(first>=last || last>=18u || rail>=18u || rail<=last)return;
    height=last-first+1u;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(ST_FRAME_SIDE,5u,frame_tiles);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,first,1u,height,ST_FRAME_SIDE);
    fill_bkg_rect(19u,first,1u,height,ST_FRAME_SIDE);
    set_bkg_tile_xy(0u,first,ST_FRAME_TOP);
    set_bkg_tile_xy(19u,first,ST_FRAME_TOP);
    set_bkg_tile_xy(0u,last,ST_FRAME_FOOT);
    set_bkg_tile_xy(19u,last,ST_FRAME_FOOT);
    set_bkg_tiles(0u,rail,20u,1u,frame_rail);
    fill_bkg_rect_attributes(0u,first,1u,height,8u);
    fill_bkg_rect_attributes(19u,first,1u,height,0x28u);
    fill_bkg_rect_attributes(0u,rail,20u,1u,8u);
    fill_bkg_rect_attributes(19u,rail,1u,1u,0x28u);
    VBK_REG=VBK_TILES;
}
