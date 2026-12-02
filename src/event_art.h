/* Original event art. GPL-2.0-or-later. */
#ifndef ST_EVENT_ART_H
#define ST_EVENT_ART_H
#include <stdint.h>
void st_draw_event_art(uint8_t event,uint8_t feedback) __banked;
#ifdef ST_WIDE_MOON_OFFER
void st_draw_moon_offer_art(void) __banked;
#ifdef ST_WIDE_JAREK_OFFER
void st_draw_jarek_offer_art(void) __banked;
#ifdef ST_WIDE_EXPERIMENT_OFFER
void st_draw_experiment_offer_art(void) __banked;
#ifdef ST_WIDE_QUEST_OFFERS
void st_draw_sealed_cargo_offer_art(void) __banked;
void st_draw_invasion_offer_art(void) __banked;
void st_draw_monster_offer_art(void) __banked;
#endif
#endif
#endif
#endif
#endif
