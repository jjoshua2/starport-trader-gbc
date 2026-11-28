/* Encounter state must survive SRAM save/reload, including mid-combat.
 * SPDX-License-Identifier: GPL-2.0-or-later.
 */
#include "game.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame before,after;
static volatile uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
int main(void){
    uint32_t seq;
    assert(st_game_new(&before,71822u,2u));
    /* Simulate a partially resolved attack awaiting controller input. */
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_PIRATE;
    before.encounter.ticks_left=7u;
    before.encounter.session.phase=ST_ENC_ACTIVE;
    before.encounter.session.hostile=1u;
    before.encounter.session.difficulty=2u;
    before.encounter.session.opponent.kind=ST_ENC_PIRATE;
    before.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    before.encounter.session.opponent.ship.hull=27u;
    before.encounter.session.opponent.ship.max_hull=100u;
    before.encounter.session.player.hull=before.hull-3u;
    before.encounter.session.player.shield[0]=-1;
    before.encounter.session.opponent.ship.shield[0]=-1;
    before.encounter.session.rounds=4u;
    before.hull=before.encounter.session.player.hull;
    st_save_store_slots(ram,&before);
    assert(st_save_slot_valid(ram,&seq) && seq==1u);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.active && after.encounter.kind==ST_ENC_PIRATE);
    assert(after.encounter.ticks_left==7u);
    assert(after.encounter.session.rounds==4u);
    assert(after.encounter.session.opponent.ship.hull==27u);
    assert(after.hull==before.hull);
    assert(after.encounter.session.player.hull==after.hull);
    assert(after.credits==before.credits);
    /* Store two copies, then tear newest one. Old copy remains usable. */
    before.encounter.session.opponent.ship.hull=13u;
    st_save_store_slots(ram,&before);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.session.opponent.ship.hull==13u);
    ram[ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+2u]^=0x1u;
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.session.opponent.ship.hull==27u);
    printf("PASS: active pirate encounter, round, hull and credits persist in dual-slot SRAM v4\n");
    return 0;
}
