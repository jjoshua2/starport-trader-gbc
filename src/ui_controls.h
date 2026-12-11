/* Shared native action prompts. GPL-2.0-or-later. */
#ifndef ST_UI_CONTROLS_H
#define ST_UI_CONTROLS_H
#include "game.h"
enum {
    ST_CTL_NONE,ST_CTL_BUY,ST_CTL_SELL,ST_CTL_DUMP,ST_CTL_JETTISON,
    ST_CTL_TAKE,ST_CTL_CANCEL,ST_CTL_BACK,ST_CTL_SELECT,ST_CTL_DISMISS,
    ST_CTL_HIRE,ST_CTL_CONFIRM,ST_CTL_NO,ST_CTL_TOGGLE,ST_CTL_TRADE,
    ST_CTL_ACCEPT,ST_CTL_OK,ST_CTL_NEXT,ST_CTL_CLOSE,ST_CTL_TITLE,
    ST_CTL_DONE,ST_CTL_WARP,ST_CTL_JUMP,ST_CTL_LEAVE,
    ST_CTL_EXIT,ST_CTL_MARKET,ST_CTL_QUANTITY,ST_CTL_MAP,ST_CTL_ROUTE,ST_CTL_SERVICE,
    ST_CTL_ATTACK,ST_CTL_RETREAT,ST_CTL_STOP,ST_CTL_TRACK,ST_CTL_UNTRACK,ST_CTL_COUNT
};
#define ST_CTL_A_TILE 95u
#define ST_CTL_B_TILE 96u
/* Only call on console pages which own BG0 95/96 and have a free
 * palette. Bit 7 requests the existing slot without recoloring it;
 * this is useful on the market whose eight palette slots are occupied.
 * Do not call on the chart, murals or art-integrated legends. */
void st_ui_action_footer(uint8_t a,uint8_t b,uint8_t slot) ST_GAME_BANKED;
/* Equipment shop only: item 255 = empty, 254 = unavailable. */
void st_ui_equipment_panel(uint8_t cat,uint8_t item,uint8_t init) ST_GAME_BANKED;
#endif
