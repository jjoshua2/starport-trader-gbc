/* Projected native 160x144 GBC map: coordinate and fuel range invariants. */
#include "map_projection.h"
#include "bank_rules.h"
#include "campaign.h"
#include "experiment.h"
#include "boss_quests.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
static STGame game,before;
static void test_known_quests(void){
    uint8_t worlds[ST_MAP_QUEST_MAX],n,i;
    assert(st_game_new(&game,0xCAFE1234UL,2));
    assert(!st_map_quest_targets(&game,worlds)); /* Hidden offers don't count. */
    game.campaign.moon_bought=1u;game.campaign.medicine=1u;
    game.campaign.artifact=1u; /* No specific named destination. */
    game.experiment_status=1u;game.experiment_offer=ST_EVENT_NO_LOCATION;
    game.dragonfly_status=2u;
    n=st_map_quest_targets(&game,worlds);
    assert(n==4u && worlds[0]==ST_EVENT_UTOPIA && worlds[1]==ST_EVENT_JAPORI &&
           worlds[2]==ST_BOSS_MELINA && worlds[3]==ST_EX_DALED);
    game.current=3u;game.fuel=14u;
    game.galaxy.systems[3u].x=0u;game.galaxy.systems[3u].y=0u;
    for(i=0u;i<n;i++){
        game.galaxy.systems[worlds[i]].x=i<2u?5u:100u;
        game.galaxy.systems[worlds[i]].y=5u;
    }
    for(i=0u;i<ST_WORMHOLES;i++)game.galaxy.wormholes[i]=10u+i;
    before=game;
    assert(st_map_next_quest(&game,3u,1u)==ST_EVENT_JAPORI);
    assert(st_map_next_quest(&game,ST_EVENT_JAPORI,1u)==ST_EVENT_UTOPIA);
    assert(st_map_next_quest(&game,ST_EVENT_UTOPIA,0u)==ST_EVENT_JAPORI);
    assert(!memcmp(&game,&before,sizeof(game)));
    game.campaign.moon_bought=0u;game.campaign.medicine=2u;
    assert(st_map_next_quest(&game,3u,1u)==3u);
}
static void test_voyage_preview(void){
    STVoyagePreview q;
    uint8_t exit;
    assert(st_game_new(&game,0xCAFE1234UL,2));
    game.current=game.galaxy.wormholes[0];exit=game.galaxy.wormholes[1];
    game.fuel=0u;game.credits=56u;game.debt=100u;before=game;
    st_map_voyage_preview(&game,exit,0u,&q);
    assert(!memcmp(&game,&before,sizeof(game)));
    assert(q.status==ST_TRADE_OK && q.required_cash==50u && q.interest==10u &&
           q.cash_paid==56u && q.debt_added==4u);
    assert(st_game_travel(&game,exit)==ST_TRADE_OK);
    assert(game.credits==before.credits-q.cash_paid && game.debt==before.debt+q.debt_added);
    game=before;
    st_map_voyage_preview(&game,exit,1u,&q);
    assert(q.required_cash==50u && !q.cash_paid && !q.interest && !q.debt_added);
    game.credits=49u;
    st_map_voyage_preview(&game,exit,0u,&q);
    assert(q.status==ST_TRAVEL_NO_FUNDS && q.required_cash==50u);
    st_map_voyage_preview(&game,exit,1u,&q);
    assert(q.status==ST_TRAVEL_NO_FUNDS);
    game.debt=100001u;
    st_map_voyage_preview(&game,exit,0u,&q);
    assert(q.status==ST_TRAVEL_DEBT_LIMIT);
    game=before;game.credits=1000u;game.services.escape_pod=game.services.insurance=1u;
    st_map_voyage_preview(&game,exit,0u,&q);
    assert(q.required_cash==50u+st_game_next_service_cost(&game));
    assert(q.cash_paid==q.required_cash+10u && !q.debt_added);
}
static void test_known_layers(void){
    uint8_t w,far=ST_SYSTEMS,near=ST_SYSTEMS,p,tech;
    assert(st_game_new(&game,0xCAFE1234UL,2u));
    for(w=0u;w<ST_SYSTEMS;w++){
        if(st_map_is_reachable(&game,w))near=w;
        else if(w!=game.current && !st_game_visited(&game,w))far=w;
    }
    assert(near<ST_SYSTEMS && far<ST_SYSTEMS);
    before=game;
    assert(st_map_known_band(&game,far,0u,ST_MAP_VIEW_TECH)==5u);
    assert(st_map_known_band(&game,far,0u,ST_MAP_VIEW_GOV)==ST_MAP_GOV_UNKNOWN);
    assert(st_map_known_band(&game,near,1u,ST_MAP_VIEW_TECH)<=4u);
    assert(st_map_known_band(&game,near,1u,ST_MAP_VIEW_GOV)<=15u);
    assert(st_map_known_band(&game,game.current,0u,ST_MAP_VIEW_GOV)<=15u);
    assert(!memcmp(&game,&before,sizeof(game)));
    game.galaxy.systems[far].market.tech=7u;
    assert(st_map_known_band(&game,far,0u,ST_MAP_VIEW_TECH)==5u);
    st_game_mark_visited(&game,far);
    assert(st_map_known_band(&game,far,0u,ST_MAP_VIEW_TECH)==4u);
    assert(st_map_known_band(&game,ST_SYSTEMS,1u,ST_MAP_VIEW_TECH)==5u);
    /* Independently enumerate all 136 government/technology pairs. */
    for(p=0u;p<ST_POLITICS;p++)for(tech=0u;tech<8u;tech++){
        uint8_t family=(p==1u || p==4u)?1u:
            (p==2u || p==7u || p==8u || p==10u || p==13u)?2u:
            (p==9u || p==11u || p==16u)?3u:(p==5u || p==15u)?4u:5u;
        game.galaxy.systems[far].market.politics=p;
        game.galaxy.systems[far].market.tech=tech;
        assert(st_map_known_band(&game,far,0u,ST_MAP_VIEW_GOV)==
            1u+3u*(family-1u)+(tech>=6u?2u:tech>=3u?1u:0u));
    }
    assert(st_map_known_band(&game,ST_SYSTEMS,1u,ST_MAP_VIEW_GOV)==ST_MAP_GOV_UNKNOWN);
}
int main(void){
    uint8_t i,old,neighbor=ST_SYSTEMS;
    /* Compare every possible input byte, including defensive clamps. */
    {
        STSystem s={0};
        unsigned n;
        for(n=0;n<256u;n++){
            unsigned x=ST_MAP_X0+n*ST_MAP_COLUMNS/ST_GALAXY_WIDTH;
            unsigned y=ST_MAP_Y0+n*ST_MAP_ROWS/ST_GALAXY_HEIGHT;
            s.x=s.y=(uint8_t)n;
            if(x>=ST_MAP_X0+ST_MAP_COLUMNS)x=ST_MAP_X0+ST_MAP_COLUMNS-1u;
            if(y>=ST_MAP_Y0+ST_MAP_ROWS)y=ST_MAP_Y0+ST_MAP_ROWS-1u;
            assert(st_map_column(&s)==x && st_map_row(&s)==y);
        }
    }
    test_voyage_preview();
    test_known_quests();
    test_known_layers();
    assert(st_game_new(&game,0xCAFE1234UL,2));
    for(i=0;i<ST_SYSTEMS;i++){
        const STSystem *s=&game.galaxy.systems[i];
        assert(st_map_column(s)>=ST_MAP_X0);
        assert(st_map_column(s)<ST_MAP_X0+ST_MAP_COLUMNS);
        assert(st_map_row(s)>=ST_MAP_Y0);
        assert(st_map_row(s)<ST_MAP_Y0+ST_MAP_ROWS);
        if(st_map_is_reachable(&game,i))neighbor=i;
    }
    assert(neighbor<ST_SYSTEMS);
    /* Exhaustively compare reachability over the seeded galaxy at
     * representative fuel capacities, including zero and max byte. */
    {
        static const uint8_t tanks[]={0u,1u,14u,18u,35u,100u,255u};
        uint8_t source,dest,t;
        uint8_t initial_current=game.current,initial_fuel=game.fuel;
        for(source=0;source<ST_SYSTEMS;source++){
            game.current=source;
            for(t=0;t<sizeof(tanks);t++){
                uint8_t bits[ST_MAP_REACHABLE_BYTES],count,expected_count=0u;
                game.fuel=tanks[t];
                count=st_map_reachable_set(&game,bits);
                for(dest=0;dest<ST_SYSTEMS;dest++){
                    uint8_t expected=(uint8_t)(dest!=source &&
                        (st_is_wormhole_route(&game.galaxy,source,dest) ||
                         st_within_travel_range(&game.galaxy.systems[source],&game.galaxy.systems[dest],game.fuel)));
                    assert(st_map_is_reachable(&game,dest)==expected);
                    assert(!!(bits[dest>>3]&(1u<<(dest&7u)))==expected);
                    expected_count+=expected;
                }
                assert(count==expected_count);
            }
        }
        game.current=initial_current;game.fuel=initial_fuel;
    }
    assert(!st_map_is_reachable(&game,game.current));
    assert(!st_map_is_reachable(&game,ST_SYSTEMS));
    old=game.current;
    game.current=game.galaxy.wormholes[0];
    game.fuel=0;
    assert(st_map_is_reachable(&game,game.galaxy.wormholes[1]));
    assert(!st_map_is_reachable(&game,game.galaxy.wormholes[0]));
    game.current=old;
    /* sqrt(212) is above 14.5 parsecs but costs 14. A true 15 does not fit. */
    game.current=0u;
    game.fuel=14u;
    for(i=0;i<ST_WORMHOLES;i++)game.galaxy.wormholes[i]=(uint8_t)(10u+i);
    game.galaxy.systems[0].x=0u;game.galaxy.systems[0].y=0u;
    game.galaxy.systems[1].x=14u;game.galaxy.systems[1].y=4u;
    game.galaxy.systems[2].x=15u;game.galaxy.systems[2].y=0u;
    assert(st_travel_distance(&game.galaxy.systems[0],&game.galaxy.systems[1])==14u);
    assert(st_map_is_reachable(&game,1u) && !st_map_is_reachable(&game,2u));
    assert(st_game_travel(&game,2u)==ST_TRAVEL_TOO_FAR);
    assert(st_game_travel(&game,1u)==ST_TRADE_OK && game.fuel==0u);
    printf("PASS: all 120 planet coordinates, truncated route distances, fuel boundary and wormhole navigation\n");
    return 0;
}
