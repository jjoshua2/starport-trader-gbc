/* Existing campaign offer recipes shared by both current save codecs.
 * No ROM-memory patches or event/planet changes in the controller test.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_CAMPAIGN_AVAILABILITY_FIXTURE_H
#define ST_TEST_CAMPAIGN_AVAILABILITY_FIXTURE_H
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "crew.h"
#include "career.h"
#include "save_codec.h"
#include "map_projection.h"
#include <stdio.h>
#include <string.h>
#ifdef ST_ACHIEVEMENT_REVIEW
#include "flight_loop_fixture.h"
#endif

/* Find a real, quiet one-hop route to a generated medicine offer. The
 * emulator flies it, including the normal encounter, landing and save code. */
static int st_test_offer_route(STGame *g,int full){
    uint32_t seed;
    uint8_t world,origin;
    STGame trial;
    for(seed=1u;seed<=128u;seed++){
        if(!st_game_new(g,seed,2u))continue;
        if(full){
            g->cargo[ST_GOOD_WATER]=st_game_cargo_bays(g);
            g->cost_basis[ST_GOOD_WATER]=10UL*g->cargo[ST_GOOD_WATER];
        }
        for(world=0u;world<ST_SYSTEMS;world++){
            g->current=world;
            if(st_campaign_event(g)!=ST_EVENT_MEDICINE_PICKUP)continue;
            for(origin=0u;origin<ST_SYSTEMS;origin++){
                g->current=origin;
                if(origin==world || st_map_next_target(g,origin,1u)!=world)continue;
                trial=*g;
                st_game_mark_visited(&trial,origin);st_game_quotes(&trial);
                if(st_game_travel(&trial,world)==ST_TRADE_OK && !trial.encounter.active &&
                   trial.current==world && st_campaign_event(&trial)==ST_EVENT_MEDICINE_PICKUP &&
                   (st_campaign_accept_status(&trial,ST_EVENT_MEDICINE_PICKUP)!=ST_TRADE_OK)==full)return 1;
            }
        }
    }
    return 0;
}

/* Choose the first quiet hop to an actual pod vendor (or a low-tech
 * destination for the negative case). No live RAM or world edits. */
static int st_test_pod_route(STGame *g,const char *kind){
    STGame trial;
    uint8_t world,origin,low=(uint8_t)!strcmp(kind,"pod-low");
    uint32_t seed;
    for(seed=1u;seed<=128u;seed++){
        if(!st_game_new(g,seed,2u))continue;
        g->credits=!strcmp(kind,"pod-below")?19999UL:20000UL;
        g->services.escape_pod=(uint8_t)!strcmp(kind,"pod-ready");
        if(!strcmp(kind,"pod-last"))g->career_extension[ST_POD_TIP_BYTE]=1u;
        if(!strcmp(kind,"pod-wait"))g->career_extension[ST_POD_TIP_BYTE]=2u;
        if(!strcmp(kind,"pod-muted"))g->career_extension[ST_POD_TIP_BYTE]=ST_POD_MUTED;
        for(origin=0u;origin<ST_SYSTEMS;origin++){
            g->current=origin;
            world=st_map_next_target(g,origin,1u);
            if(world==origin || (g->galaxy.systems[world].market.tech<4u)!=low)continue;
            trial=*g;
            st_game_mark_visited(&trial,origin);st_game_quotes(&trial);
            if(st_game_travel(&trial,world)==ST_TRADE_OK && !trial.encounter.active &&
               trial.current==world && !st_campaign_event(&trial) &&
               trial.credits==g->credits)return 1;
        }
    }
    return 0;
}

static int st_test_campaign_availability_setup(STGame *g,const char *kind){
    uint8_t event,world,i,blocked;
    uint32_t seed,price;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!strncmp(kind,"loop-",5u))return st_test_loop_route(g,kind);
