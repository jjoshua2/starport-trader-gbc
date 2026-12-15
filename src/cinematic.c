/* Original Game Boy Color art and motion, copyright (C) 2026 contributors.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 8

#include <gb/gb.h>
#include <gb/cgb.h>
#include "cinematic.h"
#include "yard_preview.h"
#include "cinematic_tiles.h"
#include "arrival_vista.h"
#include "battle_tiles.h"
/* Same special-contact order as the editable encounter-art source. */
enum { ART_MANTIS, ART_MONSTER, ART_DRAGONFLY, ART_SCARAB, ART_MARIE, ART_CAPTAIN, ART_BOTTLE };
#include "encounter_rules.h"
#include "encounter_session.h"
#include "hangar.h"
#include "main_screen.h"
#include "condition_gauge.h"
#include "ui_colors.h"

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

/* Separate 48x24 bands leave four transient effect objects. */
#define BATTLE_PLAYER_TILE 174u
#define LIVE_CONTACT_TILE 192u
#define BATTLE_ENEMY_FIRST 18u
/* Wreck-only scene repurposes the enemy/effect tiles; 207..242 are
 * disjoint from the live player (174..191). No live shot/impact sprites. */
#define BATTLE_THRUST 36u
#define BATTLE_BEAM 37u
#define BATTLE_PLAYER_HIT 38u
#define BATTLE_ENEMY_HIT 39u

#define SPACE RGB(2,4,10)

enum { CINE_NONE, CINE_TITLE, CINE_ARRIVAL, CINE_CONTACT };
enum { PAL_PLAYER, PAL_RAIDER, PAL_PATROL, PAL_HAULER, PAL_PLASMA, PAL_ALIEN, PAL_LEGEND, PAL_DERELICT };

static uint8_t scene;
static uint8_t frame;
static uint8_t mural_rows;
static uint8_t contact_action;
static uint8_t reduced_motion;
static uint8_t yard_mask,yard_frame,portrait;
static uint8_t impact_flags;
static uint8_t contact_wreck,contact_wide,coast,drive;

