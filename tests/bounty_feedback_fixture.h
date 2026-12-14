/* Real-codec bounty contacts. Outcomes are selected by executing the engine,
 * never by editing the running cartridge or forcing a combat result.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_BOUNTY_FEEDBACK_FIXTURE_H
#define ST_TEST_BOUNTY_FEEDBACK_FIXTURE_H
#include "initial_save_fixture.h"
#include "boss_quests.h"
#include <stdlib.h>

static int st_test_bounty_setup(STGame *g,const char *name){
    STEncounterSession *s;
    STGame trial;
    uint32_t seed;
    uint8_t automatic=(uint8_t)!strncmp(name,"auto-",5u),kind=ST_ENC_PIRATE;
    uint8_t next=(uint8_t)(strstr(name,"next")!=0),arrival=(uint8_t)(strstr(name,"arrival")!=0);
    uint8_t service=(uint8_t)(strstr(name,"service")!=0),wreck=(uint8_t)(strstr(name,"wreck")!=0);
    uint8_t other=(uint8_t)(strstr(name,"other-")!=0),i;
    if(!wreck && !next && !arrival && !service && !other)return 0;
    if(strstr(name,"other-trader"))kind=ST_ENC_TRADER;
    else if(strstr(name,"other-police"))kind=ST_ENC_POLICE;
    else if(strstr(name,"other-mantis"))kind=ST_ENC_MANTIS;
    else if(strstr(name,"other-monster"))kind=ST_ENC_MONSTER;
    else if(strstr(name,"other-dragonfly"))kind=ST_ENC_DRAGONFLY;
    else if(strstr(name,"other-scarab"))kind=ST_ENC_SCARAB;
    else if(other)return 0;
    if(!st_game_new(g,83837UL,2u))return 0;
    g->preferences=ST_PREF_CONTINUOUS;
    if(strstr(name,"fast-"))g->preferences|=ST_PREF_SPEED_FAST;
    if(strstr(name,"slow-"))g->preferences|=ST_PREF_SPEED_SLOW;
    if(service){g->preferences|=ST_PREF_AUTO_FUEL;g->fuel=0u;}
    g->credits=1000u;
    if(strstr(name,"partial-"))g->credits=ST_MAX_CREDITS-7u;
    if(strstr(name,"zero-"))g->credits=ST_MAX_CREDITS;
    g->police_score=strstr(name,"ineligible-")?-6:strstr(name,"boundary-")?-5:0;
    /* A generated reachable destination, with an ordinary legal market.
     * Travel has already charged departure fees before a live contact. */
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g->current &&
        st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i])<=st_game_fuel_tanks(g)){
        g->current=i;break;
    }
    if(i==ST_SYSTEMS)return 0;
    if(kind==ST_ENC_MONSTER){
        g->current=ST_BOSS_ACAMAR;g->monster_offer=ST_EVENT_NO_LOCATION;
        g->monster_status=1u;st_boss_set_monster_hull(g,1u);
    }else if(kind==ST_ENC_DRAGONFLY){
        g->current=ST_BOSS_ZALKON;g->dragonfly_offer=ST_EVENT_NO_LOCATION;g->dragonfly_status=4u;
    }else if(kind==ST_ENC_SCARAB){
        if(g->scarab_exit>=ST_SYSTEMS)return 0;
        g->current=g->scarab_exit;g->scarab_offer=ST_EVENT_NO_LOCATION;g->scarab_status=ST_SCARAB_HUNT;
    }
    st_game_mark_visited(g,g->current);st_game_quotes(g);
    g->encounter.active=1u;g->encounter.kind=kind;
    g->encounter.arrival_pending=1u;g->encounter.ticks_left=next?8u:0u;
    s=&g->encounter.session;
    s->hostile=1u;s->difficulty=g->difficulty;s->police_record=g->police_score;
    s->opponent.kind=kind;
    s->opponent.ship.ship_type=kind==ST_ENC_MANTIS?ST_SHIP_MANTIS:
        kind==ST_ENC_MONSTER?10u:kind==ST_ENC_DRAGONFLY?11u:
        kind==ST_ENC_SCARAB?13u:strstr(name,"large-")?9u:ST_SHIP_GNAT;
    s->opponent.ship.hull=1u;
    s->opponent.ship.max_hull=st_shiptypes[s->opponent.ship.ship_type].hull_strength;
    s->opponent.ship.ship_size=st_shiptypes[s->opponent.ship.ship_type].size;
    s->opponent.ship.pilot=10u;
    s->opponent.ship.fighter=s->opponent.ship.engineer=strstr(name,"large-")?10u:1u;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
    s->player.ship_type=g->ship_type;s->player.ship_size=st_shiptypes[g->ship_type].size;
    s->player.hull=g->hull;s->player.max_hull=st_game_hull_max(g);
    s->player.pilot=1u;s->player.fighter=5u;s->player.engineer=1u;
    memcpy(s->player.weapon,g->weapon,sizeof(g->weapon));
    memcpy(s->player.shield,g->shield,sizeof(g->shield));
    memcpy(s->player.shield_strength,g->shield_strength,sizeof(g->shield_strength));
    for(seed=1u;seed<50000u;seed++){
        uint16_t paid;
        g->galaxy.rng_state=seed;trial=*g;
        if(automatic && (st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)!=ST_ENC_OUTCOME_STILL_FIGHTING ||
           !st_game_encounter_can_repeat(&trial,ST_ENC_ACTION_ATTACK) ||
           st_game_auto_pause(&trial,g->hull,0u)))continue;
        if(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)!=ST_ENC_OUTCOME_WON || trial.game_over)continue;
        paid=st_game_encounter_paid_bounty();
        if(wreck && (!trial.encounter.active || trial.encounter.session.phase!=ST_ENC_WON ||
                     st_game_encounter_wreck_good(&trial)>=ST_GOODS))continue;
        if((arrival || service || other) && trial.encounter.active)continue;
        if(service && (trial.credits==g->credits+paid || !trial.fuel))continue;
        if(next && (!trial.encounter.active || trial.encounter.session.phase!=ST_ENC_ACTIVE ||
                    trial.encounter.kind!=ST_ENC_TRADER || trial.encounter.session.hostile ||
                    trial.encounter.session.opponent_fleeing ||
                    st_game_encounter_trade_direction(&trial)!=ST_ENC_ACTION_BUY))continue;
        return 1;
    }
    return 0;
}

