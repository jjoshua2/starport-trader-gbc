/* Current-codec average-price browsing fixtures and read-only expectations.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_AVERAGE_PRICES_FIXTURE_H
#define ST_TEST_AVERAGE_PRICES_FIXTURE_H
#include "initial_save_fixture.h"
#include "experiment.h"
#include "map_projection.h"
#include "trade_screen.h"

static int st_test_average_state(const STGame *g){
    uint8_t world,good;
    printf("{\"game_bytes\":%u,\"preferences_offset\":%u,\"current\":%u,\"fuel\":%u,\"capacity\":%u,"
           "\"preferences\":%u,\"experiment\":%u,\"wild\":%u,\"free_bays\":%u,\"worlds\":[",
        (unsigned)sizeof(*g),(unsigned)offsetof(STGame,preferences),(unsigned)g->current,
        (unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g),(unsigned)g->preferences,
        (unsigned)g->experiment_status,(unsigned)g->wild.status,
        (unsigned)(st_game_cargo_bays(g)-st_game_hold(g)));
    for(world=0u;world<ST_SYSTEMS;world++){
        const STSystem *s=&g->galaxy.systems[world];
        printf("%s{\"id\":%u,\"name\":\"%s\",\"reachable\":%u,\"wormhole\":%u,"
               "\"distance\":%u,\"visited\":%u,\"resource\":%u,\"prices\":[",
            world?",":"",(unsigned)world,st_system_names[world],(unsigned)st_map_is_reachable(g,world),
            (unsigned)st_is_wormhole_route(&g->galaxy,g->current,world),
            (unsigned)st_travel_distance(&g->galaxy.systems[g->current],s),
            (unsigned)st_game_visited(g,world),(unsigned)s->market.resource);
        for(good=0u;good<ST_GOODS;good++)printf("%s%u",good?",":"",(unsigned)st_game_average_price(g,world,good));
        printf("]}");
    }
    printf("],\"goods\":[");
    for(good=0u;good<ST_GOODS;good++)
        printf("%s{\"name\":\"%s\",\"buy\":%u,\"stock\":%u}",good?",":"",
            good==ST_GOOD_CRYSTALS?"Crystals":st_goods[good].name,
            (unsigned)st_game_port_buy_price(g,good),(unsigned)g->galaxy.systems[g->current].stock[good]);
    puts("]}");return 0;
}

static int st_test_average_wild(STGame *g){
    uint8_t world;
    if(g->wild.location>=ST_SYSTEMS)return 0;
    /* Buy the real passenger berth and beam laser at a generated high-tech
     * port, accept Wild at his generated offer, then sell that laser. */
    for(world=0u;world<ST_SYSTEMS;world++)if(g->galaxy.systems[world].market.tech==7u)break;
    if(world>=ST_SYSTEMS)return 0;
    g->current=world;g->credits=200000UL;st_game_quotes(g);
    if(st_game_purchase_ship(g,4u)!=ST_TRADE_OK ||
       st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
    g->current=g->wild.location;st_game_quotes(g);st_game_set_police_score(g,-6);
    if(st_campaign_event(g)!=ST_EVENT_WILD_PICKUP || st_campaign_accept(g)!=ST_TRADE_OK ||
       st_game_sell_equipment(g,ST_EQUIP_WEAPON,0u)!=ST_TRADE_OK || st_campaign_wild_armed(g))return 0;
    return 1;
}

static int st_test_average_route(STGame *g){
    uint32_t seed;
    uint8_t home;
    /* Reuse the generated local-trade-chart search and preserve the
     * resulting geometry, resources, technology and market quotes. */
    for(seed=1u;seed<2000u;seed++){
        if(!st_game_new(g,seed,2u))return 0;
        for(home=0u;home<ST_SYSTEMS;home++){
            const STSystem *s=&g->galaxy.systems[home],*d=&g->galaxy.systems[ST_EX_DALED];
            g->current=home;
            if(st_map_is_reachable(g,ST_EVENT_UTOPIA) && st_map_is_reachable(g,ST_EVENT_JAPORI) &&
               home!=ST_EX_DALED && !st_map_is_reachable(g,ST_EX_DALED) &&
               (st_map_column(s)!=st_map_column(d) || st_map_row(s)!=st_map_row(d)))return 1;
        }
    }
    return 0;
}

