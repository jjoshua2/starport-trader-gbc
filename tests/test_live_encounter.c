/* Live travel encounter integration tests; SPDX-License-Identifier: GPL-2.0-or-later */
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;
static uint8_t near_world(const STGame *s){
    uint8_t i;
    for(i=0;i<ST_SYSTEMS;i++)if(i!=s->current &&
        st_rounded_distance(&s->galaxy.systems[s->current],&s->galaxy.systems[i])<=s->fuel)
        return i;
    return s->current;
}
int main(void){
    uint16_t contacts=0;
    uint8_t seed;
    assert(st_game_new(&g,7654321u,2u));
    assert(!g.encounter.active && g.encounter.ticks_left==0u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
    for(seed=0;seed<30u;seed++){
        uint8_t tries=0;
        assert(st_game_new(&g,1234u+seed*971u,2u));
        g.galaxy.systems[g.current].market.politics=0u;
        st_game_begin_encounter_route(&g);
        while(g.encounter.active && tries++<ST_ROUTE_ROLLS+1u){
            uint8_t result;
            STEncounterState *e=&g.encounter;
            uint16_t old_hull=g.hull;
            assert(e->kind>=ST_ENC_PIRATE && e->kind<=ST_ENC_TRADER);
            assert(e->session.opponent.ship.ship_type<ST_BUYABLE_SHIPS);
            assert(e->session.opponent.ship.hull>0u);
            contacts++;
            if(e->kind==ST_ENC_PIRATE){
                /* Beginner level originally guarantees an unscathed escape. */
                g.difficulty=ST_ENC_BEGINNER;
                e->session.difficulty=ST_ENC_BEGINNER;
                result=st_game_encounter_action(&g,ST_ENC_ACTION_FLEE);
                assert(result==ST_ENC_OUTCOME_ESCAPED);
                assert(g.hull==old_hull);
                g.difficulty=ST_ENC_NORMAL;
            }else{
                result=st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE);
                assert(result==ST_ENC_OUTCOME_ADVANCED);
            }
            assert(!g.game_over);
        }
    }
    assert(contacts>0);
    assert(st_game_new(&g,1984321u,2u));
    {uint8_t dest=near_world(&g);
     assert(dest!=g.current);
     assert(st_game_travel(&g,dest)==ST_TRADE_OK);
     assert(g.current==dest && g.encounter.ticks_left<=ST_ROUTE_ROLLS);
    }
    assert(st_game_new(&g,7654321u,2u));
    /* Force simple deterministic pirate opponent with no weapons; player's
     * original Gnat pulse laser can defeat it over repeated fair dice rolls.
     */
    g.encounter.active=1u;
    g.encounter.kind=ST_ENC_PIRATE;
    g.encounter.ticks_left=0u;
    memset(&g.encounter.session,0,sizeof(g.encounter.session));
    g.encounter.session.phase=ST_ENC_ACTIVE;
    g.encounter.session.difficulty=2u;
    g.encounter.session.hostile=1u;
    g.encounter.session.opponent.kind=ST_ENC_PIRATE;
    g.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    g.encounter.session.opponent.ship.max_hull=100u;
    g.encounter.session.opponent.ship.hull=1u;
    g.encounter.session.opponent.ship.pilot=1u;
    g.encounter.session.opponent.ship.fighter=1u;
    g.encounter.session.opponent.ship.engineer=1u;
    g.encounter.session.opponent.ship.ship_size=1u;
    g.encounter.session.opponent.ship.weapon[0]=-1;
    g.encounter.session.opponent.ship.shield[0]=-1;
    g.encounter.session.player.ship_type=ST_SHIP_GNAT;
    g.encounter.session.player.ship_size=1u;
    g.encounter.session.player.max_hull=100u;
    g.encounter.session.player.hull=g.hull;
    g.encounter.session.player.fighter=5u;
    g.encounter.session.player.pilot=5u;
    g.encounter.session.player.engineer=5u;
    g.encounter.session.player.weapon[0]=0;
    g.encounter.session.player.shield[0]=-1;
    g.encounter.session.police_record=g.police_score;
    {
        uint8_t i;
        uint32_t prior=g.credits;
        for(i=0;i<150u && g.encounter.active;i++)
            (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
        assert(!g.encounter.active && !g.game_over);
        assert(g.credits>prior && g.reputation>0u && g.police_score>0);
    }
    printf("PASS: %u original-risk contacts, escaped pirates, trader/police pass, live route and bounty\n",contacts);
    return 0;
}