#ifndef ST_TITLE_ART_PREVIEW
static const palette_color_t mural_palettes[6][4] = {
    {SPACE, RGB(5,10,20), RGB(13,20,28), RGB(26,28,31)},
    {SPACE, RGB(13,10,22), RGB(25,18,10), RGB(31,28,18)},
    {SPACE, RGB(3,10,16), RGB(5,20,23), RGB(16,29,28)},
    {SPACE, RGB(9,7,19), RGB(17,12,26), RGB(29,20,30)},
    {SPACE, RGB(7,10,18), RGB(13,16,24), RGB(25,23,19)},
    {SPACE, RGB(6,9,18), RGB(11,18,24), RGB(28,22,13)},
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
#endif

static void prepare_objects(void) {
    uint8_t sprite;
    st_battle_base_palettes();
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
static void draw_contact(void){
    uint8_t retreat=contact_action==ST_ENC_ACTION_FLEE && frame<16u;
    if(contact_wide){
        st_battle_effects(frame,contact_action,impact_flags,reduced_motion,1u);
        return;
    }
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
        move_sprite(BATTLE_THRUST,62u,72u);
    }else{
        hide_sprite(BATTLE_THRUST);
    }
    st_battle_effects(frame,contact_action,impact_flags,reduced_motion,0u);
}

void st_cinematic_clear(void) __banked {
    static const uint8_t blank[16]={0u};
    yard_mask=portrait=0u;
    if (scene == CINE_NONE) return;
    HIDE_SPRITES;
    if(scene>=ST_DETAIL_PILOT){hide_sprite(0u);hide_sprite(1u);}
    if(scene==CINE_CONTACT){
        uint8_t i;
        for(i=31u;i<40u;i++)hide_sprite(i);
        SPRITES_8x8;contact_wide=0u;
    }
    if (mural_rows) {
        /* Both banks must show a blank tile before retiring the mural's
         * bank selection. Changing attributes first reinterprets the old
         * picture IDs as ASCII, visibly flashing rows of font glyphs.
         * The next screen clears or replaces its attributes once; a
         * second clear here would delay full-scene Continue by a frame. */
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_data(0u,1u,blank);
        VBK_REG=VBK_TILES;
        fill_bkg_rect(0u,0u,20u,mural_rows,0u);
        st_ui_colors_claim();
        mural_rows = 0;
    }
    scene = CINE_NONE;
}
uint8_t st_cinematic_manual_resident(void) __banked {
    return scene==CINE_CONTACT && !contact_wreck && !contact_wide;
}

#ifdef ST_TITLE_ART_PREVIEW
static uint8_t title_ship_position;
static void title_freighter(uint8_t x,uint8_t y){
    /* Short, long and briefly extinguished flame, no randomness or waits.
     * Reduced motion shows a fixed short flame. */
    static const uint8_t sputter[8]={0u,1u,1u,0u,2u,1u,0u,1u};
    uint8_t phase=reduced_motion?0u:sputter[(frame>>2u)&7u];
    draw_freighter(x,y);
    if(phase==2u)hide_sprite(EXHAUST_SPRITE);
    else set_sprite_tile(EXHAUST_SPRITE,EXHAUST_TILE+phase);
}
void st_cinematic_title_prompt(uint8_t prompt) __banked {
    frame=0u;
    scene=CINE_TITLE;
    st_title_art_paint(prompt);
    mural_rows=18u;
    prepare_objects();
    ship_tiles(FIRST_SHIP,PLAYER_TILES,PAL_PLAYER,0);
    title_ship_position=64u;
    title_freighter(32u,70u);
    SHOW_SPRITES;
}
#else
void st_cinematic_title(void) __banked {
    frame = 0;
    scene = CINE_TITLE;
    paint_mural(12, title_tiles, title_attrs, title_patterns, sizeof(title_patterns) / 16u);
    prepare_objects();
    ship_tiles(FIRST_SHIP, PLAYER_TILES, PAL_PLAYER, 0);
    draw_freighter(35, 61);
    SHOW_SPRITES;
}
#endif

void st_cinematic_arrival(const STGame *g) __banked {
    const STWorldMarket *market=&g->galaxy.systems[g->current].market;
    uint8_t player_ship=g->ship_type;
    frame = 0;
    scene = CINE_ARRIVAL;
    st_draw_arrival_vista(market->tech,market->politics);
    mural_rows=14u;
    prepare_objects();
    st_upload_ship_sprite(player_ship, PLAYER_TILES, PAL_PLAYER);
    ship_tiles(FIRST_SHIP, PLAYER_TILES, PAL_PLAYER, 0);
    draw_freighter(13, 76);
    SHOW_SPRITES;
}

void st_cinematic_contact(const STGame *g,uint8_t action,uint8_t wreck) __banked {
    uint8_t kind=g->encounter.kind,player_ship=g->ship_type,enemy_ship=g->encounter.session.opponent.ship.ship_type;
    uint8_t palette=PAL_HAULER,art=255u;
    contact_wide=0u;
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
    /* Only a settled, live manual contact may idle. */
    drive=player_ship<10u?player_ship:1u;
    coast=0u;
    prepare_objects();
    st_battle_load_scene(wreck,frame==0u,enemy_ship);
    mural_rows=18u;
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(BATTLE_PLAYER_TILE,18u,battle_fleet[player_ship<10u?player_ship:1u]);
    if(!wreck){
        if(art<7u)set_sprite_data(BATTLE_ENEMY_TILE,12u,battle_special[art]);
        else set_sprite_data(LIVE_CONTACT_TILE,18u,battle_fleet[enemy_ship<10u?enemy_ship:1u]);
    }
    VBK_REG=VBK_TILES;
    battle_ship(0u,BATTLE_PLAYER_TILE,6u,PAL_PLAYER,8u,48u,!wreck && !reduced_motion && action==ST_ENC_ACTION_FLEE);
    if(!wreck){
        /* OBJ 3 owns the contact hull; its ink follows the faction.
         * Keep the blue shield FX palette independent of police wear. */
        if(art<7u)battle_ship(BATTLE_ENEMY_FIRST,BATTLE_ENEMY_TILE,4u,PAL_HAULER,120u,24u,1u);
        else battle_ship(BATTLE_ENEMY_FIRST,LIVE_CONTACT_TILE,6u,PAL_HAULER,108u,24u,1u);
    }
    st_battle_style(g,palette);
    draw_contact();
    SHOW_SPRITES;
}
/* Wide composition only for ordinary automatically repeating battles.
 * Special contacts and manual decisions retain the existing full detail. */
uint8_t st_cinematic_auto(const STGame *g,uint8_t action) __banked {
    if(g->encounter.kind>ST_ENC_TRADER || g->ship_type>=ST_BUYABLE_SHIPS ||
       g->encounter.session.opponent.ship.ship_type>=ST_BUYABLE_SHIPS)return 0u;
    contact_wide=1u;contact_wreck=0u;scene=CINE_CONTACT;mural_rows=18u;
    contact_action=action;frame=reduced_motion?16u:0u;
    st_battle_wide_open(g);
    draw_contact();
    return 1u;
}
/* The automatic reveal never reuploads hulls or redraws the backdrop. */
void st_cinematic_round(uint8_t action) __banked {
    if(scene!=CINE_CONTACT || contact_wreck)return;
    if(!contact_wide && coast){st_contact_idle(0u,drive);coast=0u;}
    /* Facing belongs to the revealed action. Only the exhaust expires. */
    if(!contact_wide && action!=contact_action)
        battle_ship(0u,BATTLE_PLAYER_TILE,6u,PAL_PLAYER,8u,48u,!reduced_motion && action==ST_ENC_ACTION_FLEE);
    frame=reduced_motion?16u:0u;
    contact_action=action;
    draw_contact();
}

void st_cinematic_detail(uint8_t type) __banked {
    if(reduced_motion)return;
    scene=type;
    frame=0u;
}
/* Overlay just the changed half-cell. The HUD underneath is already in
 * its final state, including when motion is off or input repeats. */
void st_setup_delta(uint8_t remaining,uint8_t previous) __banked {
    static const uint8_t marks[][16]={
        {0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0,0xe0},
        {0xe0,0xe0,0x40,0x40,0xa0,0xa0,0x40,0x40,0xe0,0xe0},
        {0,0,0x20,0x20,0x70,0x70,0xf8,0xf8,0x20,0x20,0x20,0x20},
        {0,0,0x20,0x20,0x20,0x20,0xf8,0xf8,0x70,0x70,0x20,0x20}
    };
    static const palette_color_t plus[]={0,0,0,RGB(14,31,17)};
    static const palette_color_t minus[]={0,0,0,RGB(31,21,5)};
    uint8_t row=st_main_setup_selection,i,gain=remaining<previous;
    uint8_t segment;
    if(reduced_motion)return;
    if(scene==ST_DETAIL_POINT || (scene==ST_DETAIL_PILOT && remaining!=previous)){
        HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);
#ifdef ST_ACHIEVEMENT_REVIEW
        scene=CINE_NONE;
#else
        scene=ST_DETAIL_PILOT;frame=16u;
#endif
    }
    if(row>=4u || remaining==previous)return;
    segment=st_main_setup_skills[row]-gain;
    for(i=0u;i<40u;i++)hide_sprite(i);
    SPRITES_8x8;
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(0u,4u,marks[0]);
    VBK_REG=VBK_TILES;
    set_sprite_palette(7u,1u,gain?plus:minus);
    set_sprite_prop(0u,S_BANK|7u);set_sprite_prop(1u,S_BANK|7u);
    set_sprite_tile(0u,gain?0u:1u);
    set_sprite_tile(1u,gain?3u:2u); /* Unspent points move oppositely. */
#ifdef ST_ACHIEVEMENT_REVIEW
    move_sprite(0u,120u+segment*4u,74u+row*8u);
    move_sprite(1u,st_main_setup_budget-remaining<10u?137u:145u,64u);
#else
    move_sprite(0u,112u+segment*4u,82u+row*8u);
    /* Spend _ more points can fill the line at two digits. Put the
     * arrow in the space after Spend, with dark ink on the paper. */
    if(remaining){
        set_sprite_palette_entry(6u,3u,RGB(13,7,1));
        set_sprite_prop(1u,S_BANK|6u);
        move_sprite(1u,49u,120u);
    }else move_sprite(1u,161u,120u);
#endif
    scene=ST_DETAIL_POINT;frame=0u;
    SHOW_SPRITES;
}

