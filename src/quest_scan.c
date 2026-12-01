/* Exact nearest-unused-port search shared by the three timed quests.
 * Original placement rule: Space Trader 1.2.2 Traveler.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Temporary 120-byte reservation map; no persistent WRAM or save change.
 * Square lookup lives in switchable ROM, not the tight fixed bank.
 */
#ifdef __SDCC
#pragma bank 8
#endif
#include "campaign.h"
#include <string.h>

#ifndef ST_QUEST_SCAN_REFERENCE
#if ST_GALAXY_WIDTH != 150 || ST_GALAXY_HEIGHT != 110
#error Regenerate timed quest square table for changed galaxy geometry
#endif
static const uint16_t squares[ST_GALAXY_WIDTH]={
    0u,1u,4u,9u,16u,25u,36u,49u,64u,81u,
    100u,121u,144u,169u,196u,225u,256u,289u,324u,361u,
    400u,441u,484u,529u,576u,625u,676u,729u,784u,841u,
    900u,961u,1024u,1089u,1156u,1225u,1296u,1369u,1444u,1521u,
    1600u,1681u,1764u,1849u,1936u,2025u,2116u,2209u,2304u,2401u,
    2500u,2601u,2704u,2809u,2916u,3025u,3136u,3249u,3364u,3481u,
    3600u,3721u,3844u,3969u,4096u,4225u,4356u,4489u,4624u,4761u,
    4900u,5041u,5184u,5329u,5476u,5625u,5776u,5929u,6084u,6241u,
    6400u,6561u,6724u,6889u,7056u,7225u,7396u,7569u,7744u,7921u,
    8100u,8281u,8464u,8649u,8836u,9025u,9216u,9409u,9604u,9801u,
    10000u,10201u,10404u,10609u,10816u,11025u,11236u,11449u,11664u,11881u,
    12100u,12321u,12544u,12769u,12996u,13225u,13456u,13689u,13924u,14161u,
    14400u,14641u,14884u,15129u,15376u,15625u,15876u,16129u,16384u,16641u,
    16900u,17161u,17424u,17689u,17956u,18225u,18496u,18769u,19044u,19321u,
    19600u,19881u,20164u,20449u,20736u,21025u,21316u,21609u,21904u,22201u,
};
static const uint8_t fixed_worlds[]={0u,6u,17u,22u,32u,41u,50u,59u,67u,82u,109u,118u};
static inline void mark(uint8_t *map,uint8_t w){
    if(w<ST_SYSTEMS)map[w]=1u;
}
uint8_t st_quest_nearest_unused(const STGame *g,uint8_t destination,uint8_t stage) ST_GAME_BANKED {
    uint8_t map[ST_SYSTEMS],i,best=ST_EVENT_NO_LOCATION;
    uint16_t upper=0u;
    const STSystem *p=g->galaxy.systems,*target;
    if(destination>=ST_SYSTEMS || stage>ST_QUEST_SCAN_EXPERIMENT)return ST_EVENT_NO_LOCATION;
    target=&p[destination];
    memset(map,0,sizeof(map));
    for(i=0u;i<sizeof(fixed_worlds);i++)map[fixed_worlds[i]]=1u;
    mark(map,g->current);
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)mark(map,g->campaign.locations[i]);
    if(stage>=ST_QUEST_SCAN_CARGO){
        mark(map,g->campaign_extra.jarek_location);
        mark(map,g->campaign_extra.invasion_location);
        mark(map,g->wild.location);
        for(i=0u;i<ST_CARGO_QUEST_LOCATIONS;i++)mark(map,g->cargo_quests.locations[i]);
    }
    if(stage==ST_QUEST_SCAN_EXPERIMENT){
        mark(map,g->lottery_location);
        mark(map,g->monster_offer);mark(map,g->dragonfly_offer);
        mark(map,g->scarab_offer);mark(map,g->scarab_exit);
    }
    /* Original ascending order and strict rounded-distance comparison:
     * first candidate wins ties, even when its squared distance is larger.
     * Build the stage-specific exclusions once, not at every candidate.
     */
    for(i=0u;i<ST_SYSTEMS;i++,p++){
        uint8_t dx,dy;
        uint16_t sq;
        if(map[i])continue;
        dx=p->x>=target->x?(uint8_t)(p->x-target->x):(uint8_t)(target->x-p->x);
        dy=p->y>=target->y?(uint8_t)(p->y-target->y):(uint8_t)(target->y-p->y);
        /* Defensive fallback for synthetic/nonstandard coordinates. */
        if(dx>=ST_GALAXY_WIDTH || dy>=ST_GALAXY_WIDTH)sq=st_squared_distance(p,target);
        else sq=(uint16_t)(squares[dx]+squares[dy]);
#ifndef ST_QUEST_DISTANCE_LEGACY
        if(sq<ST_QUEST_MIN_SQUARED || (upper && sq>=upper))continue;
#endif
        if(st_quest_distance_improves(sq,&upper))best=i;
    }
    return best;
}
#endif
