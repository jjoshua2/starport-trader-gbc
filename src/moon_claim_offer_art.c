/* Original native quest art. GPL-2.0-or-later. */
#pragma bank 58
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_font.h"
#include "moon_claim_offer_tiles.h"
static const palette_color_t scene_palette[8]={RGB(1,4,9),RGB(6,11,19),RGB(14,23,25),RGB(27,31,29),RGB(5,9,15),RGB(10,14,20),RGB(21,22,20),RGB(31,27,19)};
#define ST_SCENE_COUNT ST_MOON_CLAIM_OFFER_COUNT
#define ST_SCENE_TILES moon_claim_offer_tiles
#define ST_SCENE_MAP moon_claim_offer_map
#define ST_SCENE_ATTRS moon_claim_offer_attrs
#define ST_SCENE_PALETTE scene_palette
#define ST_SCENE_DRAW st_draw_moon_claim_offer_art
#include "quest_offer_draw.h"