void st_crew_idle(uint8_t id) __banked {
    if(reduced_motion || !id || id>30u)return;
    portrait=id;
    /* A recruit's comparison completes before the portrait can move. */
    if(scene!=ST_DETAIL_HIRE){scene=ST_DETAIL_CREW;frame=0u;}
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
static void port_activity(uint8_t elapsed){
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
    switch(st_main_game.galaxy.systems[st_main_game.current].market.tech){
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

static void detail_tick(void){
    uint8_t phase;
    if(++frame==0u)frame=16u; /* Don't replay the entrance on wrap. */
#ifdef ST_ACHIEVEMENT_REVIEW
    if(scene==ST_DETAIL_COURIER){
        /* Cross the illustration after the choice has settled. */
        if(frame>=48u && frame<136u)st_draw_menu_detail(scene,frame,frame+32u);
        else if(frame==136u){HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);}
        return;
    }
#endif
    if(scene==ST_DETAIL_TRAFFIC || scene==ST_DETAIL_PORT){
        /* Alternate a courier and a local pass, one per 240-frame cycle.
         * Finish before the natural wrap. Leave the sky quiet between. */
        if(frame==216u){
            HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);
        }else if(frame==217u){
            scene=scene==ST_DETAIL_TRAFFIC?ST_DETAIL_PORT:ST_DETAIL_TRAFFIC;
        }else if(frame<216u){
            if(scene==ST_DETAIL_TRAFFIC && frame>=128u)st_draw_menu_detail(scene,frame,frame-48u);
            else if(scene==ST_DETAIL_PORT && frame>=88u)port_activity(frame-88u);
        }
        return;
    }
    if(scene==ST_DETAIL_SHOWROOM || scene==ST_DETAIL_CREW){
        /* Wait for the two comparison pulses to finish before idle art.
         * Details and transaction confirmations stay still. */
        if(frame==236u){
            HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);
        }else if(frame>=180u && frame<236u){
            if(scene==ST_DETAIL_CREW)st_draw_menu_detail(scene,portrait,frame-100u);
            else if(st_main_page==PAGE_SHIP_LIST && !st_main_ship_details)
                st_draw_menu_detail(scene,st_main_chosen_ship,frame-100u);
        }
        return;
    }
    phase=frame&127u;
    if(phase==100u || frame==16u){
        HIDE_SPRITES;
        hide_sprite(0u);hide_sprite(1u);
        return;
    }
    /* Open the showroom lights, glint on the visor or registry skyline.
     * All other details wait for idle time. */
    if(frame>=4u && frame<16u && (scene==ST_DETAIL_PILOT || scene==ST_DETAIL_SKY))phase=frame+80u;
    if(scene==ST_DETAIL_HARBOR || scene==ST_DETAIL_DEBRIS){
        if(frame>=36u && frame<56u)phase=frame+44u;
        else if(frame==56u){HIDE_SPRITES;return;}
    }
    if(phase<80u || phase>=100u)return;
    if(!(frame&3u))st_draw_menu_detail(scene,frame,phase);
}

