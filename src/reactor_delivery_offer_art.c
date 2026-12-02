/* Original native quest art. GPL-2.0-or-later. */
#pragma bank 55
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_font.h"
#include "reactor_delivery_offer_tiles.h"
static const palette_color_t scene_palette[8]={RGB(2,4,9),RGB(7,12,18),RGB(26,13,5),RGB(31,28,14),RGB(2,4,9),RGB(7,12,18),RGB(12,23,25),RGB(26,31,29)};
#define ST_SCENE_COUNT ST_REACTOR_DELIVERY_OFFER_COUNT
#define ST_SCENE_TILES reactor_delivery_offer_tiles
#define ST_SCENE_MAP reactor_delivery_offer_map
#define ST_SCENE_ATTRS reactor_delivery_offer_attrs
#define ST_SCENE_PALETTE scene_palette
#define ST_SCENE_DRAW st_draw_reactor_delivery_offer_art
#include "quest_offer_draw.h"
