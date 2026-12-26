/* Public destination review fixtures using generated worlds and the current
 * production save codec. Native tests read, never patch, live game memory.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_VOYAGE_RISK_FIXTURE_H
#define ST_TEST_VOYAGE_RISK_FIXTURE_H
#include "departure_guidance_fixture.h"
#include "departure_guidance.h"
#include "scenario_rules.h"
#include "experiment.h"
#include <stdlib.h>

enum { ST_VOYAGE_DEBT=1, ST_VOYAGE_INTEREST=2, ST_VOYAGE_REACTOR=4,
       ST_VOYAGE_WILD=8, ST_VOYAGE_JUMP=16, ST_VOYAGE_FEES=32 };
typedef struct {
    const char *name;
    uint8_t government,blasters,crystals,scenario,edge;
} STTestVoyageRisk;
static const STTestVoyageRisk st_test_voyage_cases[]={
    {"low",10u,0u,0u,0u,0u},
    {"pod-cost",10u,0u,0u,0u,0u},
    {"pod-below",10u,0u,0u,0u,0u},
    {"pod-ready",10u,0u,0u,0u,0u},
    {"high",0u,0u,0u,0u,0u},
    {"wide",2u,0u,0u,0u,0u},
    {"blasters",12u,1u,0u,0u,0u},
    {"crystals",10u,0u,1u,0u,0u},
    {"allowed",6u,1u,1u,0u,0u},
    {"not-aboard",12u,0u,1u,0u,0u},
    {"empty-bans",5u,0u,0u,0u,0u},
    {"one-ban",10u,1u,1u,0u,0u},
    {"both",5u,1u,1u,0u,0u},
    {"debt",5u,1u,1u,0u,ST_VOYAGE_DEBT},
    {"interest",5u,1u,1u,0u,ST_VOYAGE_INTEREST},
    {"fees",255u,1u,1u,0u,ST_VOYAGE_FEES},
    {"reactor",5u,1u,1u,0u,ST_VOYAGE_REACTOR},
    {"reactor-wild",5u,1u,1u,0u,ST_VOYAGE_REACTOR|ST_VOYAGE_WILD},
    {"jump",5u,1u,1u,0u,ST_VOYAGE_JUMP},
    {"warzone",0u,0u,0u,ST_RULE_WARZONE,0u},
    {"warzone-bans",5u,1u,1u,ST_RULE_WARZONE,0u},
    {"police",2u,1u,1u,ST_RULE_POLICE,0u},
    {"police-absent",0u,0u,0u,ST_RULE_POLICE,0u}
};

static int st_test_voyage_setup(STGame *g,const STTestVoyageRisk *c,uint32_t *start_seed){
    uint32_t seed;
    uint8_t target,home;
    if(c->edge&ST_VOYAGE_FEES){
        if(!st_test_departure_setup(g,"fees"))return 0;
    }else for(seed=1u;seed<=1024u;seed++){
#ifdef ST_ACHIEVEMENT_REVIEW
        STAchievementState prior={0};
        if(c->scenario && st_ach_discovery_offer(&prior,1u,seed)!=c->scenario)continue;
        if(!st_game_new_commander_scenario(g,seed,c->scenario?3u:2u,5u,5u,5u,5u,20u,c->scenario))return 0;
#else
        if(c->scenario || !st_game_new(g,seed,2u))return 0;
#endif
        if(c->edge&ST_VOYAGE_WILD){
            /* Accept Wild with a real berth and beam laser, then sell the
             * qualifying laser. No invalid over-capacity passenger state. */
            for(home=0u;home<ST_SYSTEMS;home++)if(g->galaxy.systems[home].market.tech==7u)break;
            if(home==ST_SYSTEMS)continue;
            g->current=home;g->credits=200000UL;st_game_quotes(g);
            if(st_game_purchase_ship(g,4u)!=ST_TRADE_OK ||
               st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
            g->current=g->wild.location;st_game_set_police_score(g,-6);
            if(g->current>=ST_SYSTEMS || st_campaign_accept(g)!=ST_TRADE_OK ||
               st_game_sell_equipment(g,ST_EQUIP_WEAPON,0u)!=ST_TRADE_OK)return 0;
        }
        /* Keep the real galaxy, including original coordinates, tech,
         * government and wormhole endpoints. Find an ordinary range edge
         * with the desired public government; no route recommendation is
         * supplied to or used by the cartridge. */
        for(target=0u;target<ST_SYSTEMS;target++){
            if(g->galaxy.systems[target].market.politics!=c->government || st_game_visited(g,target) ||
               ((c->edge&ST_VOYAGE_REACTOR) && target!=ST_REACTOR_NIX))continue;
            for(home=0u;home<ST_SYSTEMS;home++){
                if(home==target)continue;
                g->current=home;
                if(st_map_is_reachable(g,target) && !st_is_wormhole_route(&g->galaxy,home,target))break;
            }
            if(home<ST_SYSTEMS)break;
        }
        if(target==ST_SYSTEMS)continue;
        *start_seed=seed;
        g->credits=(c->edge&ST_VOYAGE_INTEREST)?100u:20000u;
        /* Same journey as low (20,000 without a pod), varying only cash or coverage. */
        if(!strcmp(c->name,"pod-cost"))g->credits=2000u;
        if(!strcmp(c->name,"pod-below"))g->credits=19999u;
        if(!strcmp(c->name,"pod-ready"))g->services.escape_pod=1u;
        g->debt=(c->edge&ST_VOYAGE_DEBT)?100001UL:(c->edge&ST_VOYAGE_INTEREST)?100000UL:0u;
        if(c->edge&ST_VOYAGE_REACTOR){
            g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            g->cargo_quests.reactor=ST_REACTOR_MELTDOWN;
        }
        if(c->edge&ST_VOYAGE_JUMP){
            g->experiment_offer=ST_EVENT_NO_LOCATION;g->experiment_status=ST_EX_READY;
        }
        break;
    }
    if(!(c->edge&ST_VOYAGE_FEES) && seed>1024u)return 0;
    /* These are valid saved cargo/deadline boundaries. No quote, forecast,
     * encounter result or RNG value is inserted into the native display. */
    g->cargo[ST_GOOD_WATER]=1u;
    g->cargo[ST_GOOD_BLASTERS]=c->blasters;
    g->cargo[ST_GOOD_CRYSTALS]=c->crystals;
    g->cost_basis[ST_GOOD_BLASTERS]=c->blasters?1250u:0u;
    g->cost_basis[ST_GOOD_CRYSTALS]=c->crystals?3500u:0u;
    st_game_mark_visited(g,g->current);st_game_quotes(g);
    return 1;
}

