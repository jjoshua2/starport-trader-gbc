/* Shared simultaneous-quest fixture for both cartridge save schemas.
 * Synthetic quest progress; real game construction and save validation.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_QUEST_LOG_FIXTURE_H
#define ST_TEST_QUEST_LOG_FIXTURE_H
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "experiment.h"

static uint8_t st_test_quest_overflow(STGame *g,uint8_t extra){
    if(extra){
        uint8_t home=g->current,world;
        /* Obtain the tenth quest through its real acceptance path before
         * installing the simultaneous-progress fixture. Avoid private
         * location indices or exposing the hidden delivery destination. */
        for(world=0u;world<ST_SYSTEMS;world++){
            g->current=world;
            if(st_campaign_event(g)==ST_EVENT_ARTIFACT_PICKUP)break;
        }
        if(world==ST_SYSTEMS || st_campaign_accept(g)!=ST_TRADE_OK)return 0u;
        g->current=home;
    }
    g->credits=600000UL;
    g->galaxy.systems[g->current].market.tech=7u;
    st_game_quotes(g);
    if(st_game_purchase_ship(g,8u)!=ST_TRADE_OK)return 0u;
    g->campaign.moon_bought=1u;
    /* Active antidote keeps its original pickup for a rescue retry. */
    g->campaign.medicine=1u;
    g->campaign_extra.jarek=1u;g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
    g->campaign_extra.invasion=ST_INVASION_REWARD;
    g->campaign_extra.invasion_location=ST_EVENT_NO_LOCATION;
    g->cargo_quests.reactor=ST_REACTOR_REWARD;
    g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
    st_tribbles_set(g,100000UL);
    g->monster_status=2u;g->monster_offer=ST_EVENT_NO_LOCATION;
    st_boss_set_monster_hull(g,0u);
    g->dragonfly_status=5u;g->dragonfly_offer=ST_EVENT_NO_LOCATION;
    g->experiment_status=ST_EX_READY;g->experiment_offer=ST_EVENT_NO_LOCATION;
    return 1u;
}
#endif