static int st_test_bounty_state(const STGame *g){
    uint8_t i,actions[4],good=0u,n=st_game_encounter_options(g,actions,&good);
    printf("{\"game_bytes\":%u,\"credits\":%lu,\"record\":%d,\"rng\":%lu,"
           "\"active\":%u,\"phase\":%u,\"kind\":%u,\"round\":%u,\"arrival\":%u,"
           "\"current\":%u,\"hull\":%u,\"fuel\":%u,\"bounty_quote\":%u,\"actions\":[",
        (unsigned)sizeof(*g),(unsigned long)g->credits,(int)g->police_score,(unsigned long)g->galaxy.rng_state,
        (unsigned)g->encounter.active,(unsigned)g->encounter.session.phase,(unsigned)g->encounter.kind,
        (unsigned)g->encounter.session.rounds,(unsigned)g->encounter.arrival_pending,
        (unsigned)g->current,(unsigned)g->hull,(unsigned)g->fuel,
        (unsigned)st_enc_opponent_bounty(&g->encounter.session.opponent));
    for(i=0u;i<n;i++)printf("%s%u",i?",":"",(unsigned)actions[i]);
    puts("]}");return 0;
}

static int st_test_bounty_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *name;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--bounty-",9u))return -1;
    name=argv[1]+9u;
    if(!strcmp(name,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(name,"state") || !strncmp(name,"step-",5u)){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(name,"state"))return st_test_bounty_state(&g);
        {
            uint8_t result=st_game_encounter_action(&g,(uint8_t)strtoul(name+5u,0,10));
            uint16_t paid=st_game_encounter_paid_bounty();
            putchar(result);putchar((uint8_t)paid);putchar((uint8_t)(paid>>8u));
        }
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(!st_game_new(&g,83837UL+bank,2u))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
#endif
        if(bank)g.credits=2000UL+bank;
        else if(!st_test_bounty_setup(&g,name))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"BOUNTY TEST"))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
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
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
