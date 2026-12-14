/* Compare every emitted story and first exhausted index on generated
 * galaxies, including directed wormholes, base-tank ranges and local events.
 * Reference keeps the original per-world route and distance queries. */
#include "news.h"
#define ST_NEWS_SCAN_REFERENCE
#define ST_NEWS_PAIR_REFERENCE
#define st_news_story st_news_story_reference
#define st_news_note_local st_news_note_local_reference
#define st_news_buy st_news_buy_reference
#define st_news_buy_status st_news_buy_status_reference
#include "../src/news.c"
#undef st_news_story
#undef ST_NEWS_PAIR_REFERENCE
#undef st_news_note_local
#undef st_news_buy
#undef st_news_buy_status
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void){
    static STGame game,before;
    uint32_t seed,states=0u,stories=0u;
    uint8_t world,variant;
    for(seed=1u;seed<=24u;seed++){
        assert(st_game_new(&game,seed,(uint8_t)(seed%ST_DIFFICULTIES)));
        for(world=0u;world<ST_SYSTEMS;world++){
            game.current=world;
            for(variant=0u;variant<3u;variant++){
                STNewsStory a,b;
                unsigned index;
                game.ship_type=(uint8_t)((seed+world+variant)%ST_BUYABLE_SHIPS);
                game.fuel=variant==0u?0u:st_shiptypes[game.ship_type].fuel_tanks;
                game.days=variant==0u?0u:variant==1u?(uint16_t)(seed*123u+world):65535u;
                game.police_score=variant==0u?0:variant==1u?-30:75;
                game.port_news=variant==2u?ST_PORT_NEWS_BIT(ST_PORT_LITTER)|ST_PORT_NEWS_BIT(ST_PORT_GEMULON_RESCUED):0u;
                before=game;
                for(index=0u;index<255u;index++){
                    uint8_t aa=st_news_story(&game,(uint8_t)index,&a);
                    uint8_t bb=st_news_story_reference(&game,(uint8_t)index,&b);
                    STNewsStory pair[4],following;
                    uint8_t count;
                    memset(pair,0xa5,sizeof(pair));
                    count=st_news_story_pair(&game,(uint8_t)index,pair+1);
                    assert(pair[0].world==0xa5u && pair[0].kind==0xa5u && pair[0].prefix==0xa5u);
                    assert(pair[3].world==0xa5u && pair[3].kind==0xa5u && pair[3].prefix==0xa5u);
                    if(count<2u)assert(pair[2].world==0xa5u && pair[2].kind==0xa5u && pair[2].prefix==0xa5u);
                    if(!count)assert(pair[1].world==0xa5u && pair[1].kind==0xa5u && pair[1].prefix==0xa5u);
                    assert(aa==bb);
                    assert(count<=2u);
                    assert((count!=0u)==(bb!=0u));
                    if(!aa)break;
                    assert(pair[1].world==b.world && pair[1].kind==b.kind &&
                           pair[1].prefix==b.prefix);
                    assert((count==2u)==(st_news_story_reference(&game,
                           (uint8_t)(index+1u),&following)!=0u));
                    if(count==2u)assert(pair[2].world==following.world &&
                        pair[2].kind==following.kind && pair[2].prefix==following.prefix);
                    assert(a.world==b.world && a.kind==b.kind && a.prefix==b.prefix);
                    ++stories;
                }
                assert(index<255u);
                assert(!memcmp(&game,&before,sizeof(game)));
                ++states;
            }
        }
    }
    printf("PASS: regional news scan and consecutive story pairs exact across %lu generated-world contexts and %lu stories; unchanged state and RNG\n",(unsigned long)states,(unsigned long)stories);
    return 0;
}
