#include "save_codec.h"
#include "career.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,restored;
static volatile uint8_t save_ram[ST_SAVE_RAM_BANK_BYTES];
int main(void){
    uint16_t i;
    uint32_t seq0=0,seq1=0;
    assert(2u*ST_SAVE_SLOT_BYTES <= ST_SAVE_RAM_BANK_BYTES);
    assert(st_game_new(&g,123123UL,2));
    assert(st_save_status_slots(save_ram)==ST_SAVE_EMPTY);
    assert(!st_save_load_slots(&restored,save_ram));
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,&seq0));
    assert(seq0==1);
    assert(st_save_status_slots(save_ram)==ST_SAVE_ACTIVE);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.current==g.current);
    assert(restored.credits==1000UL);
    assert(restored.galaxy.systems[98].market.politics==g.galaxy.systems[98].market.politics);
    g.credits=4200UL;
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,&seq1));
    assert(seq1==2);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==4200UL);
    /* Simulate torn second-slot write: first copy must still restore. */
    save_ram[ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+100] ^= 0x80u;
    assert(!st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,0));
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==1000UL);
    /* Saving repairs damaged slot while preserving first valid copy. */
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==4200UL);
    /* New ship state must survive serializing the larger version-2 game. */
    g.galaxy.systems[g.current].market.tech=7;
    g.credits=50000UL;
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_OK);
    assert(g.ship_type==2 && g.fuel==17 && g.hull==100);
    assert(st_game_cargo_bays(&g)==20);
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.ship_type==2 && restored.fuel==17);
    assert(st_game_cargo_bays(&restored)==20);
    assert(restored.credits==g.credits);
    /* Corrupt both copies; game must refuse rather than return bogus state. */
    for(i=0;i<2;i++)
        save_ram[(uint16_t)(i*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+1)] ^= 0x7fu;
    assert(!st_save_load_slots(&restored,save_ram));
    assert(st_save_status_slots(save_ram)==ST_SAVE_EMPTY);
    assert(st_game_new(&g,17UL,2u));
    g.fuel=18u; /* A real older ROM could save overfull fuel after a compactor sale. */
    st_save_store_slots(save_ram,&g);
    assert(st_save_status_slots(save_ram)==ST_SAVE_ACTIVE);
    assert(st_save_load_slots(&restored,save_ram) && restored.fuel==14u);
    g.game_over=ST_CAREER_DEFEAT;
    g.hull=0u;
    st_save_store_slots(save_ram,&g);
    assert(st_save_status_slots(save_ram)==ST_SAVE_RESULT);
    assert(st_save_load_slots(&restored,save_ram) && restored.game_over==ST_CAREER_DEFEAT);
    puts("PASS: save CRC, rollback, overfull fuel repair, and active/finished slot status");
    return 0;
}
