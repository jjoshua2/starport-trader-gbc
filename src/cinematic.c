/* Original Game Boy Color art and motion, copyright (C) 2026 contributors.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 8

#include <gb/gb.h>
#include <gb/cgb.h>
#include "cinematic.h"
#include "cinematic_tiles.h"
#include "battle_tiles.h"
/* Same special-contact order as the editable encounter-art source. */
enum { ART_MANTIS, ART_MONSTER, ART_DRAGONFLY, ART_SCARAB, ART_MARIE, ART_CAPTAIN, ART_BOTTLE };
#include "encounter_rules.h"
#include "encounter_session.h"
#include "hangar.h"

#define SHIP_TILES ST_FLIGHT_SHIP_TILES
#define OBJECT_TILE 224u
#define PLAYER_TILES OBJECT_TILE
#define RAIDER_TILES (OBJECT_TILE + SHIP_TILES)
#define PATROL_TILES (RAIDER_TILES + SHIP_TILES)
#define HAULER_TILES (PATROL_TILES + SHIP_TILES)
#define EXHAUST_TILE (HAULER_TILES + SHIP_TILES)
#define BEAM_TILE (EXHAUST_TILE + 2u)

#define FIRST_SHIP 0u
#define SECOND_SHIP 6u
#define EXHAUST_SPRITE 12u
#define BEAM_SPRITE 13u

/* 5x3 and 4x3 sprite rectangles. At most nine hull sprites on an
 * overlapping scanline. Shot and enemy impact use different eight-line
 * bands; the player impact sits below the enemy. Title/arrival unchanged. */
#define BATTLE_PLAYER_TILE 192u
#define BATTLE_ENEMY_TILE 207u
#define BATTLE_SPARK_TILE 219u
#define BATTLE_ENEMY_FIRST 15u
/* Wreck-only scene repurposes the enemy/effect tiles; 207..242 are
 * disjoint from the live player (192..206). No live shot/impact sprites. */
#define BATTLE_WRECK_TILE 231u
#define BATTLE_THRUST 27u
#define BATTLE_BEAM 28u
#define BATTLE_PLAYER_HIT 29u
#define BATTLE_ENEMY_HIT 30u

#define SPACE RGB(2,4,10)

enum { CINE_NONE, CINE_TITLE, CINE_ARRIVAL, CINE_CONTACT };
enum { PAL_PLAYER, PAL_RAIDER, PAL_PATROL, PAL_HAULER, PAL_PLASMA, PAL_ALIEN, PAL_LEGEND, PAL_DERELICT };

static uint8_t scene;
static uint8_t frame;
static uint8_t mural_rows;
static uint8_t contact_action;
static uint8_t reduced_motion;
static uint8_t impact_flags;
static uint8_t contact_wreck;

static const palette_color_t mural_palettes[6][4] = {
    {SPACE, RGB(5,10,20), RGB(13,20,28), RGB(26,28,31)},
    {SPACE, RGB(13,10,22), RGB(25,18,10), RGB(31,28,18)},
    {SPACE, RGB(3,10,16), RGB(5,20,23), RGB(16,29,28)},
    {SPACE, RGB(9,7,19), RGB(17,12,26), RGB(29,20,30)},
    {SPACE, RGB(7,10,18), RGB(13,16,24), RGB(25,23,19)},
    {SPACE, RGB(6,9,18), RGB(11,18,24), RGB(28,22,13)},
};
static const palette_color_t arrival_palettes[3][4] = {
    {SPACE, RGB(4,12,16), RGB(5,21,23), RGB(17,30,27)},
    {SPACE, RGB(15,8,12), RGB(23,13,15), RGB(31,24,16)},
    {SPACE, RGB(10,8,19), RGB(16,14,26), RGB(25,21,31)},
};
static const palette_color_t object_palettes[8][4] = {
    {SPACE, RGB(10,14,20), RGB(17,24,27), RGB(30,31,28)},
    {SPACE, RGB(13,4,14), RGB(25,8,16), RGB(31,22,19)},
    {SPACE, RGB(6,10,22), RGB(10,19,29), RGB(20,29,31)},
    {SPACE, RGB(12,9,6), RGB(24,17,8), RGB(31,28,16)},
    {SPACE, RGB(18,8,13), RGB(31,16,9), RGB(31,29,16)},
    {SPACE, RGB(5,11,10), RGB(10,22,15), RGB(25,31,18)},
    {SPACE, RGB(14,8,8), RGB(25,18,9), RGB(31,29,20)},
    {SPACE, RGB(7,8,13), RGB(14,17,22), RGB(25,28,29)},
};

