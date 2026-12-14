/* Contextual port recovery text; no purchases, travel or saved state.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_DEPARTURE_GUIDANCE_H
#define ST_DEPARTURE_GUIDANCE_H
#include "service_quote.h"

#define ST_GUIDANCE_COLUMNS 20u
typedef struct {
    char reason[ST_GUIDANCE_COLUMNS+1u];
    char hint[ST_GUIDANCE_COLUMNS+1u];
} STDepartureGuidance;

/* Copy into caller RAM: callers may use different fonts and ROM banks.
 * Map guidance examines public coordinates, never remote market data. */
void st_departure_map_guidance(const STGame *g,STDepartureGuidance *out) ST_GAME_BANKED;
/* status and required_cash come from the existing voyage preflight.
 * Preserve any separate passenger/quest warning in the renderer. */
void st_departure_voyage_hint(const STGame *g,uint8_t status,uint32_t required_cash,
                             char hint[ST_GUIDANCE_COLUMNS+1u]) ST_GAME_BANKED;
/* A nonempty hint temporarily replaces the optional auto-service note.
 * The quote and the existing partial/complete feedback remain unchanged. */
void st_departure_service_guidance(const STGame *g,uint8_t mode,const STServiceQuote *quote,
                                  STDepartureGuidance *out) ST_GAME_BANKED;
#endif
