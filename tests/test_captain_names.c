/* Tests for name generation and durable retained-name collision checks. */
#include "captain_names.h"
#include "career.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;
static STHighScores scores;
static uint8_t ram[2][ST_SAVE_RAM_BANK_BYTES];
int main(void){
    uint8_t i,j,k,side,opts[5],other[5];
    uint16_t rng,copy;
    char a[21],b[21],name[21];
    for(side=0u;side<2u;side++)for(i=0u;i<128u;i++){
        st_captain_part(a,side,i);
        assert(strlen(a)>0u && strlen(a)<=9u);
        for(j=0u;j<i;j++){
            st_captain_part(b,side,j);assert(strcmp(a,b));
        }
    }
    for(i=0u;i<128u;i++)for(j=0u;j<128u;j++){
        st_captain_full_name(name,i,j);assert(st_career_name_valid(name));assert(strlen(name)<=20u);
    }
    for(k=0u;k<100u;k++){
        rng=copy=(uint16_t)(k*7919u);
        st_captain_options(&rng,opts);st_captain_options(&copy,other);
        assert(rng==copy && !memcmp(opts,other,5u));
        for(i=0u;i<5u;i++)for(j=0u;j<i;j++)assert(opts[i]!=opts[j]);
    }
    assert(!st_save_name_used_slots(ram[0],"MIRA VOSS"));
    assert(st_game_new(&g,93000u,2u));
    assert(st_career_copy_name(g.commander_name,"Mira Voss"));
    st_scores_clear(&scores);
    st_save_store_profile_slots(ram[0],&g,&scores);
    assert(st_save_name_used_slots(ram[0],"mira voss"));
    assert(!st_save_name_used_slots(ram[0],"MIRA VALE"));
    assert(!st_save_name_used_slots(ram[1],"MIRA VOSS"));
    g.hull=0;g.game_over=ST_CAREER_PENDING_DEFEAT;
    assert(st_career_finish(&g,&scores,ST_CAREER_DEFEAT));
    st_save_store_profile_slots(ram[0],&g,&scores);
    assert(st_game_new(&g,93001u,2u));
    assert(st_career_copy_name(g.commander_name,"CASSIAN VALE"));
    st_scores_clear(&scores); /* prove archived name survives rank eviction */
    st_save_store_profile_slots(ram[0],&g,&scores);
    assert(st_save_name_used_slots(ram[0],"MIRA VOSS"));
    assert(st_save_name_used_slots(ram[0],"cassian vale"));
    assert(st_career_finish(&g,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(ram[0],&g,&scores);
    assert(st_game_new(&g,93002u,2u));
    assert(st_career_copy_name(g.commander_name,"ORION VOSS"));
    st_save_store_profile_slots(ram[0],&g,&scores);
    assert(st_save_name_used_slots(ram[0],"CASSIAN VALE"));
    assert(st_save_name_used_slots(ram[0],"ORION VOSS"));
    assert(st_save_name_used_slots(ram[0],"MIRA VOSS"));
    /* Latest slot torn: previous committed identity/history remains usable. */
    ram[0][ST_SAVE_HEADER_BYTES+100u]^=1u;
    assert(st_save_name_used_slots(ram[0],"CASSIAN VALE"));
    puts("PASS: 16384 name combinations, distinct choices, retained current/ranked/archived names, profile isolation");
    return 0;
}