#endif
    if(!strncmp(kind,"pod-",4u))return st_test_pod_route(g,kind);
    if(!strcmp(kind,"flight") || !strcmp(kind,"flight-full"))
        return st_test_offer_route(g,!strcmp(kind,"flight-full"));
    if(!st_game_new(g,83837UL,2u))return 0;
    if(!strcmp(kind,"jarek") || !strcmp(kind,"jarek-no-berth") || !strcmp(kind,"jarek-passenger")){
        /* Same generated Montor offer and hull purchase as --campaign-jarek. */
        g->current=g->campaign_extra.jarek_location;
        if(g->current>=ST_SYSTEMS)return 0;
        g->credits=200000UL;g->galaxy.systems[g->current].market.tech=7u;
        st_game_quotes(g);
        if(strcmp(kind,"jarek-no-berth") && st_game_purchase_ship(g,4u)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"jarek-passenger")){
            g->wild.status=1u;g->wild.location=ST_EVENT_NO_LOCATION;
            if(st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
        }
        event=ST_EVENT_JAREK_PICKUP;
    }else if(!strcmp(kind,"wild") || !strcmp(kind,"wild-unarmed") ||
             !strcmp(kind,"wild-reactor") || !strcmp(kind,"wild-no-berth")){
        if(!st_game_new_commander(g,83837UL,2u,2u,3u,8u,7u))return 0;
        g->current=g->wild.location;
        if(g->current>=ST_SYSTEMS)return 0;
        g->credits=200000UL;g->galaxy.systems[g->current].market.tech=7u;
        st_game_quotes(g);
        if(st_game_purchase_ship(g,4u)!=ST_TRADE_OK)return 0;
        if(strcmp(kind,"wild-unarmed") && st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
        st_game_set_police_score(g,-6);
        if(!strcmp(kind,"wild-reactor")){
            g->cargo_quests.reactor=1u;
            g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        }
        if(!strcmp(kind,"wild-no-berth")){
            g->campaign_extra.jarek=1u;g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
        }
        event=ST_EVENT_WILD_PICKUP;
    }else if(!strcmp(kind,"medicine-offer") || !strcmp(kind,"medicine-no-space")){
        /* Preserve the ordinary fixture's first naturally generated offer. */
        for(seed=1u;seed<=128u;seed++){
            if(!st_game_new(g,seed,2u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                g->current=world;
                if(st_campaign_event(g)==ST_EVENT_MEDICINE_PICKUP)break;
            }
            if(world<ST_SYSTEMS)break;
        }
        if(seed>128u)return 0;
        if(!strcmp(kind,"medicine-no-space")){
            g->cargo[ST_GOOD_WATER]=st_game_cargo_bays(g);
            g->cost_basis[ST_GOOD_WATER]=10UL*g->cargo[ST_GOOD_WATER];
        }
        event=ST_EVENT_MEDICINE_PICKUP;
    }else if(!strcmp(kind,"morgan-laser") || !strcmp(kind,"morgan-laser-no-slot")){
        g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        g->cargo_quests.reactor=5u;g->current=ST_REACTOR_NIX;g->weapon[0]=-1;
        st_game_quotes(g);
        if(st_campaign_event(g)!=ST_EVENT_REACTOR_DELIVER || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"morgan-laser-no-slot"))
            for(i=0u;i<st_shiptypes[g->ship_type].weapon_slots;i++)g->weapon[i]=0;
        event=ST_EVENT_MORGAN_LASER;
    }else if(!strncmp(kind,"moon",4u) || !strncmp(kind,"skill-",6u) ||
             !strncmp(kind,"record-",7u) || !strncmp(kind,"sealed-cargo",12u) ||
             !strncmp(kind,"tribbles",8u)){
        if(!strncmp(kind,"moon",4u)){event=ST_EVENT_MOON_SALE;price=500000UL;}
        else if(!strncmp(kind,"skill-",6u)){event=ST_EVENT_SKILL;price=3000UL;}
        else if(!strncmp(kind,"record-",7u)){event=ST_EVENT_ERASE_RECORD;price=5000UL;}
        else if(!strncmp(kind,"sealed-cargo",12u)){event=ST_EVENT_CARGO;price=1000UL;}
        else{event=ST_EVENT_TRIBBLE_BUY;price=1000UL;}
        /* Same naturally generated offers as the ordinary campaign fixtures,
         * with exact cash boundaries so a real equipment sale can unblock. */
        for(seed=1u;seed<=128u;seed++){
            if(!st_game_new(g,seed,2u))continue;
            g->credits=price-(strstr(kind,"-poor")?1u:0u);
            if(event==ST_EVENT_ERASE_RECORD)st_game_set_police_score(g,-6);
            for(world=0u;world<ST_SYSTEMS;world++){
                g->current=world;
                if(st_campaign_event(g)==event)break;
            }
            if(world<ST_SYSTEMS)break;
        }
        if(seed>128u)return 0;
        if(!strcmp(kind,"moon-reserved")){
            g->services.escape_pod=1u;g->services.insurance=1u;
            g->preferences|=ST_PREF_RESERVE;
            if(!st_game_next_service_cost(g))return 0;
        }
    }else if(!strcmp(kind,"reactor") || !strcmp(kind,"reactor-no-space")){
        for(seed=1u;seed<=128u;seed++)
            if(st_game_new(g,seed,2u) && g->cargo_quests.locations[ST_REACTOR_OFFER]<ST_SYSTEMS)break;
        if(seed>128u)return 0;
        g->current=g->cargo_quests.locations[ST_REACTOR_OFFER];
        g->police_score=-6;g->reputation=40u;
        if(!strcmp(kind,"reactor-no-space")){
            g->cargo[ST_GOOD_WATER]=1u;g->cost_basis[ST_GOOD_WATER]=10UL;
        }
        event=ST_EVENT_REACTOR_PICKUP;
    }else if(!strcmp(kind,"compactor") || !strcmp(kind,"compactor-no-slot")){
        for(seed=1u;seed<=128u;seed++)
            if(st_game_new(g,seed,2u) && g->campaign_extra.invasion_location<ST_SYSTEMS)break;
        if(seed>128u)return 0;
        g->current=g->campaign_extra.invasion_location;st_game_quotes(g);
        if(st_campaign_event(g)!=ST_EVENT_INVASION_WARNING || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        for(i=0u;i<6u;i++)st_campaign_advance(g);
        g->current=ST_EVENT_GEMULON;st_game_quotes(g);
        if(st_campaign_event(g)!=ST_EVENT_INVASION_RESCUED || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"compactor-no-slot"))
            for(i=0u;i<st_shiptypes[g->ship_type].gadget_slots;i++)g->gadget[i]=ST_GADGET_EXTRA_BAYS;
        g->fuel=3u;event=ST_EVENT_COMPACTOR;
    }else if(!strcmp(kind,"lightning-shield") || !strcmp(kind,"lightning-shield-no-slot")){
        STGame trial;
        if(!st_game_new_commander(g,83837UL,0u,4u,10u,3u,3u))return 0;
        g->current=ST_BOSS_ZALKON;g->dragonfly_offer=ST_EVENT_NO_LOCATION;g->dragonfly_status=4u;
        g->ship_type=2u;g->fuel=17u;g->weapon[0]=2;st_game_quotes(g);
        g->encounter.ticks_left=1u;
        if(!st_game_encounter_next(g))return 0;
        g->encounter.session.opponent.ship.hull=1u;
        for(i=0u;i<ST_SLOTS;i++)g->encounter.session.opponent.ship.shield_strength[i]=0u;
        for(seed=1u;seed<=256u;seed++){
            g->galaxy.rng_state=seed;trial=*g;
            if(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_WON)break;
        }
        if(seed>256u)return 0;
        *g=trial;
        if(st_campaign_event(g)!=ST_EVENT_DRAGONFLY_REWARD || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"lightning-shield-no-slot"))
            for(i=0u;i<st_shiptypes[g->ship_type].shield_slots;i++){
                g->shield[i]=0;g->shield_strength[i]=st_shields[0].power;
            }
        event=ST_EVENT_LIGHTNING_SHIELD;
    }else return 0;
    st_game_mark_visited(g,g->current);st_game_quotes(g);
    blocked=(uint8_t)(strstr(kind,"no-berth") || strstr(kind,"passenger") ||
        strstr(kind,"unarmed") || !strcmp(kind,"wild-reactor") || strstr(kind,"no-space") ||
        strstr(kind,"no-slot") || strstr(kind,"-poor") || strstr(kind,"-reserved"));
    if(st_campaign_event(g)!=event)return 0;
    {
        STGame trial=*g;
        uint8_t status=st_campaign_accept(&trial);
        if(st_campaign_accept_status(g,event)!=status)return 0;
        if((status!=ST_TRADE_OK)!=blocked || (blocked && memcmp(g,&trial,sizeof(*g))))return 0;
    }
    return 1;
}

