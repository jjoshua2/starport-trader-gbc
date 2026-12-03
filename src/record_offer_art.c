/* Original native quest art. GPL-2.0-or-later. */
#pragma bank 48
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_font.h"
#include "record_offer_tiles.h"
static const palette_color_t scene_palette[8]={RGB(2,4,9),RGB(7,12,18),RGB(15,22,11),RGB(27,31,17),RGB(2,4,9),RGB(7,12,18),RGB(12,23,25),RGB(26,31,29)};
#define ST_SCENE_COUNT ST_RECORD_OFFER_COUNT
#define ST_SCENE_TILES record_offer_tiles
#define ST_SCENE_MAP record_offer_map
#define ST_SCENE_ATTRS record_offer_attrs
#define ST_SCENE_PALETTE scene_palette
#define ST_SCENE_DRAW st_draw_record_offer_art
#include "quest_offer_draw.h"
