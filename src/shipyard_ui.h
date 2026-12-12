/* GPL-2.0-or-later */
#ifndef ST_SHIPYARD_UI_H
#define ST_SHIPYARD_UI_H
#include "game.h"
enum { ST_OFFER_BROWSE, ST_OFFER_DETAILS, ST_OFFER_CONFIRM };
/* Only switch panels without loading the art when staying on this hull. */
void st_draw_ship_offer(const STGame *g,uint8_t hull,uint8_t page,uint8_t keep,uint8_t load_art) ST_GAME_BANKED;
#endif
