#ifndef ST_CAMPAIGN_UI_H
#define ST_CAMPAIGN_UI_H
#include "campaign.h"
void st_draw_campaign_event(const STGame *g,uint8_t feedback) ST_GAME_BANKED;
/* The selected card returns its saved objective identity, or zero when its
 * destination is undisclosed. Distances stay local to the log's world cache. */
uint8_t st_draw_campaign_log(const STGame *g,uint8_t cursor,uint8_t *selected_id) ST_GAME_BANKED;
void st_draw_quest_discovery(const STGame *g,uint8_t tracking) ST_GAME_BANKED;
uint8_t st_update_campaign_log(const STGame *g,uint8_t previous,uint8_t cursor) ST_GAME_BANKED;
/* The visible selected card's ordinary direct route, or ST_SYSTEMS.
 * Shared by its shortcut hint and action; never changes saved tracking. */
uint8_t st_campaign_log_map_target(const STGame *g,uint8_t cursor) ST_GAME_BANKED;
#endif
