/* Encounter guidance fixtures and full-game oracles through the real codecs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_ENCOUNTER_GUIDANCE_FIXTURE_H
#define ST_TEST_ENCOUNTER_GUIDANCE_FIXTURE_H
#include "initial_save_fixture.h"
#include "rare_encounters.h"
#include "campaign.h"
#include <stdlib.h>

static int st_test_encounter_guidance_setup(STGame *g,const char *name){
    STEncounterSession *s;
    uint8_t kind,unarmed=(uint8_t)(strstr(name,"unarmed")!=0),i;
    uint8_t automatic=(uint8_t)!strncmp(name,"auto-",5u);
    uint8_t bribe=(uint8_t)!strncmp(name,"bribe-",6u);
    if(!strcmp(name,"auto-captain"))kind=ST_ENC_AHAB;
    else if(!strncmp(name,"police-",7u) || bribe)kind=ST_ENC_POLICE;
    else if(!strncmp(name,"pirate-",7u) || automatic)kind=ST_ENC_PIRATE;
    else if(!strncmp(name,"trader-",7u))kind=ST_ENC_TRADER;
    else if(!strncmp(name,"customs-",8u))kind=ST_ENC_CUSTOMS;
    else if(!strncmp(name,"ahab-",5u))kind=ST_ENC_AHAB;
    else if(!strncmp(name,"conrad-",7u))kind=ST_ENC_CONRAD;
    else if(!strncmp(name,"huie-",5u))kind=ST_ENC_HUIE;
    else if(!strncmp(name,"mantis-",7u))kind=ST_ENC_MANTIS;
    else if(!strcmp(name,"marie"))kind=ST_ENC_MARIE;
    else if(!strcmp(name,"bottle"))kind=ST_ENC_BOTTLE_GOOD;
    else return 0;
    if(!st_game_new(g,83837UL,2u))return 0;
    g->ship_type=!strcmp(name,"bribe-reserve")?4u:2u; /* Bumblebee / Firefly. */
    g->hull=st_game_hull_max(g);g->fuel=st_game_fuel_tanks(g);
    g->preferences=ST_PREF_CONTINUOUS;
    g->galaxy.systems[g->current].market.politics=12u;
    if(!strcmp(name,"auto-fast"))g->preferences|=ST_PREF_SPEED_FAST;
    else if(!strcmp(name,"auto-slow"))g->preferences|=ST_PREF_SPEED_SLOW;
    memset(g->weapon,-1,sizeof(g->weapon));
    memset(g->shield,-1,sizeof(g->shield));
    if(!unarmed)g->weapon[0]=(kind==ST_ENC_CONRAD || kind==ST_ENC_HUIE)?2:0;
    if(kind==ST_ENC_AHAB){g->shield[0]=1;g->shield_strength[0]=st_shields[1].power;}
    if(kind==ST_ENC_MANTIS){
        for(i=0u;i<ST_SYSTEMS;i++){
            g->current=i;
            if(st_campaign_event(g)==ST_EVENT_ARTIFACT_PICKUP)break;
        }
        if(i==ST_SYSTEMS || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
    }
    s=&g->encounter.session;
    g->encounter.active=1u;g->encounter.kind=kind;
    s->opponent.kind=kind==ST_ENC_CUSTOMS?ST_ENC_POLICE:kind;
    s->difficulty=g->difficulty;s->police_record=g->police_score;
    s->hostile=(uint8_t)(automatic || strstr(name,"hostile") || strstr(name,"fleeing") || strstr(name,"surrender"));
    s->opponent_fleeing=(uint8_t)(strstr(name,"fleeing") || strstr(name,"surrender"));
    s->opponent_surrendered=(uint8_t)(strstr(name,"surrender")!=0);
    s->police_pass=(uint8_t)(strstr(name,"pass")!=0);
    s->opponent.ship.ship_type=kind==ST_ENC_MANTIS?ST_SHIP_MANTIS:
        kind==ST_ENC_BOTTLE_GOOD?14u:9u; /* Bottle / Wasp. */
    s->opponent.ship.hull=s->opponent.ship.max_hull=st_shiptypes[s->opponent.ship.ship_type].hull_strength;
    s->opponent.ship.ship_size=st_shiptypes[s->opponent.ship.ship_type].size;
    s->opponent.ship.pilot=10u;s->opponent.ship.fighter=s->opponent.ship.engineer=1u;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
    if(!s->opponent_fleeing && kind!=ST_ENC_BOTTLE_GOOD){s->opponent.ship.shield[0]=2;s->opponent.ship.shield_strength[0]=350u;}
    else s->opponent.ship.hull/=2u;
    s->player.ship_type=g->ship_type;s->player.ship_size=st_shiptypes[g->ship_type].size;
    s->player.hull=g->hull;s->player.max_hull=st_game_hull_max(g);
    s->player.pilot=1u;s->player.fighter=5u;s->player.engineer=1u;
    memcpy(s->player.weapon,g->weapon,sizeof(g->weapon));
    memcpy(s->player.shield,g->shield,sizeof(g->shield));
    memcpy(s->player.shield_strength,g->shield_strength,sizeof(g->shield_strength));
    if(kind==ST_ENC_PIRATE || kind==ST_ENC_TRADER){
        g->cargo[ST_GOOD_WATER]=1u;g->cost_basis[ST_GOOD_WATER]=25u;
        s->opponent.cargo[ST_GOOD_WATER]=3u;
    }
    if(strstr(name,"boarding")){s->hostile=1u;s->phase=ST_ENC_BOARDING;}
    if(strstr(name,"wreck")){s->phase=ST_ENC_WON;s->opponent.cargo[ST_GOOD_WATER]=1u;}
    if(kind>=ST_ENC_MARIE && kind<=ST_ENC_BOTTLE_GOOD){
        g->days=11u;g->rare_seen=(uint8_t)(1u<<(kind-ST_ENC_MARIE));
    }
    if(kind==ST_ENC_MARIE || kind==ST_ENC_CUSTOMS){
        g->days=11u;g->rare_seen=1u;
        if(kind==ST_ENC_MARIE){s->opponent.cargo[ST_GOOD_CRYSTALS]=5u;g->cargo[ST_GOOD_WATER]=1u;}
        else {g->cargo[ST_GOOD_CRYSTALS]=1u;g->cost_basis[ST_GOOD_CRYSTALS]=100u;}
    }
    if(bribe){
        if(!strcmp(name,"bribe-reserve")){
            g->preferences|=ST_PREF_RESERVE;g->services.crew_roles=1u<<ST_SKILL_PILOT;
        }
        for(i=0u;i<10u;i++)g->credits=st_game_encounter_bribe(g);
        if(g->credits!=st_game_encounter_bribe(g))return 0;
        if(!strcmp(name,"bribe-poor"))--g->credits;
        else if(strcmp(name,"bribe-exact") && strcmp(name,"bribe-reserve"))return 0;
        if(!strcmp(name,"bribe-reserve") && st_game_spendable(g)>=st_game_encounter_bribe(g))return 0;
    }
    return 1;
}