static int st_test_campaign_availability_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--campaign-available-",21u))return -1;
    kind=argv[1]+21u;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!strcmp(kind,"loop-info")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        printf("%u %lu %u %u %u %u %u %u %u %d %u %u\n", (unsigned)g.current,
            (unsigned long)g.credits,(unsigned)g.cargo[0],(unsigned)g.cargo[2],
            (unsigned)g.preferences,(unsigned)g.combat_options,(unsigned)g.career_extension[ST_LOOP_OPTIONS],
            (unsigned)g.career_extension[ST_QUEST_PIN_BYTE],(unsigned)g.campaign.medicine,(int)g.weapon[0],
            (unsigned)g.fuel,(unsigned)g.days);
        return 0;
    }
#endif
    if(!strcmp(kind,"game") || !strcmp(kind,"settled")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        if(!strcmp(kind,"settled")){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            /* A real cargo sale can earn a trade/profit notice. Hub
             * acknowledges earned flags through the existing codec. */
            if(!st_save_load_scores_slots(&scores,ram) || !st_save_load_achievements(&achievement,ram))return 1;
            if(memcmp(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES)){
                memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
                if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
            }
#endif
            return fwrite(ram,1,sizeof(ram),stdout)==sizeof(ram)?0:1;
        }
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strcmp(kind,"accept") || !strcmp(kind,"sell-laser") ||
       !strcmp(kind,"sell-shield") || !strcmp(kind,"sell-gadget") || !strcmp(kind,"sell-water")){
        uint8_t status;
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state")){
            restored=g;status=st_campaign_accept(&restored);
            printf("{\"game_bytes\":%u,\"world\":\"%s\",\"event\":%u,\"status\":%u,\"credits\":%lu,"
                   "\"hold\":%u,\"bays\":%u,\"berths\":%u,\"capacity\":%u,\"jarek\":%u,"
                   "\"wild\":%u,\"medicine\":%u,\"reactor\":%u,\"weapon\":%d,\"rng\":%lu,"
                   "\"spendable\":%lu,\"shield\":%d,\"gadget\":%d,\"police\":%d,\"moon\":%u}\n",
                (unsigned)sizeof(g),st_system_names[g.current],(unsigned)st_campaign_event(&g),
                (unsigned)status,(unsigned long)g.credits,(unsigned)st_game_hold(&g),
                (unsigned)st_game_cargo_bays(&g),(unsigned)st_crew_occupied_berths(&g),
                (unsigned)st_crew_capacity(g.ship_type),(unsigned)g.campaign_extra.jarek,
                (unsigned)g.wild.status,(unsigned)g.campaign.medicine,
                (unsigned)g.cargo_quests.reactor,(int)g.weapon[0],(unsigned long)g.galaxy.rng_state,
                (unsigned long)st_game_spendable(&g),(int)g.shield[0],(int)g.gadget[0],
                (int)g.police_score,(unsigned)g.campaign.moon_bought);
            return 0;
        }
        if(!strcmp(kind,"accept")){
#ifdef ST_ACHIEVEMENT_REVIEW
            uint8_t event=st_campaign_event(&g);
#endif
            status=st_campaign_accept(&g);
#ifdef ST_ACHIEVEMENT_REVIEW
            /* Independent expectations for the disclosed goals in these fixtures. */
            if(status==ST_TRADE_OK)switch(event){
            case ST_EVENT_JAREK_PICKUP:g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_JAREK;break;
            case ST_EVENT_MEDICINE_PICKUP:g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_MEDICINE;break;
            case ST_EVENT_WILD_PICKUP:g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_WILD;break;
            case ST_EVENT_MOON_SALE:g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_MOON;break;
            case ST_EVENT_REACTOR_PICKUP:g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_REACTOR;break;
            }
#endif
        }
        else if(!strcmp(kind,"sell-water"))status=st_game_sell(&g,ST_GOOD_WATER,1u);
        else status=st_game_sell_equipment(&g,!strcmp(kind,"sell-shield")?ST_EQUIP_SHIELD:
            !strcmp(kind,"sell-gadget")?ST_EQUIP_GADGET:ST_EQUIP_WEAPON,0u);
        if(status!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_campaign_availability_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"CAMPAIGN TEST"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        /* Lightning follows a real boss victory. Capture the starting
         * budget from the same fresh commander, before that fight; the
         * production start hook deliberately rejects post-kill games. */
        if(g.kills){
            if(!st_game_new_commander(&restored,83837UL,g.difficulty,g.commander_pilot,
                g.commander_fighter,g.commander_trader,g.commander_engineer) ||
               !st_ach_capture_start(&achievement,&restored,20u))return 1;
        }else if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        if(!bank)st_ach_ship(&achievement,g.ship_type);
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
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