static int st_test_average_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame g,restored;
    STHighScores scores;
    uint8_t bank,world,n;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0};
#endif
    if(argc!=2 || strncmp(argv[1],"--average-browse-",17u))return -1;
    kind=argv[1]+17u;
    if(!strcmp(kind,"state") || !strcmp(kind,"game") || !strcmp(kind,"buy-water")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        if(!strcmp(kind,"state"))return st_test_average_state(&g);
        if(!strcmp(kind,"buy-water") && st_game_buy(&g,ST_GOOD_WATER,1u)!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(strcmp(kind,"route") && strcmp(kind,"fuel") && strcmp(kind,"wormhole") &&
       strcmp(kind,"singularity") && strcmp(kind,"wild"))return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(!bank && (!strcmp(kind,"wild") || !strcmp(kind,"wormhole"))){
            if(!st_game_new_commander(&g,83837UL,2u,2u,3u,8u,7u))return 1;
        }else if(!bank && (!strcmp(kind,"route") || !strcmp(kind,"fuel"))){
            if(!st_test_average_route(&g))return 1;
        }else if(!st_game_new(&g,1UL+bank,2u))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
#endif
        if(!bank){
            if(!strcmp(kind,"wild") || !strcmp(kind,"wormhole")){
                if(!st_test_average_wild(&g))return 1;
                if(!strcmp(kind,"wormhole")){g.current=g.galaxy.wormholes[0];g.fuel=0u;}
            }else if(!strcmp(kind,"singularity")){
                /* Complete the actual accepted experiment at Daled. The
                 * browsing test does not consume the earned singularity. */
                if(g.experiment_offer>=ST_SYSTEMS)return 1;
                g.current=g.experiment_offer;
                if(st_campaign_event(&g)!=ST_EVENT_EXPERIMENT_OFFER || st_campaign_accept(&g)!=ST_TRADE_OK)return 1;
                g.current=ST_EX_DALED;
                if(st_campaign_event(&g)!=ST_EVENT_EXPERIMENT_STOP || st_campaign_accept(&g)!=ST_TRADE_OK ||
                   g.experiment_status!=ST_EX_READY)return 1;
                g.fuel=0u;
            }else{
                if(!strcmp(kind,"fuel"))g.fuel=8u;
                st_game_mark_visited(&g,27u); /* Exo: disclosed resource. */
                st_game_mark_visited(&g,ST_EVENT_UTOPIA);
            }
            st_game_mark_visited(&g,g.current);st_game_quotes(&g);
            n=0u;for(world=0u;world<ST_SYSTEMS;world++)n+=st_map_is_reachable(&g,world);
            if((!strcmp(kind,"route") && (n!=4u || st_map_next_target(&g,g.current,1u)!=27u ||
                st_map_next_target(&g,27u,1u)!=ST_EVENT_JAPORI ||
                st_map_next_target(&g,ST_EVENT_JAPORI,1u)!=ST_EVENT_UTOPIA)) ||
               (!strcmp(kind,"fuel") && (n!=1u || g.fuel>=st_game_fuel_tanks(&g))) ||
               (!strcmp(kind,"wormhole") && (n!=1u || !st_map_is_reachable(&g,g.galaxy.wormholes[1]))) ||
               (!strcmp(kind,"wild") && n<2u))return 1;
        }
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"PRICE BROWSER"))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!bank && (!strcmp(kind,"wild") || !strcmp(kind,"wormhole")))st_ach_ship(&achievement,g.ship_type);
        st_ach_observe(&achievement,&g);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
        if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
#else
        if(!st_save_store_profile_slots(ram,&g,&scores))return 1;
#endif
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
