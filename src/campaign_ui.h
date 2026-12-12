#ifndef ST_CAMPAIGN_UI_H
#define ST_CAMPAIGN_UI_H
#include "campaign.h"
void st_draw_campaign_event(const STGame *g,uint8_t feedback) ST_GAME_BANKED;
uint8_t st_draw_campaign_log(const STGame *g,uint8_t cursor,uint8_t tracked,uint8_t *selected_world) ST_GAME_BANKED;
uint8_t st_update_campaign_log(const STGame *g,uint8_t previous,uint8_t cursor,uint8_t tracked) ST_GAME_BANKED;
#endif
