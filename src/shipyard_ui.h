/* GPL-2.0-or-later */
#ifndef ST_SHIPYARD_UI_H
#define ST_SHIPYARD_UI_H
#include "game.h"
enum { ST_OFFER_BROWSE, ST_OFFER_DETAILS, ST_OFFER_CONFIRM };
/* Resident updates keep the gantries and emphasis font. Panel changes also
 * keep the current hull; hull changes always replace its complete art. */
enum { ST_SHOWCASE_PANEL, ST_SHOWCASE_ENTER, ST_SHOWCASE_HULL };
void st_draw_ship_offer(const STGame *g,uint8_t hull,uint8_t page,uint8_t keep,uint8_t mode) ST_GAME_BANKED;
#endif
