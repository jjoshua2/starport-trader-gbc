/* Interleave four genuinely played careers through the cartridge codec.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Uses the existing oracle-assisted trade planner for this persistence test,
 * not fixture credits or manually fabricated career results.
 */
#include "career_route.h"
#include "career.h"
#include "save_codec.h"
#include "map_projection.h"
#include "campaign.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t cartridge[ST_SAVE_RAM_BYTES],snapshot[ST_SAVE_RAM_BYTES];
static STGame reference[ST_SAVE_CAREERS],loaded,prior,rollback;
static STHighScores rankings[ST_SAVE_CAREERS],scores,old_scores,restored_scores;
static unsigned completed[ST_SAVE_CAREERS],voyages[ST_SAVE_CAREERS];

static uint8_t *bank_at(unsigned bank){
    return cartridge+bank*ST_SAVE_RAM_BANK_BYTES;
}
static void equal_scores(const STHighScores *a,const STHighScores *b){
    unsigned i;
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *x=&a->entries[i],*y=&b->entries[i];
        assert(!strcmp(x->name,y->name) && x->ending==y->ending &&
            x->difficulty==y->difficulty && x->days==y->days && x->worth==y->worth);
    }
}
static void expect_all(void){
    unsigned bank;
    STProfileProgress progress;
    for(bank=0;bank<ST_SAVE_CAREERS;bank++){
        uint8_t *ram=bank_at(bank);
        assert(st_save_load_slots(&loaded,ram));
        /* Same host ABI: compare the exact game bytes stored in the record. */
        assert(!memcmp(&loaded,&reference[bank],sizeof(loaded)));
        assert(st_save_load_scores_slots(&scores,ram));
        equal_scores(&scores,&rankings[bank]);
        assert(st_save_load_progress_slots(&progress,ram) &&
            progress.completed==completed[bank] && !progress.moon_victories);
        assert(st_save_status_slots(ram)==(loaded.game_over?ST_SAVE_RESULT:ST_SAVE_ACTIVE));
    }
}
static void check_other_banks(unsigned selected){
    unsigned bank;
    for(bank=0;bank<ST_SAVE_CAREERS;bank++)if(bank!=selected)
        assert(!memcmp(bank_at(bank),snapshot+bank*ST_SAVE_RAM_BANK_BYTES,ST_SAVE_RAM_BANK_BYTES));
}
static void commit(unsigned bank,int corrupt){
    uint8_t *ram=bank_at(bank);
    uint32_t seq[2];
    unsigned latest;
    size_t offset;
    STProfileProgress old_progress,restored_progress;
    memcpy(snapshot,cartridge,sizeof(cartridge));
    assert(st_save_load_slots(&prior,ram) && st_save_load_scores_slots(&old_scores,ram));
    assert(st_save_load_progress_slots(&old_progress,ram));
    st_save_store_profile_slots(ram,&loaded,&scores);
    check_other_banks(bank);
    if(!corrupt)return;
    assert(st_save_slot_valid(ram,&seq[0]) && st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&seq[1]));
    latest=(int32_t)(seq[1]-seq[0])>0;
    offset=ST_SAVE_FIELD_OFFSET(latest,credits);
    ram[offset]^=0x80u;
    assert(st_save_load_slots(&rollback,ram) && !memcmp(&rollback,&prior,sizeof(prior)));
    assert(st_save_load_scores_slots(&restored_scores,ram));
    equal_scores(&restored_scores,&old_scores);
    assert(st_save_load_progress_slots(&restored_progress,ram) &&
        restored_progress.completed==old_progress.completed &&
        restored_progress.endings==old_progress.endings);
    check_other_banks(bank);
    ram[offset]^=0x80u;
}
static void test_pin_rollback(void){
    uint8_t *ram=bank_at(0u);
    assert(st_game_new(&prior,9876u,2u));
    prior.campaign.moon_bought=1u;
    st_map_pin(&prior,ST_EVENT_UTOPIA,0u);
    st_save_store_slots(ram,&prior);
    st_map_pin(&prior,ST_SYSTEMS,0u);
    st_save_store_slots(ram,&prior);
    assert(st_save_load_slots(&loaded,ram) && st_map_pinned_world(&loaded)==ST_SYSTEMS);
    ram[ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && st_map_pinned_world(&loaded)==ST_EVENT_UTOPIA);
    memset(cartridge,0,sizeof(cartridge));
}
int main(void){
    test_pin_rollback();
    unsigned round,step,bank;
    for(bank=0;bank<ST_SAVE_CAREERS;bank++){
        char name[]="CAPTAIN A";
        name[8]=(char)('A'+bank);
        assert(st_game_new(&reference[bank],83837UL+bank,0u));
        assert(st_career_copy_name(reference[bank].commander_name,name));
        st_scores_clear(&rankings[bank]);
        st_save_store_profile_slots(bank_at(bank),&reference[bank],&rankings[bank]);
    }
    expect_all();
    for(round=0;round<24u;round++){
        /* Rotate bank access order; every selected career resumes from its
         * own bank, and the other three retain independent progress. */
        for(step=0;step<ST_SAVE_CAREERS;step++){
            STTestTradeRoute route;
            bank=(round+step)%ST_SAVE_CAREERS;
            assert(st_save_load_slots(&loaded,bank_at(bank)));
            assert(st_save_load_scores_slots(&scores,bank_at(bank)));
            assert(!memcmp(&loaded,&reference[bank],sizeof(loaded)));
            equal_scores(&scores,&rankings[bank]);
            if(bank==1u && round==12u){
                /* Replace only B's previously retired career, retaining its
                 * score/history and the other three active/result records. */
                assert(loaded.game_over==ST_CAREER_RETIRED);
                assert(st_game_new(&loaded,84201UL,0u));
                assert(st_career_copy_name(loaded.commander_name,"CAPTAIN B2"));
                memcpy(&reference[bank],&loaded,sizeof(loaded));
            }else if(loaded.game_over)continue;
            else if(round==9u+2u*bank || (bank==1u && round==21u)){
                assert(st_career_finish(&loaded,&scores,ST_CAREER_RETIRED));
                assert(st_career_finish(&reference[bank],&rankings[bank],ST_CAREER_RETIRED));
                assert(!st_career_finish(&loaded,&scores,ST_CAREER_RETIRED));
                ++completed[bank];
            }else{
                assert(st_test_plan_trade(&loaded,&route));
                assert(st_test_trade_route(&loaded,&route));
                assert(st_test_trade_route(&reference[bank],&route));
                ++voyages[bank];
            }
            assert(!memcmp(&loaded,&reference[bank],sizeof(loaded)));
            equal_scores(&scores,&rankings[bank]);
            commit(bank,round%4u==3u || loaded.game_over || (bank==1u && round==12u));
            expect_all();
            if(reference[bank].game_over){
                /* A repeated result commit must not count another ending. */
                assert(st_save_load_slots(&loaded,bank_at(bank)));
                assert(st_save_load_scores_slots(&scores,bank_at(bank)));
                commit(bank,1);
                expect_all();
            }
        }
    }
    for(bank=0;bank<ST_SAVE_CAREERS;bank++){
        assert(voyages[bank]>=9u && completed[bank]==(bank==1u?2u:1u));
        assert(rankings[bank].entries[0].ending==ST_SCORE_RETIRED);
    }
    printf("PASS: four interleaved genuine careers, %u trading voyages, five real retirements, isolated rollback/replacement\n",
        voyages[0]+voyages[1]+voyages[2]+voyages[3]);
    return 0;
}
