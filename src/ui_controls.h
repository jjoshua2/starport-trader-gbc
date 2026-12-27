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
    ST_CTL_ATTACK,ST_CTL_RETREAT,ST_CTL_STOP,ST_CTL_TRACK,ST_CTL_UNTRACK,
    ST_CTL_RETIRE,ST_CTL_RANKINGS,ST_CTL_INSTALL_POD,
    ST_CTL_ENABLE_POLICY,ST_CTL_CANCEL_POLICY,ST_CTL_PRICES,ST_CTL_CHANGE,
    ST_CTL_SPECIAL,ST_CTL_RETRY,ST_CTL_DISCARD,ST_CTL_MANAGE,ST_CTL_RESET,
    ST_CTL_PASS,ST_CTL_INSPECT,ST_CTL_BRIBE,ST_CTL_SURRENDER,ST_CTL_PAY,
    ST_CTL_SALVAGE,ST_CTL_BOARD,ST_CTL_GIVE,ST_CTL_MEET,ST_CTL_DRINK,
    ST_CTL_FLY,ST_CTL_MISSION,ST_CTL_PORT,ST_CTL_REPORT,ST_CTL_QUESTS,
    ST_CTL_BUY_ONE,ST_CTL_SELL_ONE,ST_CTL_FILE,ST_CTL_SIGN,ST_CTL_ABANDON,
    ST_CTL_INSTALL,ST_CTL_REPAIR,ST_CTL_END,ST_CTL_FLEE,ST_CTL_SKIP,ST_CTL_BANK,ST_CTL_COUNT
};
#ifdef ST_ACHIEVEMENT_REVIEW
#define ST_MARKET_BUY_HINT "L/R Tabs  SEL:Prices"
#else
#define ST_MARKET_BUY_HINT "LEFT/RIGHT Buy/Sell"
#endif
#define ST_CTL_A_TILE 95u
#define ST_CTL_B_TILE 96u
/* Inline bank keys and precomposed quest maps own the same two tiles. */
void st_front_good_art(uint8_t good) ST_GAME_BANKED;
void st_ui_load_caps(void) ST_GAME_BANKED;
/* A private renderer owns two consecutive BG0 slots and publishes its own
 * footer packet. This loads only the canonical A/B patterns, not a row. */
void st_ui_load_caps_at(uint8_t first) ST_GAME_BANKED;
/* Only call on console pages which own BG0 95/96 and have a free
 * palette. Bit 7 requests the existing slot without recoloring it;
 * this is useful on the market whose eight palette slots are occupied.
 * The galaxy chart preserves palette 0. Do not touch the local raster or murals. */
void st_ui_action_footer(uint8_t a,uint8_t b,uint8_t slot) ST_GAME_BANKED;
/* Equipment shop only: item 255 = empty, 254 = unavailable. */
void st_ui_equipment_panel(uint8_t cat,uint8_t item,uint8_t init) ST_GAME_BANKED;
#endif
