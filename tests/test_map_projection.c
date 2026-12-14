/* Projected native 160x144 GBC map: coordinate and fuel range invariants. */
#include "map_projection.h"
#include "local_chart_pack.h"
#include "bank_rules.h"
#include "campaign.h"
#include "experiment.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
static STGame game,before;
static void test_pin(void){
    uint8_t id;
    assert(st_game_new(&game,12345u,2u));
    assert(st_map_pinned_world(&game)==ST_SYSTEMS);
    /* A saved identity cannot disclose an unaccepted offer. ID 10 is
     * reserved for the integrated legacy quest and is inert in Classic. */
    for(id=1u;id<=10u;id++){
        game.career_extension[ST_QUEST_PIN_BYTE]=id;
        assert(st_map_pinned_world(&game)==ST_SYSTEMS);
    }
    game.campaign.medicine=1u;game.dragonfly_status=1u;
    st_map_pin(&game,ST_BOSS_BARATAS,0u);
    assert(game.career_extension[ST_QUEST_PIN_BYTE]==8u && st_map_pinned_world(&game)==ST_BOSS_BARATAS);
    game.campaign.medicine=2u;game.dragonfly_status=2u;
    assert(game.career_extension[ST_QUEST_PIN_BYTE]==8u && st_map_pinned_world(&game)==ST_BOSS_MELINA);
    game.dragonfly_status=7u;
    assert(st_map_pinned_world(&game)==ST_SYSTEMS);
    game.career_extension[ST_QUEST_PIN_BYTE]=255u;
    assert(st_map_pinned_world(&game)==ST_SYSTEMS);
    st_map_pin(&game,ST_EVENT_JAPORI,0u);
    assert(!game.career_extension[ST_QUEST_PIN_BYTE]);
    game.campaign.moon_bought=1u;
    st_map_pin(&game,ST_EVENT_UTOPIA,0u);
    assert(st_game_new(&game,12346u,2u) && !game.career_extension[ST_QUEST_PIN_BYTE]);
}
static void test_known_quests(void){
    uint8_t worlds[ST_MAP_QUEST_MAX],n,i;
    assert(st_game_new(&game,0xCAFE1234UL,2));
    assert(!st_map_quest_targets(&game,worlds)); /* Hidden offers don't count. */
    before=game;
    assert(!st_map_quest_targets(&game,0));
    game.campaign.artifact=1u; /* An undisclosed destination is still hidden. */
    assert(!st_map_quest_targets(&game,0));
    game.campaign.artifact=0u;
    assert(!memcmp(&game,&before,sizeof(game)));
    game.campaign.moon_bought=1u;game.campaign.medicine=1u;
    game.campaign.artifact=1u; /* No specific named destination. */
    game.experiment_status=1u;game.experiment_offer=ST_EVENT_NO_LOCATION;
    game.dragonfly_status=2u;
    n=st_map_quest_targets(&game,worlds);
    before=game;
    assert(st_map_quest_targets(&game,0)==1u);
    assert(!memcmp(&game,&before,sizeof(game)));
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
/* The native chart reserves fixed 8x8 glyph columns. Guard the actual
 * catalog and disclosed destinations, not a hypothetical trackable world.
 * The controller regression checks pixels at the longest legal boundary. */
static void test_navigator_name_widths(void){
    static const uint8_t dragonfly_worlds[]={
        ST_BOSS_BARATAS,ST_BOSS_MELINA,ST_BOSS_REGULAS,
        ST_BOSS_ZALKON,ST_BOSS_ZALKON,ST_BOSS_ZALKON
    };
    uint8_t worlds[ST_MAP_QUEST_MAX],i,n,phase,stage;
    for(i=0u;i<ST_SYSTEMS;i++){
        /* Galaxy header: current name in columns 0..9, then a gap.
         * Local footer: ordinary planet name before telemetry at 11. */
        assert(strlen(st_system_names[i])+1u<=11u);
    }
    assert(st_game_new(&game,0xCAFE1234UL,2u));
    /* Synthetic aggregate of individually disclosed quest states, solely
     * for the pure target enumerator (not a legal simultaneous career). */
    game.campaign.moon_bought=1u;
    game.campaign.medicine=1u;
    game.campaign_extra.jarek=1u;
    game.campaign_extra.invasion=1u;
    game.wild.status=1u;
    game.cargo_quests.reactor=1u;
    game.monster_status=1u;
    game.experiment_status=1u;
    for(stage=0u;stage<2u;stage++){
        if(stage){
            game.campaign_extra.invasion=ST_INVASION_REWARD;
            game.cargo_quests.reactor=ST_REACTOR_REWARD;
            game.monster_status=2u;
            game.experiment_status=ST_EX_FAILED-1u;
        }
        for(phase=1u;phase<=6u;phase++){
            game.dragonfly_status=phase;
            n=st_map_quest_targets(&game,worlds);
            assert(n==9u);
            assert(worlds[0]==ST_EVENT_UTOPIA && worlds[1]==ST_EVENT_JAPORI &&
                   worlds[2]==ST_EVENT_DEVIDIA && worlds[3]==ST_EVENT_GEMULON &&
                   worlds[4]==ST_EVENT_KRAVAT && worlds[5]==ST_REACTOR_NIX &&
                   worlds[6]==ST_BOSS_ACAMAR && worlds[7]==dragonfly_worlds[phase-1u] &&
                   worlds[8]==ST_EX_DALED);
            for(i=0u;i<n;i++){
                size_t length;
                assert(worlds[i]<ST_SYSTEMS);
                /* These literal bytes are the existing save ABI, not
                 * card positions. Exercise both decoding a saved ID and
                 * selecting its current world throughout quest phases. */
                game.career_extension[ST_QUEST_PIN_BYTE]=(uint8_t)(i+1u);
                assert(st_map_pinned_world(&game)==worlds[i]);
                st_map_pin(&game,worlds[i],0u);
                assert(game.career_extension[ST_QUEST_PIN_BYTE]==i+1u);
                length=strlen(st_system_names[worlds[i]]);
                /* Galaxy: T: + name fits nine cells. Local header:
                 * Goal: + name + gap fits 14 before up to "187 pc".
                 * The local footer's quest star also fits before col 11. */
                if(length+2u>9u || length+6u+1u>14u || length+1u+1u>11u)
                    fprintf(stderr,"Navigator label too wide: %s\n",st_system_names[worlds[i]]);
                assert(length+2u<=9u && length+6u+1u<=14u && length+1u+1u<=11u);
            }
        }
    }
    puts("PASS: native Navigator name widths across every disclosed quest destination");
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
static void test_public_tech(void){
    uint8_t w,far=ST_SYSTEMS,tech;
    assert(st_game_new(&game,0xCAFE1234UL,2u));
    for(w=0u;w<ST_SYSTEMS;w++)
        if(w!=game.current && !st_map_is_reachable(&game,w) && !st_game_visited(&game,w))far=w;
    assert(far<ST_SYSTEMS);
    for(tech=0u;tech<8u;tech++){
        game.galaxy.systems[far].market.tech=tech;
        before=game;
        assert(st_map_tech_code(&game,far)==tech+1u);
        assert(!memcmp(&game,&before,sizeof(game)));
    }
    assert(st_map_tech_code(&game,ST_SYSTEMS)==ST_MAP_TECH_MIXED);
    game.galaxy.systems[far].market.tech=8u;
    assert(st_map_tech_code(&game,far)==ST_MAP_TECH_MIXED);
}
/* All combinations of blank, plain border, and dynamic patterns in
 * six-tile idle batches. Verify in-place compaction and exact
 * reconstruction, including the largest legal dense index. */
static void test_dense_pack(void){
    unsigned row,code,i,j;
    static const uint8_t zero[16]={0};
    for(row=0u;row<13u;row++)for(code=0u;code<729u;code++){
        uint8_t before[96],pixels[96],used[6],original[6],n,next=228u;
        unsigned c=code,count=0u;
        for(i=0;i<6u;i++){
            unsigned kind=c%3u;c/=3u;
            original[i]=used[i]=kind!=0u;
            for(j=0;j<16u;j++)before[i*16u+j]=(uint8_t)(1u+i*17u+j);
            if(kind==0u)memcpy(before+i*16u,zero,16u);
            if(kind==1u)memcpy(before+i*16u,row==12u?st_local_pack_bottom:st_local_pack_top,16u);
        }
        memcpy(pixels,before,sizeof(pixels));
        n=st_local_pack_tiles(pixels,used,6u,(uint8_t)row,next);
        for(i=0;i<6u;i++){
            const uint8_t *actual;
            if(!original[i]){assert(used[i]==234u);actual=zero;}
            else if(used[i]==236u){assert(row==0u);actual=st_local_pack_top;}
            else if(used[i]==237u){assert(row==12u);actual=st_local_pack_bottom;}
            else{
                assert(used[i]==next+count && count<n);
                actual=pixels+16u*count++;
            }
            assert(!memcmp(actual,before+16u*i,16u));
        }
        assert(count==n && next+n<=234u);
    }
    puts("PASS: 9477 six-tile packing cases, exact decoded patterns and dense-ID bounds");
}
int main(void){
    test_dense_pack();test_pin();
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
    /* Verify the fused index for all 65,536 possible coordinate pairs. */
    {
        STSystem s={0};
        unsigned x,y;
        for(x=0u;x<256u;x++)for(y=0u;y<256u;y++){
            s.x=(uint8_t)x;s.y=(uint8_t)y;
            assert(st_map_cell(&s)==(st_map_row(&s)-ST_MAP_Y0)*ST_MAP_COLUMNS+
                                     st_map_column(&s)-ST_MAP_X0);
        }
    }
    test_voyage_preview();
    test_known_quests();
    test_navigator_name_widths();
    test_public_tech();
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
                /* Independently walk the already-verified reachable set
                 * in both directions, including complete wrap/no routes. */
                for(dest=0u;dest<ST_SYSTEMS;dest++){
                    uint8_t direction;
                    for(direction=0u;direction<2u;direction++){
                        uint8_t j=dest,n,expected=dest;
                        for(n=0u;n<ST_SYSTEMS;n++){
                            if(direction)j=(uint8_t)((j+1u)%ST_SYSTEMS);
                            else j=j?j-1u:ST_SYSTEMS-1u;
                            if(bits[j>>3]&(1u<<(j&7u))){expected=j;break;}
                        }
                        assert(st_map_next_target(&game,dest,direction)==expected);
                    }
                }
            }
        }
        game.current=initial_current;game.fuel=initial_fuel;
    }
    /* Edge-case synthetic byte coordinates exercise saturated bounding
     * boxes, zero and maximum fuel, and the original 16-bit distance sum. */
    {
        static const uint8_t edges[]={0u,1u,14u,15u,109u,149u,240u,254u,255u};
        static const uint8_t fuels[]={0u,1u,14u,18u,38u,100u,254u,255u};
        uint8_t src,x,y,t,dest;
        before=game;
        for(src=0u;src<ST_WORMHOLES;src++)game.galaxy.wormholes[src]=(uint8_t)(110u+src);
        for(dest=0u;dest<ST_SYSTEMS;dest++){
            game.galaxy.systems[dest].x=edges[dest%9u];
            game.galaxy.systems[dest].y=edges[(dest/9u)%9u];
        }
        game.current=0u;
        for(x=0u;x<9u;x++)for(y=0u;y<9u;y++)for(t=0u;t<sizeof(fuels);t++){
            uint8_t bits[ST_MAP_REACHABLE_BYTES],count,expected=0u;
            game.galaxy.systems[0].x=edges[x];game.galaxy.systems[0].y=edges[y];game.fuel=fuels[t];
            count=st_map_reachable_set(&game,bits);
            for(dest=0u;dest<ST_SYSTEMS;dest++){
                uint8_t reachable=st_map_is_reachable(&game,dest);
                assert(!!(bits[dest>>3]&(1u<<(dest&7u)))==reachable);
                expected+=reachable;
            }
            assert(count==expected);
        }
        game=before;
    }
    assert(!st_map_is_reachable(&game,game.current));
    assert(!st_map_is_reachable(&game,ST_SYSTEMS));
    old=game.current;
    game.current=game.galaxy.wormholes[0];
    game.fuel=0;
    assert(st_map_is_reachable(&game,game.galaxy.wormholes[1]));
    assert(!st_map_is_reachable(&game,game.galaxy.wormholes[0]));
    game.current=old;
    /* sqrt(212) rounds to 15 and is out of range on 14 fuel;
     * sqrt(205) rounds to 14 and is reachable. */
    game.current=0u;
    game.fuel=14u;
    for(i=0;i<ST_WORMHOLES;i++)game.galaxy.wormholes[i]=(uint8_t)(10u+i);
    game.galaxy.systems[0].x=0u;game.galaxy.systems[0].y=0u;
    game.galaxy.systems[1].x=14u;game.galaxy.systems[1].y=4u;
    game.galaxy.systems[2].x=14u;game.galaxy.systems[2].y=3u;
    assert(st_travel_distance(&game.galaxy.systems[0],&game.galaxy.systems[1])==15u);
    assert(st_travel_distance(&game.galaxy.systems[0],&game.galaxy.systems[2])==14u);
    assert(!st_map_is_reachable(&game,1u) && st_map_is_reachable(&game,2u));
    assert(st_game_travel(&game,1u)==ST_TRAVEL_TOO_FAR);
    assert(st_game_travel(&game,2u)==ST_TRADE_OK && game.fuel==0u);
    printf("PASS: all 120 planet coordinates, rounded route distances, fuel boundary and wormhole navigation\n");
    return 0;
}