static int st_test_voyage_state(const STGame *g){
    uint8_t i,j,worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds);
    uint8_t scenario=0u,jump=(uint8_t)(g->experiment_status==ST_EX_READY);
#ifdef ST_ACHIEVEMENT_REVIEW
    scenario=g->galaxy.scenario;
#endif
    printf("{\"bytes\":%u,\"current\":%u,\"origin\":\"%s\",\"credits\":%lu,\"debt\":%lu,"
           "\"fuel\":%u,\"capacity\":%u,\"services\":%lu,\"pod\":%u,\"fuel_price\":%u,\"scenario\":%u,"
           "\"reactor\":%u,\"wild\":%u,\"jump\":%u,\"cargo\":[%u,%u],\"worlds\":[",
        (unsigned)sizeof(*g),(unsigned)g->current,st_system_names[g->current],
        (unsigned long)g->credits,(unsigned long)g->debt,(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g),
        (unsigned long)st_game_next_service_cost(g),(unsigned)g->services.escape_pod,(unsigned)st_game_fuel_cost(g),(unsigned)scenario,
        (unsigned)g->cargo_quests.reactor,(unsigned)g->wild.status,(unsigned)jump,
        (unsigned)g->cargo[ST_GOOD_BLASTERS],(unsigned)g->cargo[ST_GOOD_CRYSTALS]);
    for(i=0u;i<ST_SYSTEMS;i++){
        const STWorldMarket *w=&g->galaxy.systems[i].market;
        const STPolitics *p=&st_politics[w->politics];
        STVoyagePreview v;uint8_t known=0u;
        char hint[ST_GUIDANCE_COLUMNS+1u]={0};
        st_map_voyage_preview(g,i,jump,&v);
        if(v.status!=ST_TRADE_OK)st_departure_voyage_hint(g,v.status,v.required_cash,hint);
        for(j=0u;j<n;j++)if(worlds[j]==i)known=1u;
        printf("%s{\"id\":%u,\"name\":\"%s\",\"tech\":%u,\"government\":%u,\"government_name\":\"%s\","
               "\"police\":%u,\"pirates\":%u,\"blasters_ok\":%u,\"crystals_ok\":%u,\"known\":%u,"
               "\"visited\":%u,\"reachable\":%u,\"wormhole\":%u,\"distance\":%u,\"status\":%u,"
               "\"required_cash\":%lu,\"cash_paid\":%lu,\"interest\":%lu,\"debt_added\":%lu,\"hint\":\"%s\"}",
            i?",":"",(unsigned)i,st_system_names[i],(unsigned)w->tech,(unsigned)w->politics,p->name,
            (unsigned)p->police,(unsigned)p->pirates,(unsigned)p->blasters_ok,(unsigned)p->crystals_ok,
            (unsigned)known,(unsigned)st_game_visited(g,i),(unsigned)st_map_is_reachable(g,i),
            (unsigned)st_is_wormhole_route(&g->galaxy,g->current,i),
            (unsigned)st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]),
            (unsigned)v.status,(unsigned long)v.required_cash,(unsigned long)v.cash_paid,
            (unsigned long)v.interest,(unsigned long)v.debt_added,hint);
    }
    puts("]}");return 0;
}