/* Ink 2 belongs only to changed segments. The same palette also
 * holds the stable text and retained bars. Never recolor the gauge,
 * availability message or shield charge on a sale. */
static void yard_ink(uint8_t phase){
    static const palette_color_t gain[]={RGB(17,31,21),RGB(13,28,17),RGB(10,25,14),RGB(7,22,11)};
    static const palette_color_t loss[]={RGB(31,23,10),RGB(29,20,8),RGB(27,17,6),RGB(25,14,5)};
    if(yard_mask==ST_YARD_SHIP){
        set_bkg_palette_entry(ST_UI_GOOD,2u,gain[phase]);
        set_bkg_palette_entry(ST_UI_CAUTION,2u,loss[phase]);
    }else if(yard_mask)set_bkg_palette_entry(0u,2u,yard_mask==ST_YARD_GAIN?gain[phase]:loss[phase]);
}
void st_yard_highlight(uint8_t kind) __banked {
    yard_mask=kind;
    yard_frame=0;
    yard_ink(0u);
    if(reduced_motion)yard_mask=0u;
}
static void yard_tick(void){
    static const uint8_t levels[]={0u,1u,2u,3u,3u,2u,1u,0u};
    /* Let the input and the full quote settle before either pulse. */
    if(++yard_frame<12u || (yard_frame&3u))return;
    yard_ink(levels[((yard_frame-12u)>>2u)&7u]);
    if(yard_frame==72u)yard_mask=0u;
}

