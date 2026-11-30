/* Original Game Boy Color art and motion, copyright (C) 2026 contributors.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 8

#include <gb/gb.h>
#include <gb/cgb.h>
#include "cinematic.h"
#include "cinematic_tiles.h"
#include "encounter_tiles.h"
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

#define SPACE RGB(2,4,10)

enum { CINE_NONE, CINE_TITLE, CINE_ARRIVAL, CINE_CONTACT };
enum { PAL_PLAYER, PAL_RAIDER, PAL_PATROL, PAL_HAULER, PAL_PLASMA, PAL_ALIEN, PAL_LEGEND, PAL_DERELICT };

static uint8_t scene;
static uint8_t frame;
static uint8_t mural_rows;
static uint8_t contact_action;
static uint8_t reduced_motion;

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
    for (sprite = 0; sprite < BEAM_SPRITE + 2u; ++sprite) hide_sprite(sprite);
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

static void draw_contact(void) {
    uint8_t approach=frame<16u?(16u-frame)/2u:0u;
    uint8_t retreat=(uint8_t)(contact_action==ST_ENC_ACTION_FLEE && frame<16u);
    uint8_t drift=retreat && frame<8u?(8u-frame):0u;
    /* Ships stay in the reserved right-hand art area; long left-side
     * contact labels and the hull rows remain readable. */
    move_ship(FIRST_SHIP,88u+drift,41u);
    move_ship(SECOND_SHIP,128u+approach,41u);
    if(retreat){
        /* Turn away and burn engines, instead of showing an attack beam. */
        set_sprite_tile(EXHAUST_SPRITE,EXHAUST_TILE+((frame>>2)&1u));
        set_sprite_prop(EXHAUST_SPRITE,S_BANK|PAL_PLASMA|S_FLIPX);
        move_sprite(EXHAUST_SPRITE,120u+drift,61u);
    }else{
        hide_sprite(EXHAUST_SPRITE);
        if(contact_action==ST_ENC_ACTION_FLEE && frame==16u)
            ship_tiles(FIRST_SHIP,PLAYER_TILES,PAL_PLAYER,0u);
    }
    if(contact_action==ST_ENC_ACTION_ATTACK && frame<8u){
        /* A moving pulse represents the attempted shot, not a predicted hit. */
        move_sprite(BEAM_SPRITE,116u+frame,61u);
        move_sprite(BEAM_SPRITE+1u,124u+frame,61u);
    }else{
        hide_sprite(BEAM_SPRITE);
        hide_sprite(BEAM_SPRITE+1u);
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

void st_cinematic_contact(uint8_t kind,uint8_t action,uint8_t player_ship,uint8_t enemy_ship) __banked {
    uint8_t tile = HAULER_TILES, palette = PAL_HAULER, art = 255u;
    frame=action && !reduced_motion?0u:16u;
    scene=CINE_CONTACT;
    contact_action=action;
    switch (kind) {
        case ST_ENC_MANTIS: art=ART_MANTIS; palette=PAL_ALIEN; break;
        case ST_ENC_MONSTER: art=ART_MONSTER; palette=PAL_ALIEN; break;
        case ST_ENC_DRAGONFLY: art=ART_DRAGONFLY; palette=PAL_RAIDER; break;
        case ST_ENC_SCARAB: art=ART_SCARAB; palette=PAL_LEGEND; break;
        case ST_ENC_MARIE: art=ART_MARIE; palette=PAL_DERELICT; break;
        case ST_ENC_AHAB: art=ART_CAPTAIN; palette=PAL_PATROL; break;
        case ST_ENC_CONRAD: art=ART_CAPTAIN; palette=PAL_LEGEND; break;
        case ST_ENC_HUIE: art=ART_CAPTAIN; palette=PAL_RAIDER; break;
        case ST_ENC_BOTTLE_OLD: case ST_ENC_BOTTLE_GOOD:
            art=ART_BOTTLE; palette=PAL_ALIEN; break;
        case ST_ENC_PIRATE: tile=RAIDER_TILES; palette=PAL_RAIDER; break;
        case ST_ENC_POLICE: case ST_ENC_CUSTOMS:
            tile=PATROL_TILES; palette=PAL_PATROL; break;
    }
    prepare_objects();
    /* Replace the existing six enemy tiles; no additional VRAM allocation. */
    if(art!=255u){
        tile=RAIDER_TILES;
        VBK_REG=VBK_ATTRIBUTES;
        set_sprite_data(tile,SHIP_TILES,encounter_art[art]);
        VBK_REG=VBK_TILES;
    }else st_upload_enemy_sprite(enemy_ship,tile);
    st_upload_ship_sprite(player_ship, PLAYER_TILES, PAL_PLAYER);
    ship_tiles(FIRST_SHIP,PLAYER_TILES,PAL_PLAYER,frame<16u && action==ST_ENC_ACTION_FLEE);
    ship_tiles(SECOND_SHIP, tile, palette, 1);
    set_sprite_tile(BEAM_SPRITE, BEAM_TILE);
    set_sprite_tile(BEAM_SPRITE + 1u, BEAM_TILE + 1u);
    set_sprite_prop(BEAM_SPRITE, S_BANK | PAL_PLASMA);
    set_sprite_prop(BEAM_SPRITE + 1u, S_BANK | PAL_PLASMA);
    draw_contact();
    SHOW_SPRITES;
}

/* A continuing contact already has all of its art and palettes.
 * Restart only the animation after the newly committed turn is visible. */
void st_cinematic_round(uint8_t action) __banked {
    if(scene!=CINE_CONTACT)return;
    /* Reset orientation only on transitions between attack and retreat. */
    if(action!=contact_action)
        ship_tiles(FIRST_SHIP,PLAYER_TILES,PAL_PLAYER,!reduced_motion && action==ST_ENC_ACTION_FLEE);
    else if(action==ST_ENC_ACTION_FLEE && frame>=16u && !reduced_motion)
        ship_tiles(FIRST_SHIP,PLAYER_TILES,PAL_PLAYER,1u);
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
        mural_rows=3u;
    }
    gauge_bar(1u,hull,maximum);
    gauge_bar(11u,shield,capacity);
}
