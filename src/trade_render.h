#ifndef STARPORT_TRADE_RENDER_H
#define STARPORT_TRADE_RENDER_H
#include "game.h"

#ifdef __SDCC
#define ST_TRADE_RENDER_BANKED __banked
#else
#define ST_TRADE_RENDER_BANKED
#endif

/* Extended builds share the roomy trade dialog bank. Keep the compact
 * 32-bank development build on its proven row-at-a-time renderer. */
#if defined(ST_TRADE_DIALOG_BANK63) && !defined(ST_MARKET_PACKET_REFERENCE)
#define ST_MARKET_PACKET_FAST 1
#endif
#if defined(ST_MARKET_PACKET_FAST) && defined(ST_MARKET_DIRECT_PREVIEW) && \
    !defined(ST_MARKET_TERMINAL_PREVIEW) && !defined(ST_UI_CLEAR_REFERENCE)
#define ST_MARKET_TAB_UPDATE 1
#endif
void st_draw_market_prices(const STGame *game,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED;
void st_move_market_cursor(const STGame *game,uint8_t previous,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED;
void st_draw_trade_icon(uint8_t commodity) ST_TRADE_RENDER_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
void st_draw_ledger_icons(const uint8_t *ids,uint8_t count) ST_TRADE_RENDER_BANKED;
#endif
void st_draw_goods_icons(uint8_t row,uint8_t resident) ST_TRADE_RENDER_BANKED;
enum { ST_TRADE_TONE_BUY, ST_TRADE_TONE_SELL, ST_TRADE_TONE_CAUTION };
void st_trade_dialog_accent(uint8_t tone) ST_TRADE_RENDER_BANKED;
void st_trade_profit_accent(int8_t sign,uint8_t init) ST_TRADE_RENDER_BANKED;
void st_trade_render_clear(void) ST_TRADE_RENDER_BANKED;
#endif
