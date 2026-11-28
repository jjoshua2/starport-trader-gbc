/* Space Trader 1.2.2 commander skill allocation and difficulty tests. */
#include "game.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,loaded;
static volatile uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
int main(void){
    uint8_t d;
    assert(!st_game_new_commander(&g,1234u,2u,0,5,5,10));
    assert(!st_game_new_commander(&g,1234u,2u,10,10,10,10));
    assert(!st_game_new_commander(&g,1234u,2u,1,1,1,1));
    assert(!st_game_new_commander(&g,1234u,2u,11,3,3,3));
    for(d=0;d<5;d++){
        assert(st_game_new_commander(&g,1234u,d,10,4,5,1));
        assert(g.commander_pilot==10 && g.commander_fighter==4);
        assert(g.commander_trader==5 && g.commander_engineer==1);
        assert(st_game_effective_skill(&g,ST_SKILL_PILOT)==
               (uint8_t)(d<=1u?11u:(d==4u?9u:10u)));
        assert(st_game_effective_skill(&g,ST_SKILL_FIGHTER)==
               (uint8_t)(d<=1u?5u:(d==4u?3u:4u)));
        assert(st_game_effective_skill(&g,ST_SKILL_TRADER)==
               (uint8_t)(d<=1u?6u:(d==4u?4u:5u)));
        assert(st_game_effective_skill(&g,ST_SKILL_ENGINEER)==
               (uint8_t)(d<=1u?2u:1u));
        assert(g.trader_skill==st_game_effective_skill(&g,ST_SKILL_TRADER));
        st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram));
        assert(loaded.commander_pilot==10 && loaded.commander_engineer==1);
        assert(loaded.trader_skill==g.trader_skill);
    }
    assert(st_game_new(&g,1234u,2u));
    assert(g.commander_pilot==5 && g.commander_fighter==5 &&
           g.commander_trader==5 && g.commander_engineer==5);
    assert(g.trader_skill==5);
    /* Bad persisted commander's points invalidate the save. */
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram));
    ram[ST_SAVE_HEADER_BYTES+sizeof(STGame)/2u]^=1u;
    assert(!st_save_slot_valid(ram,0));
    printf("PASS: original 20 commander points, 5 difficulties, price skill and SRAM v3\n");
    return 0;
}
