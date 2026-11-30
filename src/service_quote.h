/* Read-only service quotes and exact commit; no new economic rules. GPL-2.0-or-later. */
#ifndef ST_SERVICE_QUOTE_H
#define ST_SERVICE_QUOTE_H
#include "game.h"
enum { ST_SERVICE_FUEL=1u,ST_SERVICE_REPAIR=2u,ST_SERVICE_BOTH=3u };
typedef struct {
    uint8_t fuel;
    uint16_t hull;
    uint32_t fuel_cost,repair_cost;
} STServiceQuote;
/* Use the same cash rules as manual refuel/repair, including partial service.
 * When both are explicitly selected, refuel first, then repair from cash left. */
void st_game_service_quote(const STGame *g,uint8_t mode,STServiceQuote *quote) ST_GAME_BANKED;
uint8_t st_game_service_apply(STGame *g,uint8_t mode) ST_GAME_BANKED;
/* Automatic arrival servicing uses surplus cash only. The read-only quote
 * protects the cheapest feasible departure and working inventory; manual
 * purchases retain the original unrestricted affordability rules. */
void st_game_auto_service_quote(const STGame *g,STServiceQuote *quote) ST_GAME_BANKED;
void st_game_auto_service(STGame *g) ST_GAME_BANKED;
/* Controller-only onboarding. Automatic arrival maintenance uses the
 * ordinary backend directly and therefore never increments these counts. */
void st_service_tip_note_manual(STGame *g,uint8_t mode) ST_GAME_BANKED;
uint8_t st_service_tip_pending(const STGame *g) ST_GAME_BANKED;
void st_service_tip_answer(STGame *g,uint8_t mode,uint8_t yes) ST_GAME_BANKED;
#endif
