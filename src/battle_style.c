/* Committed combat presentation; no private game reads. GPL-2.0-or-later. */
#pragma bank 17
#include <gb/gb.h>
#include <gb/cgb.h>
#include "cinematic.h"
#include "encounter_session.h"
#define SPACE RGB(2,4,10)

/* Palette 0 is the player's ship, 3 the actual opponent, 2 shield FX,
 * 4 plasma and 7 wrecks. Faction inks retain the original colors. */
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
void st_battle_base_palettes(void) __banked {
    set_sprite_palette(0u,8u,object_palettes[0]);
}
static uint8_t player_band,enemy_band,enemy_ink;
static uint8_t own_shot,enemy_shot,own_ring;
static uint8_t condition(uint16_t hull,uint16_t maximum){
    return hull<=maximum/4u?2u:hull<=maximum/2u?1u:0u;
}
static void wear(uint8_t slot,uint8_t ink,uint8_t band){
    palette_color_t colors[4];
    uint8_t i;
    if(!band){set_sprite_palette(slot,1u,object_palettes[ink]);return;}
    colors[0]=object_palettes[ink][0];
    for(i=1u;i<4u;i++){
        uint16_t color=object_palettes[ink][i];
        uint8_t r=color&31u,g=(color>>5u)&31u,b=(color>>10u)&31u;
        if(band==1u){r-=r>>2u;g-=g>>2u;b-=b>>2u;}
        else {r=(r>>1u)+7u;g>>=1u;b>>=1u;}
        colors[i]=RGB(r,g,b);
    }
    set_sprite_palette(slot,1u,colors);
}
static uint8_t shot(const int8_t *weapons){
    static const uint8_t tiles[4]={221u,250u,222u,223u};
    int8_t strongest=-1;
    uint8_t i;
    for(i=0u;i<ST_SLOTS;i++)if(weapons[i]>strongest && weapons[i]<ST_WEAPONS)
        strongest=weapons[i];
    return strongest<0?250u:tiles[(uint8_t)strongest];
}
void st_battle_style(const STGame *g,uint8_t ink) __banked {
    const STEncounterSession *enc=&g->encounter.session;
    uint8_t b=condition(g->hull,st_game_hull_max(g)),i,shield=0u;
    uint16_t charge=st_game_shield_total(g,0u),capacity=st_game_shield_total(g,1u);
    if(ink!=255u || b!=player_band){wear(0u,0u,b);player_band=b;}
    if(enc->phase!=ST_ENC_WON){
        b=condition(enc->opponent.ship.hull,enc->opponent.ship.max_hull);
        if(ink!=255u)enemy_ink=ink;
        if(ink!=255u || b!=enemy_band){wear(3u,enemy_ink,b);enemy_band=b;}
    }
    own_shot=shot(g->weapon);
    enemy_shot=shot(enc->opponent.ship.weapon);
    for(i=0u;i<ST_SLOTS;i++)if(g->shield[i]>=0 && g->shield_strength[i]){
        shield=(uint8_t)g->shield[i];break;
    }
    /* Only the commander's disclosed charge changes persistent style.
     * The opponent ring remains neutral and appears only after absorption. */
    own_ring=!charge?255u:charge<=capacity/4u?254u:shield==1u?252u:shield==2u?253u:219u;
}
static void hit_sprite(uint8_t id,uint8_t flags,uint8_t ring,uint8_t x,uint8_t y){
    if(!flags){hide_sprite(id);return;}
    set_sprite_tile(id,(flags&2u)?220u:ring);
    set_sprite_prop(id,S_BANK|((flags&2u)?4u:2u));
    move_sprite(id,x+8u,y+16u);
}
void st_battle_effects(uint8_t frame,uint8_t action,uint8_t flags,uint8_t reduced,uint8_t wide) __banked {
    if(wide){st_battle_wide_effects(frame,action,flags,reduced,own_shot,enemy_shot,own_ring);return;}
    /* Reuse one projectile slot: no scanline budget increase. The
     * opponent volley style is visible only after damage is observed.
     * Highest fitted class represents an aggregate volley, not a claim
     * about which individual weapon hit. */
    if(!reduced && action && frame==4u && (flags&3u)){
        set_sprite_tile(37u,enemy_shot);
        set_sprite_prop(37u,S_BANK|4u|S_FLIPX);
        move_sprite(37u,96u,64u);
    }else if(!reduced && action==ST_ENC_ACTION_ATTACK && frame<8u){
        set_sprite_tile(37u,own_shot);
        set_sprite_prop(37u,S_BANK|4u);
        move_sprite(37u,64u+frame*12u,72u-frame*4u);
    }else hide_sprite(37u);
    if(action && (frame<8u || reduced)){
        hit_sprite(38u,flags&3u,own_ring,16u,56u);
        hit_sprite(39u,(flags>>2)&3u,219u,112u,32u);
    }else {hide_sprite(38u);hide_sprite(39u);}
}

/* Both 48x24 hulls use separate scanlines. One drive pulse and a glint
 * occupy two of the four free objects after the last volley resolves. */
void st_contact_idle(uint8_t tick,uint8_t hull) __banked {
    static const uint8_t ports[10]={9u,10u,12u,9u,5u,3u,9u,3u,2u,5u};
    uint8_t i,n=tick&127u,dx=n>=72u && n<104u?2u:n>=64u && n<112u?1u:0u;
    if(n<56u && n)return;
    for(i=0u;i<18u;i++)move_sprite(i,16u+dx+(i%6u)*8u,64u+(i/6u)*8u);
    if(dx){
        set_sprite_tile(36u,248u+((n>>3u)&1u));
        set_sprite_prop(36u,S_BANK|4u);
        move_sprite(36u,9u+ports[hull]+dx,72u);
    }else hide_sprite(36u);
    if(n>=64u && n<88u){
        set_sprite_tile(37u,n==72u?171u:170u);
        set_sprite_prop(37u,S_BANK|2u);
        move_sprite(37u,(tick&128u)?69u:106u,(tick&128u)?60u:69u);
    }else hide_sprite(37u);
}
