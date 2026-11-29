/* Original rare-contact probability, skill-tonic outcomes and SRAM. GPL-2.0-or-later. */
#include "rare_encounters.h"
#include "save_codec.h"
#include "crew.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,h;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static unsigned skills(const STGame *x){
    return x->commander_pilot+x->commander_fighter+x->commander_trader+x->commander_engineer;
}
static void contact(uint8_t d,uint8_t kind){
    uint32_t seed;
    assert(st_game_new(&g,1234567UL,d));
    g.days=11u;
    for(seed=1u;seed<=50000UL;seed++){
        g.galaxy.rng_state=seed;
        g.rare_seen=0u;
        memset(&g.encounter,0,sizeof(g.encounter));
        g.encounter.ticks_left=1u;
        if(st_game_encounter_next(&g) && g.encounter.kind==kind)break;
    }
    assert(seed<=50000UL && st_rare_valid(&g));
}
static void test_probability(void){
    uint32_t seed;
    uint8_t k,expected,choice;
    unsigned old=0u,good=0u;
    assert(st_game_new(&g,1234567UL,2u));
    h=g;assert(st_rare_roll(&g)==ST_ENC_NONE && !memcmp(&g,&h,sizeof(g)));
    g.days=11u;
    for(seed=1u;seed<=12000UL;seed++){
        g.galaxy.rng_state=seed;h=g;expected=ST_ENC_NONE;
        if(st_random(&h.galaxy,1000u)<5u){
            choice=(uint8_t)st_random(&h.galaxy,6u);
            if(choice==4u)expected=ST_ENC_BOTTLE_OLD;
            else if(choice==5u)expected=ST_ENC_BOTTLE_GOOD;
        }
        k=st_rare_roll(&g);
        assert(k==expected && g.galaxy.rng_state==h.galaxy.rng_state);
        if(k==ST_ENC_BOTTLE_OLD)++old;
        else if(k==ST_ENC_BOTTLE_GOOD)++good;
    }
    assert(old && good);
    g.rare_seen=ST_RARE_OLD|ST_RARE_GOOD;
    for(seed=1u;seed<=12000UL;seed++){g.galaxy.rng_state=seed;assert(st_rare_roll(&g)==ST_ENC_NONE);}
}
int main(void){
    uint8_t d,actions[4],selected=0u;
    uint32_t rng,credits;
    test_probability();
    for(d=0u;d<ST_DIFFICULTIES;d++){
        contact(d,ST_ENC_BOTTLE_GOOD);
        assert(st_game_encounter_options(&g,actions,&selected)==2u);
        assert(actions[0]==ST_ENC_ACTION_IGNORE && actions[1]==ST_ENC_ACTION_DRINK);
        h=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
        assert(!memcmp(&g,&h,sizeof(g)));
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&h,ram) && h.rare_seen==ST_RARE_GOOD && h.encounter.active);
        g=h;credits=g.credits;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==ST_ENC_OUTCOME_TONIC_GOOD);
        assert(skills(&g)==(d<3u?22u:21u) && !g.encounter.active && g.credits==credits);
        assert(g.trader_skill==st_game_effective_skill(&g,ST_SKILL_TRADER));
        st_save_store_slots(ram,&g);assert(st_save_load_slots(&h,ram) && skills(&h)==skills(&g));
        ram[ST_SAVE_RARE_OFFSET+1u]^=1u;
        assert(st_save_load_slots(&h,ram) && h.encounter.active && skills(&h)==20u);
        contact(d,ST_ENC_BOTTLE_OLD);h=g;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==ST_ENC_OUTCOME_TONIC_OLD);
        assert(skills(&g)==(d<3u?20u:19u));
        assert(g.commander_pilot!=h.commander_pilot || g.commander_fighter!=h.commander_fighter ||
               g.commander_trader!=h.commander_trader || g.commander_engineer!=h.commander_engineer);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&h,ram) && skills(&h)==skills(&g) && h.rare_seen==ST_RARE_OLD);
        contact(d,ST_ENC_BOTTLE_OLD);rng=g.galaxy.rng_state;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        assert(skills(&g)==20u && g.galaxy.rng_state==rng && g.rare_seen==ST_RARE_OLD);
        contact(d,ST_ENC_BOTTLE_OLD);
        g.commander_pilot=g.commander_fighter=g.commander_trader=g.commander_engineer=10u;
        st_crew_refresh(&g);rng=g.galaxy.rng_state;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==ST_ENC_OUTCOME_TONIC_OLD);
        assert(skills(&g)==40u && g.galaxy.rng_state==rng);
    }
    puts("PASS: rare-contact odds, both hidden tonic variants, difficulty, no-repeat mask, capped skills, save rollback");
    return 0;
}
