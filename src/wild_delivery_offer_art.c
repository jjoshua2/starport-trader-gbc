/* Original native quest art. GPL-2.0-or-later. */
#pragma bank 55
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_font.h"
#include "wild_delivery_offer_tiles.h"
static const palette_color_t scene_palette[8]={RGB(2,4,9),RGB(7,12,18),RGB(19,10,22),RGB(30,22,26),RGB(2,4,9),RGB(7,12,18),RGB(11,20,25),RGB(23,29,30)};
#define ST_SCENE_COUNT ST_WILD_DELIVERY_OFFER_COUNT
#define ST_SCENE_TILES wild_delivery_offer_tiles
#define ST_SCENE_MAP wild_delivery_offer_map
#define ST_SCENE_ATTRS wild_delivery_offer_attrs
#define ST_SCENE_PALETTE scene_palette
#define ST_SCENE_DRAW st_draw_wild_delivery_offer_art
#include "quest_offer_draw.h"