static void paint_mural(uint8_t rows, const uint8_t *tiles, const uint8_t *attrs,
                        const uint8_t *patterns, uint8_t tile_count) {
    set_bkg_palette(1, 6, mural_palettes[0]);
    set_bkg_tiles(0, 0, 20, rows, tiles);
    VBK_REG = VBK_ATTRIBUTES;
    set_bkg_data(0, tile_count, patterns);
    set_bkg_tiles(0, 0, 20, rows, attrs);
    VBK_REG = VBK_TILES;
    mural_rows = rows;
}

static void prepare_objects(void) {
    uint8_t sprite;
    set_sprite_palette(0, 8, object_palettes[0]);
    VBK_REG = VBK_ATTRIBUTES;
    set_sprite_data(OBJECT_TILE, sizeof(object_patterns) / 16u, object_patterns);
    VBK_REG = VBK_TILES;
    SPRITES_8x8;
    for (sprite = 0; sprite <= BATTLE_ENEMY_HIT; ++sprite) hide_sprite(sprite);
}

static void ship_tiles(uint8_t first, uint8_t tile, uint8_t palette, uint8_t flip) {
    uint8_t row, col;
    for (row = 0; row < 2u; ++row) {
        for (col = 0; col < 3u; ++col) {
            uint8_t sprite = first + row * 3u + col;
            set_sprite_tile(sprite, tile + row * 3u + (flip ? 2u - col : col));
            set_sprite_prop(sprite, S_BANK | palette | (flip ? S_FLIPX : 0u));
        }
    }
}

static void move_ship(uint8_t first, uint8_t x, uint8_t y) {
    uint8_t row, col;
    for (row = 0; row < 2u; ++row) {
        for (col = 0; col < 3u; ++col) {
            move_sprite(first + row * 3u + col, x + 8u + col * 8u, y + 16u + row * 8u);
        }
    }
}

static void draw_freighter(uint8_t x, uint8_t y) {
    move_ship(FIRST_SHIP, x, y);
    set_sprite_tile(EXHAUST_SPRITE, EXHAUST_TILE + ((frame >> 2u) & 1u));
    set_sprite_prop(EXHAUST_SPRITE, S_BANK | PAL_PLASMA);
    move_sprite(EXHAUST_SPRITE, x + 1u, y + 20u);
}

/* Native backdrop uses only blank areas between text. Tile bank 1
 * patterns 9..11 do not overlap the existing gauges at 0..8. */
static const uint8_t battle_stars[48]={
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0x20,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0x08,0,0x1c,0x08,0x08,0,0,0,0,0,0,0
};
static const palette_color_t battle_panels[3][4]={
    {SPACE,RGB(7,13,20),RGB(14,22,26),RGB(28,31,29)},
    {RGB(4,9,14),RGB(9,16,22),RGB(18,24,26),RGB(31,29,22)},
    {RGB(4,14,17),RGB(10,20,23),RGB(19,27,27),RGB(31,31,26)}
};
static const uint8_t impact_tiles[32]={
    0x18,0x00,0x24,0x18,0x42,0x24,0x81,0x42,0x81,0x42,0x42,0x24,0x24,0x18,0x18,0x00,
    0x08,0x08,0x54,0x00,0x28,0x28,0x92,0x38,0x38,0x7c,0x54,0x10,0x82,0x00,0x10,0x10
};
/* Original hand-authored 32x24 debris frames. They describe a committed
 * ST_ENC_WON salvage contact, not an uncommitted hit or a predicted drop.
 * The final quiet frame includes a small drifting cargo canister. */
