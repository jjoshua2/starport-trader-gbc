/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_CAMPAIGN_UI_H
#define STARPORT_CAMPAIGN_UI_H

#include "game.h"

enum { ST_SERVICE_CONTRACTS, ST_SERVICE_NEWS, ST_SERVICE_CARGO, ST_SERVICE_BEACON, ST_SERVICE_COUNT };
#define ST_CAMPAIGN_PAGE_SIZE 3u
#define ST_NEWS_PAGE_COUNT ((ST_CAMPAIGN_CONTRACTS+ST_CAMPAIGN_PAGE_SIZE-1u)/ST_CAMPAIGN_PAGE_SIZE)

void st_draw_services(uint8_t selection) __banked;
void st_draw_contracts(const STGame *game,uint8_t selection,uint8_t feedback) __banked;
void st_draw_port_news(const STGame *game,uint8_t edition) __banked;

#endif
