#ifndef STARPORT_CINEMATIC_H
#define STARPORT_CINEMATIC_H

#include <stdint.h>
#include "game.h"

#define ST_CINEMATIC_DURATION 48u

/* Shared battle sprite VRAM bank-1 ranges, owned by cinematic scene. */
#define BATTLE_ENEMY_TILE 207u
#define BATTLE_SPARK_TILE 219u
#define BATTLE_WRECK_TILE 231u
void st_battle_load_scene(uint8_t wreck,uint8_t animate,uint8_t enemy_ship) __banked;
void st_contact_idle(uint8_t tick,uint8_t hull) __banked;
void st_battle_base_palettes(void) __banked;
/* Full scene: faction ink 0..7; continuing revealed round: 255. */
void st_battle_style(const STGame *g,uint8_t ink) __banked;
void st_battle_effects(uint8_t frame,uint8_t action,uint8_t flags,uint8_t reduced,uint8_t wide) __banked;
void st_battle_wide_open(const STGame *g) __banked;
void st_battle_wide_effects(uint8_t frame,uint8_t action,uint8_t flags,uint8_t reduced,
                            uint8_t own_shot,uint8_t enemy_shot,uint8_t own_ring) __banked;
uint8_t st_cinematic_auto(const STGame *g,uint8_t action) __banked;

void st_cinematic_clear(void) __banked;
uint8_t st_cinematic_manual_resident(void) __banked;
#ifdef ST_TITLE_ART_PREVIEW
void st_cinematic_title_prompt(uint8_t prompt) __banked;
void st_title_art_paint(uint8_t prompt) __banked;
void st_title_art_glint(uint8_t frame) __banked;
void st_draw_title_menu(uint8_t status,uint8_t failed,uint8_t slot,uint8_t sound) __banked;
#else
void st_cinematic_title(void) __banked;
#endif
void st_cinematic_arrival(const STGame *g) __banked;
/* wreck: 0 live, 1 settled wreck, 2 newly revealed wreck burst. */
void st_cinematic_contact(const STGame *g,uint8_t action,uint8_t wreck) __banked;
void st_cinematic_round(uint8_t action) __banked;
/* Two bits per ship: shield loss=1, hull loss=2; publish only on reveal. */
void st_cinematic_impact(uint8_t flags) __banked;
void st_cinematic_gauges(uint16_t hull,uint16_t maximum,uint16_t shield,uint16_t capacity,uint8_t init) __banked;
enum {
    ST_DETAIL_PILOT=8, ST_DETAIL_SKY, ST_DETAIL_TELLER,
    ST_DETAIL_SHOWROOM, ST_DETAIL_BAY, ST_DETAIL_CREST, ST_DETAIL_HARBOR, ST_DETAIL_DEBRIS,
    ST_DETAIL_TRAFFIC, ST_DETAIL_RELAY, ST_DETAIL_COURIER, ST_DETAIL_HIRE, ST_DETAIL_DISMISS,
    ST_DETAIL_PORT, ST_DETAIL_CREW, ST_DETAIL_POINT, ST_DETAIL_SOLD, ST_DETAIL_VAULT, ST_DETAIL_PANEL,
    /* Keep last. Offers use ST_DETAIL_QUEST + the public event id. */
    ST_DETAIL_QUEST
};
void st_cinematic_detail(uint8_t type) __banked;
void st_crew_idle(uint8_t id) __banked;
void st_setup_delta(uint8_t remaining,uint8_t previous) __banked;
/* Menu art lives in bank 18 so the compact title fits in bank 8. */
void st_draw_menu_detail(uint8_t scene,uint8_t frame,uint8_t phase) __banked;
/* Unrelated to the hangar sprite sequence, including on partial redraws. */
void st_yard_highlight(uint8_t kind) __banked;
void st_cinematic_tick(uint8_t keys) __banked;
uint8_t st_cinematic_reduced_motion(void) __banked;
void st_cinematic_toggle_motion(void) __banked;

#endif