static int st_test_voyage_risk_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
    const STTestVoyageRisk *c=0;
    uint32_t seed=0u;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0},decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--voyage-risk-",14u))return -1;
    kind=argv[1]+14u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"reminder")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        printf("%u %lu %u\n",(unsigned)g.career_extension[ST_POD_TIP_BYTE],
               (unsigned long)g.credits,(unsigned)g.services.escape_pod);
        return 0;
    }
    if(!strcmp(kind,"state") || !strncmp(kind,"travel-",7u)){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state"))return st_test_voyage_state(&g);
        i=(uint8_t)strtoul(kind+7u,0,10);
        if(i>=ST_SYSTEMS || (g.experiment_status==ST_EX_READY?st_game_singularity(&g,i):st_game_travel(&g,i))!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(i=0u;i<sizeof(st_test_voyage_cases)/sizeof(st_test_voyage_cases[0]);i++)
        if(!strcmp(kind,st_test_voyage_cases[i].name)){c=&st_test_voyage_cases[i];break;}
    if(!c)return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_voyage_setup(&g,c,&seed))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"VOYAGE REVIEW"))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!bank && c->scenario){
            STGame prior;STProfileProgress progress;
            /* Earn the real prerequisite ending, then accept the actual
             * Hard+ discovery offer for this seed. No patched NG+ flags. */
            if(!st_game_new(&prior,83837UL,2u) || !st_ach_capture_start(&achievement,&prior,20u) ||
               !st_save_store_achievement_slots(ram,&prior,&scores,&achievement) ||
               !st_test_terminal_moon(&prior) || !st_career_finish(&prior,&scores,ST_CAREER_CHARTERED))return 1;
            st_ach_observe(&achievement,&prior);
            if(!st_save_store_achievement_slots(ram,&prior,&scores,&achievement) ||
               !st_save_load_progress_slots(&progress,ram) ||
               !st_ach_prepare_career(&achievement,&achievement,progress.moon_victories,
                   2u,c->scenario,g.difficulty,20u,seed))return 1;
        }
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        st_ach_observe(&achievement,&g);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
#endif
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&g,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
