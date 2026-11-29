/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_CAMPAIGN_H
#define STARPORT_CAMPAIGN_H

#include <stdint.h>

#define ST_CAMPAIGN_CONTRACTS 3u

enum {
    ST_CAMPAIGN_SURVEY,
    ST_CAMPAIGN_COURIER,
    ST_CAMPAIGN_CORSAIR
};

enum {
    ST_CAMPAIGN_OFFER,
    ST_CAMPAIGN_ACTIVE,
    ST_CAMPAIGN_REPORT,
    ST_CAMPAIGN_DONE
};

typedef struct {
    uint8_t home;
    uint8_t sites[ST_CAMPAIGN_CONTRACTS];
    uint8_t phases[ST_CAMPAIGN_CONTRACTS];
} STCampaign;

#endif