static int st_test_encounter_guidance_state(const STGame *g){
    uint8_t i,actions[4],good=0u,n=st_game_encounter_options(g,actions,&good);
    printf("{\"game_bytes\":%u,\"credits\":%lu,\"spendable\":%lu,\"round\":%u,\"record\":%d,"
           "\"active\":%u,\"phase\":%u,\"kind\":%u,\"bribe\":%u,\"back\":%u,\"actions\":[",
        (unsigned)sizeof(*g),(unsigned long)g->credits,(unsigned long)st_game_spendable(g),
        (unsigned)g->encounter.session.rounds,(int)g->police_score,(unsigned)g->encounter.active,
        (unsigned)g->encounter.session.phase,(unsigned)g->encounter.kind,
        (unsigned)st_game_encounter_bribe(g),(unsigned)st_game_encounter_back_action(actions,n));
    for(i=0u;i<n;i++)printf("%s%u",i?",":"",(unsigned)actions[i]);
    printf("],\"status\":[");
    for(i=0u;i<n;i++)printf("%s%u",i?",":"",(unsigned)st_game_encounter_action_status(g,actions[i]));
    printf("],\"confirm\":[");
    for(i=0u;i<n;i++)printf("%s%u",i?",":"",(unsigned)st_game_encounter_needs_confirmation(g,actions[i]));
    printf("]}\n");return 0;
}

static int st_test_encounter_guidance_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *name;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--enc-guidance-",15u))return -1;
    name=argv[1]+15u;
    if(!strcmp(name,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(name,"state") || !strncmp(name,"apply-",6u)){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(name,"state"))return st_test_encounter_guidance_state(&g);
        (void)st_game_encounter_action(&g,(uint8_t)strtoul(name+6u,0,10));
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
        else if(!st_test_encounter_guidance_setup(&g,name))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"CONTACT TEST"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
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