static const uint8_t wreck_patterns[3][192]={
    { /* burst */
        0x00,0x00,0x00,0x00,0x02,0x02,0x01,0x01,0x01,0x09,0x00,0x00,0x00,0x00,0x00,0x00,
        0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x01,0x00,0x81,0x80,0xe3,0x00,0xfb,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x80,0x00,0xc1,0x00,0x47,0x80,0x3f,0xc0,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x10,0x80,0x00,0x80,0x00,0x80,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x0f,0x00,0x3f,0x00,0x0f,0x00,0x00,0x00,0x00,0x00,
        0x7e,0x01,0x4e,0x31,0xe0,0x1f,0xe3,0x1f,0xff,0x0f,0xe3,0x1f,0xc1,0x3f,0x00,0x7f,
        0x3f,0xc0,0x98,0xe7,0xc1,0xfe,0xe1,0xfe,0xfb,0xfc,0xe1,0xfe,0xc0,0xff,0x80,0xff,
        0x00,0x00,0x00,0x00,0x80,0x00,0xf8,0x00,0xfe,0x00,0xf8,0x00,0xe0,0x00,0x00,0x80,
        0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x10,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0xfc,0x03,0xfe,0x01,0xfa,0x01,0xe3,0x00,0x81,0x00,0x01,0x00,0x00,0x00,0x00,0x00,
        0xbf,0xc0,0x3f,0xc0,0x67,0x80,0x61,0x80,0xc0,0x00,0xc0,0x00,0x80,0x00,0x00,0x40,
        0x00,0x00,0x80,0x00,0x80,0x00,0xc0,0x08,0x40,0x20,0x00,0x18,0x00,0x04,0x00,0x00,
    },
    { /* scatter */
        0x00,0x00,0x00,0x00,0x01,0x00,0x07,0x03,0x1f,0x0c,0x1f,0x00,0x0f,0x00,0x0f,0x00,
        0x00,0x00,0x00,0x00,0x80,0x00,0x80,0x88,0xc0,0x00,0xc0,0x00,0xc0,0x00,0x80,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x43,0x00,0x0f,0x00,0x07,0x00,0x03,0x00,0x10,
        0x00,0x00,0x00,0x00,0x00,0x60,0x40,0xf0,0x30,0xf8,0x08,0xfc,0x00,0xf8,0x00,0xf0,
        0x06,0x00,0x00,0x00,0x00,0x00,0x00,0x40,0x00,0x00,0x00,0x00,0x02,0x00,0x0f,0x00,
        0x00,0x01,0x00,0x07,0x03,0x0f,0x0c,0x3f,0x10,0x7f,0x00,0x3f,0x00,0x3f,0x00,0x1f,
        0x00,0x00,0x00,0xc0,0x00,0xe0,0x00,0xc0,0x00,0xc8,0x00,0x80,0x01,0x80,0x07,0x00,
        0x00,0x40,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x60,0x00,0xf0,0x00,0xfc,0x70,
        0x19,0x06,0x37,0x08,0x1f,0x00,0x07,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0x80,0x0c,0xc0,0x00,0x80,0x00,0x00,0x20,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x00,
        0x07,0x01,0x07,0x00,0x03,0x00,0x03,0x00,0x00,0x10,0x00,0x00,0x00,0x00,0x00,0x00,
        0xfe,0x80,0xfc,0x00,0xf8,0x00,0xf0,0x00,0x60,0x00,0x00,0x00,0x00,0x08,0x00,0x00,
    },
    { /* wreck and canister */
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x01,0x00,0x03,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x40,0x00,0xf0,0x00,0xfc,0xc0,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x30,0x00,0x36,0x08,0x19,0x06,0x1e,0x01,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00,0x00,0x00,0x80,0x00,0x40,0x80,
        0x0f,0x03,0x1c,0x07,0x18,0x07,0x08,0x07,0x0c,0x03,0x0c,0x03,0x07,0x00,0x07,0x00,
        0x0c,0xf0,0x18,0xe0,0x18,0xe0,0x0c,0xf0,0x07,0xf8,0x03,0xfc,0x0f,0xf0,0xfc,0x00,
        0x0f,0x00,0x1f,0x00,0x1f,0x03,0x3f,0x04,0x0f,0x00,0x82,0x00,0x00,0x00,0x21,0x00,
        0xc0,0x00,0xe0,0x80,0xe0,0x00,0xc0,0x00,0x81,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0x00,0x00,0x00,0x00,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0xf0,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x20,0x00,0x00,0x00,0x00,0x00,
        0x98,0x60,0x7c,0x80,0xf8,0x00,0xf8,0x00,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
        0x7c,0x3c,0x44,0x38,0x54,0x38,0x44,0x38,0x44,0x38,0x7c,0x3c,0x00,0x00,0x00,0x00,
    },
};
static void battle_background(void){
    uint8_t x,y;
    set_bkg_palette(3u,3u,battle_panels[0]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(9u,3u,battle_stars);
    VBK_REG=VBK_TILES;
    for(y=4u;y<=5u;y++)for(x=0u;x<20u;x++)
        set_bkg_tile_xy(x,y,((x*3u+y*7u)%13u)==0u?11u:((x+y)%5u)==0u?10u:9u);
    fill_bkg_rect_attributes(0u,4u,20u,2u,0x0bu);
    /* Rows 3 and 6 retain real blank font tiles beside their labels. */
    VBK_REG=VBK_TILES;
    mural_rows=18u; /* includes lower menu attributes */
}
static void battle_ship(uint8_t first,uint8_t tile,uint8_t cols,uint8_t palette,
                        uint8_t x,uint8_t y,uint8_t flip){
    uint8_t row,col,sprite;
    for(row=0u;row<3u;row++)for(col=0u;col<cols;col++){
        sprite=first+row*cols+col;
        set_sprite_tile(sprite,tile+row*cols+(flip?cols-1u-col:col));
        set_sprite_prop(sprite,S_BANK|palette|(flip?S_FLIPX:0u));
        move_sprite(sprite,x+8u+col*8u,y+16u+row*8u);
    }
}
void st_cinematic_impact(uint8_t flags) __banked {impact_flags=flags;}
static void impact_sprite(uint8_t id,uint8_t flags,uint8_t x,uint8_t y){
    if(!flags){hide_sprite(id);return;}
    set_sprite_tile(id,BATTLE_SPARK_TILE+((flags&2u)!=0u));
    set_sprite_prop(id,S_BANK|((flags&2u)?PAL_PLASMA:PAL_PATROL));
    move_sprite(id,x+8u,y+16u);
}
static void draw_contact(void){
    uint8_t retreat=contact_action==ST_ENC_ACTION_FLEE && frame<16u;
    if(contact_wreck){
        /* No waits, new inputs, or state reads. Advance only the art of
         * the already revealed wreck. A normal redraw uses static debris. */
        if(frame==0u || frame==4u || frame==8u || frame==16u)
            battle_ship(BATTLE_ENEMY_FIRST,frame<4u?BATTLE_ENEMY_TILE:
                frame<8u?BATTLE_ENEMY_TILE+12u:BATTLE_WRECK_TILE,
                4u,frame<8u?PAL_PLASMA:PAL_DERELICT,120u,24u,0u);
        return;
    }
    if(retreat){
        set_sprite_tile(BATTLE_THRUST,EXHAUST_TILE+((frame>>2)&1u));
        set_sprite_prop(BATTLE_THRUST,S_BANK|PAL_PLASMA|S_FLIPX);
        move_sprite(BATTLE_THRUST,56u,64u);
    }else{
        hide_sprite(BATTLE_THRUST);
        if(contact_action==ST_ENC_ACTION_FLEE && frame==16u)
            battle_ship(0u,BATTLE_PLAYER_TILE,5u,PAL_PLAYER,8u,32u,0u);
    }
    if(contact_action==ST_ENC_ACTION_ATTACK && frame<8u){
        /* A shot is an attempted attack, not a claim of a hit. */
        move_sprite(BATTLE_BEAM,64u+frame*12u,56u);
    }else hide_sprite(BATTLE_BEAM);
    if(contact_action && (frame<8u || reduced_motion)){
        /* Only actual revealed shield/hull loss sets these flags. */
        impact_sprite(BATTLE_PLAYER_HIT,impact_flags&3u,16u,48u);
        impact_sprite(BATTLE_ENEMY_HIT,(impact_flags>>2)&3u,112u,32u);
    }else{
        hide_sprite(BATTLE_PLAYER_HIT);hide_sprite(BATTLE_ENEMY_HIT);
    }
}

void st_cinematic_clear(void) __banked {
    if (scene == CINE_NONE) return;
    HIDE_SPRITES;
    if (mural_rows) {
        fill_bkg_rect_attributes(0, 0, 20, mural_rows, 0);
        mural_rows = 0;
    }
    scene = CINE_NONE;
}

void st_cinematic_title(void) __banked {
    frame = 0;
    scene = CINE_TITLE;
    paint_mural(12, title_tiles, title_attrs, title_patterns, sizeof(title_patterns) / 16u);
    prepare_objects();
    ship_tiles(FIRST_SHIP, PLAYER_TILES, PAL_PLAYER, 0);
    draw_freighter(35, 61);
    SHOW_SPRITES;
}

void st_cinematic_arrival(uint8_t world, uint8_t player_ship) __banked {
    frame = 0;
    scene = CINE_ARRIVAL;
    paint_mural(14, arrival_tiles, arrival_attrs, arrival_patterns, sizeof(arrival_patterns) / 16u);
    set_bkg_palette(3, 1, arrival_palettes[world % 3u]);
    prepare_objects();
    st_upload_ship_sprite(player_ship, PLAYER_TILES, PAL_PLAYER);
    ship_tiles(FIRST_SHIP, PLAYER_TILES, PAL_PLAYER, 0);
    draw_freighter(13, 76);
    SHOW_SPRITES;
}

void st_cinematic_contact(uint8_t kind,uint8_t action,uint8_t player_ship,uint8_t enemy_ship,uint8_t wreck) __banked {
    uint8_t palette=PAL_HAULER,art=255u;
    contact_wreck=wreck;
    frame=(wreck==2u || (!wreck && action)) && !reduced_motion?0u:16u;
    scene=CINE_CONTACT;
    contact_action=wreck?0u:action;
    switch(kind){
        case ST_ENC_MANTIS:art=ART_MANTIS;palette=PAL_ALIEN;break;
        case ST_ENC_MONSTER:art=ART_MONSTER;palette=PAL_ALIEN;break;
        case ST_ENC_DRAGONFLY:art=ART_DRAGONFLY;palette=PAL_RAIDER;break;
        case ST_ENC_SCARAB:art=ART_SCARAB;palette=PAL_LEGEND;break;
        case ST_ENC_MARIE:art=ART_MARIE;palette=PAL_DERELICT;break;
        case ST_ENC_AHAB:art=ART_CAPTAIN;palette=PAL_PATROL;break;
        case ST_ENC_CONRAD:art=ART_CAPTAIN;palette=PAL_LEGEND;break;
        case ST_ENC_HUIE:art=ART_CAPTAIN;palette=PAL_RAIDER;break;
        case ST_ENC_BOTTLE_OLD:case ST_ENC_BOTTLE_GOOD:art=ART_BOTTLE;palette=PAL_ALIEN;break;
        case ST_ENC_PIRATE:palette=PAL_RAIDER;break;
        case ST_ENC_POLICE:case ST_ENC_CUSTOMS:palette=PAL_PATROL;break;
    }
    prepare_objects();
    battle_background();
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(BATTLE_PLAYER_TILE,15u,battle_player[player_ship<10u?player_ship:1u]);
    if(wreck){
        if(frame==0u)set_sprite_data(BATTLE_ENEMY_TILE,36u,wreck_patterns[0]);
        else set_sprite_data(BATTLE_WRECK_TILE,12u,wreck_patterns[2]);
    }else{
        set_sprite_data(BATTLE_ENEMY_TILE,12u,art<7u?battle_special[art]:battle_enemy[enemy_ship<10u?enemy_ship:1u]);
        set_sprite_data(BATTLE_SPARK_TILE,2u,impact_tiles);
    }
    VBK_REG=VBK_TILES;
    battle_ship(0u,BATTLE_PLAYER_TILE,5u,PAL_PLAYER,8u,32u,!wreck && frame<16u && action==ST_ENC_ACTION_FLEE);
    if(!wreck){
        battle_ship(BATTLE_ENEMY_FIRST,BATTLE_ENEMY_TILE,4u,palette,120u,24u,1u);
        set_sprite_tile(BATTLE_BEAM,BEAM_TILE);
        set_sprite_prop(BATTLE_BEAM,S_BANK|PAL_PLASMA);
    }
    draw_contact();
    SHOW_SPRITES;
}
/* The automatic reveal never reuploads hulls or redraws the backdrop. */
void st_cinematic_round(uint8_t action) __banked {
    if(scene!=CINE_CONTACT || contact_wreck)return;
    if(action!=contact_action || action==ST_ENC_ACTION_FLEE)
        battle_ship(0u,BATTLE_PLAYER_TILE,5u,PAL_PLAYER,8u,32u,!reduced_motion && action==ST_ENC_ACTION_FLEE);
    frame=reduced_motion?16u:0u;
    contact_action=action;
    draw_contact();
}

void st_cinematic_tick(void) __banked {
    uint8_t drift;
    if (reduced_motion || scene == CINE_NONE || (scene == CINE_CONTACT && frame >= 16u))
        return;
    ++frame;
    if ((frame & 3u) != 0u) return;
    if (scene == CINE_TITLE) {
        drift = (frame >> 4u) & 7u;
        if (drift > 4u) drift = 8u - drift;
        draw_freighter(35u + drift * 2u, 61u - drift);
    } else if (scene == CINE_ARRIVAL) {
        draw_freighter(13u + frame * 2u, 76u - frame / 3u);
    } else {
        draw_contact();
    }
}

uint8_t st_cinematic_reduced_motion(void) __banked {
    return reduced_motion;
}

void st_cinematic_toggle_motion(void) __banked {
    reduced_motion ^= 1u;
}

/* Native 8-pixel fill steps in CGB background bank 1, separate from
 * console font and sprite artwork. Upload palettes only on entry or a
 * revealed band change; never during private speculative preparation. */
static const uint8_t gauge_patterns[9u*16u]={
    0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,
    0xff,0x00,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0xff,0x00,
    0xff,0x00,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xc0,0xff,0x00,
    0xff,0x00,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xff,0x00,
    0xff,0x00,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xf0,0xff,0x00,
    0xff,0x00,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xf8,0xff,0x00,
    0xff,0x00,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xfc,0xff,0x00,
    0xff,0x00,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xfe,0xff,0x00,
    0xff,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00
};
static const palette_color_t hull_palettes[3][4]={
    {SPACE,RGB(9,20,12),RGB(8,23,12),RGB(14,31,17)},  /* >50% */
    {SPACE,RGB(24,15,4),RGB(26,19,6),RGB(31,25,8)},  /* >25%, <=50% */
    {SPACE,RGB(23,6,7),RGB(26,9,9),RGB(31,13,12)}    /* <=25% */
};
static const palette_color_t shield_palettes[3][4]={
    {SPACE,RGB(8,16,23),RGB(8,19,27),RGB(13,28,31)},  /* charged */
    {SPACE,RGB(24,15,4),RGB(26,19,6),RGB(31,25,8)},  /* installed, drained */
    {SPACE,RGB(12,13,15),RGB(17,19,22),RGB(22,24,27)} /* none installed */
};
static uint8_t hull_band,shield_band;
static void gauge_bar(uint8_t x,uint16_t value,uint16_t max){
    uint8_t tiles[8],i,fill=max?(uint8_t)((uint32_t)(value>max?max:value)*64u/max):0u;
    for(i=0u;i<8u;i++){tiles[i]=fill>=8u?8u:fill;fill=fill>=8u?fill-8u:0u;}
    set_bkg_tiles(x,2u,8u,1u,tiles);
}
void st_cinematic_gauges(uint16_t hull,uint16_t maximum,uint16_t shield,uint16_t capacity,uint8_t init) __banked {
    /* These bands describe actual condition, not the configurable auto
     * stop threshold, survival odds, or the next enemy attack. */
    uint8_t h=hull<=maximum/4u?2u:hull<=maximum/2u?1u:0u;
    uint8_t s=!capacity?2u:!shield?1u:0u;
    if(init || h!=hull_band){
        set_bkg_palette(1u,1u,hull_palettes[h]);
        hull_band=h;
    }
    if(init || s!=shield_band){
        set_bkg_palette(2u,1u,shield_palettes[s]);
        shield_band=s;
    }
    if(init){
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_data(0u,9u,gauge_patterns);
        VBK_REG=VBK_TILES;
        fill_bkg_rect_attributes(1u,2u,8u,1u,0x09u);
        fill_bkg_rect_attributes(11u,2u,8u,1u,0x0au);
        /* Clear bank/attribute selection when leaving the encounter. */
        if(mural_rows<3u)mural_rows=3u;
    }
    gauge_bar(1u,hull,maximum);
    gauge_bar(11u,shield,capacity);
}