void st_cinematic_tick(uint8_t keys) __banked {
    uint8_t drift;
    if(yard_mask)yard_tick();
    if (reduced_motion || scene == CINE_NONE)return;
    if(scene==CINE_CONTACT && frame>=16u){
        if(!contact_wide && !contact_wreck && contact_action!=ST_ENC_ACTION_FLEE){
            if(keys || st_main_enc_auto){
                if(coast)st_contact_idle(0u,drive);
                coast=0u;
            }else if(!(++coast&7u))st_contact_idle(coast,drive);
        }
        return;
    }
    if(scene==ST_DETAIL_POINT){
        if(++frame==20u){
            HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);
#ifdef ST_ACHIEVEMENT_REVIEW
            scene=CINE_NONE;
#else
            scene=ST_DETAIL_PILOT;
#endif
        }
        return;
    }
    if(scene==ST_DETAIL_HIRE || scene==ST_DETAIL_DISMISS){
        /* Only changed points use palette 6 ink 3 on Personnel. */
        static const palette_color_t glow[8]={
            RGB(13,30,16),RGB(10,27,14),RGB(8,24,12),RGB(7,22,11),
            RGB(8,24,12),RGB(10,27,14),RGB(13,30,16),RGB(18,31,20)
        };
        static const palette_color_t fade[8]={
            RGB(31,22,9),RGB(28,19,7),RGB(25,16,5),RGB(23,13,4),
            RGB(25,16,5),RGB(28,19,7),RGB(31,22,9),RGB(31,25,12)
        };
        if(!(++frame&3u)){
            uint8_t step=((frame-1u)>>2u)&7u;
            set_bkg_palette_entry(6u,3u,scene==ST_DETAIL_HIRE?glow[step]:fade[step]);
        }
        if(frame==64u)scene=portrait?ST_DETAIL_CREW:CINE_NONE;
        return;
    }
    if(scene>=ST_DETAIL_PILOT){
        if(keys && (frame>=16u || scene==ST_DETAIL_SHOWROOM)){
            if(scene==ST_DETAIL_PORT)scene=ST_DETAIL_TRAFFIC;
            HIDE_SPRITES;
            frame=16u;
            return;
        }
        detail_tick();
        return;
    }
    ++frame;
    if ((frame & 3u) != 0u) return;
    if (scene == CINE_TITLE) {
#ifdef ST_TITLE_ART_PREVIEW
        /* Fly left to right, including a fully offscreen interval.
         * x=-32..167 maps to native OBJ coordinates with byte wrapping.
         * At each wrap every part of the hull and exhaust is offscreen. */
        title_ship_position+=2u;
        if(title_ship_position>=200u)title_ship_position=0u;
        drift=(frame>>5u)&3u;
        if(drift>2u)drift=4u-drift;
        title_freighter((uint8_t)(title_ship_position-32u),70u-drift);
        st_title_art_glint(frame);
#else
        drift = (frame >> 4u) & 7u;
        if (drift > 4u) drift = 8u - drift;
        draw_freighter(35u + drift * 2u, 61u - drift);
#endif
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
static uint8_t hull_band,shield_band;
void st_cinematic_gauges(uint16_t hull,uint16_t maximum,uint16_t shield,uint16_t capacity,uint8_t init) __banked {
    /* These bands describe actual condition, not the configurable auto
     * stop threshold, survival odds, or the next enemy attack. */
    uint8_t h=st_gauge_band(hull,maximum);
    uint8_t s=st_gauge_band(shield,capacity);
    if(init || h!=hull_band){
        set_bkg_palette(1u,1u,st_gauge_inks[h]);
        hull_band=h;
    }
    if(init || s!=shield_band){
        set_bkg_palette(2u,1u,st_gauge_inks[s]);
        shield_band=s;
    }
    if(init){
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_data(0u,9u,st_gauge_patterns);
        VBK_REG=VBK_TILES;
        fill_bkg_rect_attributes(4u,2u,5u,1u,0x09u);
        fill_bkg_rect_attributes(14u,2u,5u,1u,0x0au);
        /* Clear bank/attribute selection when leaving the encounter. */
        if(mural_rows<3u)mural_rows=3u;
    }
    st_gauge_map(4u,2u,0u,hull,maximum);
    st_gauge_map(14u,2u,0u,shield,capacity);
}
