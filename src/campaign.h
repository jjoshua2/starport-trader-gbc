/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_CAMPAIGN_H
#define STARPORT_CAMPAIGN_H

#include <stdint.h>

#define ST_CAMPAIGN_BASE_CONTRACTS 3u
#define ST_CAMPAIGN_CONTRACTS 6u
#define ST_CAMPAIGN_CHAINS 3u
#define ST_CAMPAIGN_ROUTE_SITES 4u
#define ST_CAMPAIGN_WATER_UNITS 4u
#define ST_CAMPAIGN_DISPATCH_LIMIT 5u
#define ST_CAMPAIGN_NEED_CARGO 20u

enum {
    ST_CAMPAIGN_SURVEY,
    ST_CAMPAIGN_COURIER,
    ST_CAMPAIGN_CORSAIR,
    ST_CAMPAIGN_GLASSWATER,
    ST_CAMPAIGN_ECHO,
    ST_CAMPAIGN_LANTERN
};

enum {
    ST_CAMPAIGN_OFFER,
    ST_CAMPAIGN_ACTIVE,
    ST_CAMPAIGN_REPORT,
    ST_CAMPAIGN_DONE,
    ST_CAMPAIGN_EXPIRED
};

typedef struct {
    uint8_t home;
    uint8_t sites[ST_CAMPAIGN_CONTRACTS];
    uint8_t phases[ST_CAMPAIGN_CONTRACTS];
    uint8_t route_sites[ST_CAMPAIGN_ROUTE_SITES];
    uint8_t steps[ST_CAMPAIGN_CHAINS];
    uint8_t dispatch_days;
} STCampaign;

#endif
