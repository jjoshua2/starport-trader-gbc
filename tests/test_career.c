/* Gameplay, v5 migration, and atomic v6 career/ranking saves. */
#include "career.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game, restored;
static STHighScores scores, rankings;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static uint16_t crc_byte(uint16_t crc,uint8_t byte){
    uint8_t bit;
    crc^=(uint16_t)byte<<8;
    for(bit=0;bit<8u;bit++){
        uint16_t feedback=crc&0x8000u?0x1021u:0u;
        crc=(uint16_t)(crc<<1)^feedback;
    }
    return crc;
}
static void emulate_v5_header(uint8_t slot_index){
    uint8_t *slot=ram+slot_index*ST_SAVE_SLOT_BYTES;
    uint16_t crc=0xffffu;
    size_t i;
    slot[4]=5u;
    for(i=4u;i<12u;i++)crc=crc_byte(crc,slot[i]);
    for(i=ST_SAVE_HEADER_BYTES;i<ST_SAVE_SLOT_BYTES;i++)crc=crc_byte(crc,slot[i]);
    slot[12]=(uint8_t)crc;
    slot[13]=(uint8_t)(crc>>8);
    slot[14]=0u;
    slot[15]=0u;
}

int main(void){
    int32_t estate,points;
    assert(!st_save_has_slots(ram));
    assert(!st_save_load_scores_slots(&scores,ram));
    assert(st_game_new(&game,123123UL,2u));
    st_save_store_slots(ram,&game);
    game.credits=45000UL;
    game.debt=2000UL;
    game.days=60u;
    st_save_store_slots(ram,&game);
    emulate_v5_header(0u);
    emulate_v5_header(1u);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.credits==45000UL && restored.days==60u);
    assert(!st_save_load_scores_slots(&scores,ram));
    assert(!scores.entries[0].name[0]);

    estate=st_game_ship_tradein(&game)+43000L;
    assert(st_career_worth(&game)==estate);
    assert(!st_career_finish(&game,&scores,ST_CAREER_DEFEAT));
    game.encounter.active=1u;
    assert(!st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    game.encounter.active=0u;
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    points=st_career_points(&game);
    assert(points==st_career_entry_points(&scores.entries[0]));
    assert(scores.entries[0].ending==ST_SCORE_RETIRED);
    assert(!st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    assert(!scores.entries[1].name[0]);
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.game_over==ST_CAREER_RETIRED);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(strcmp(rankings.entries[0].name,"COMMANDER")==0);
    assert(rankings.entries[0].worth==estate);

    /* A torn ranking trailer must roll back the game record along with it. */
    ram[2u*ST_SAVE_SLOT_BYTES]^=0x40u;
    assert(st_save_has_slots(ram));
    assert(st_save_load_slots(&restored,ram));
    assert(restored.credits==45000UL && !restored.game_over);
    assert(!st_save_load_scores_slots(&rankings,ram));
    assert(!rankings.entries[0].name[0]);
    st_save_store_profile_slots(ram,&game,&scores);

    assert(st_game_new(&game,10101UL,3u));
    st_save_store_slots(ram,&game); /* A new campaign must retain the rankings. */
    assert(st_save_load_slots(&restored,ram));
    assert(!restored.game_over);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(rankings.entries[0].worth==estate);

    game.hull=0;
    game.debt=100000UL;
    game.game_over=ST_CAREER_PENDING_DEFEAT;
    assert(!st_career_finish(&game,&rankings,ST_CAREER_RETIRED));
    assert(st_career_finish(&game,&rankings,ST_CAREER_DEFEAT));
    assert(!st_career_finish(&game,&rankings,ST_CAREER_DEFEAT));
    assert(rankings.entries[1].ending==ST_SCORE_KILLED);
    assert(rankings.entries[1].worth<0);
    assert(st_career_points(&game)==st_career_entry_points(&rankings.entries[1]));
    assert(!rankings.entries[2].name[0]);
    st_save_store_profile_slots(ram,&game,&rankings);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.game_over==ST_CAREER_DEFEAT);
    assert(st_save_load_scores_slots(&scores,ram));
    assert(scores.entries[0].worth==estate);
    assert(scores.entries[1].worth==rankings.entries[1].worth);

    /* Guard the UI even against an invalid entry with a matching CRC. */
    rankings.entries[0].difficulty=ST_DIFFICULTIES;
    rankings.entries[1].ending=ST_SCORE_MOON+1u;
    st_save_store_profile_slots(ram,&game,&rankings);
    assert(st_save_load_scores_slots(&scores,ram));
    assert(!scores.entries[0].name[0] && !scores.entries[1].name[0]);
    puts("PASS: retire and defeat once, preserve rankings across careers, migrate v5, recover torn v6 profile");
    return 0;
}
