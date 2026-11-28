#include "save_codec.h"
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
    assert(!st_save_load_slots(&restored,save_ram));
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,&seq0));
    assert(seq0==1);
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
    /* Corrupt both copies; game must refuse rather than return bogus state. */
    for(i=0;i<2;i++)
        save_ram[(uint16_t)(i*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+1)] ^= 0x7fu;
    assert(!st_save_load_slots(&restored,save_ram));
    puts("PASS: versioned dual-slot GBC SRAM state, CRC, torn-write recovery, corruption rejection");
    return 0;
}
