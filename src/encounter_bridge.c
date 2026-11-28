/* Cross-bank bridge: switch to ROM bank 1 while invoking default-code
 * opponent generation, restore caller bank 3 before return.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#include <gb/gb.h>
#endif
#include "encounter_bridge.h"
uint8_t st_enc_generate_opponent_cross(STOpponent *out,const STOpponentParams *p,
    STEncounterRoll roll,void *state) ST_BRIDGE_HOME {
    uint8_t result;
#ifdef __SDCC
    uint8_t old_bank=CURRENT_BANK;
    SWITCH_ROM(1u);
#endif
    result=st_enc_generate_opponent(out,p,roll,state);
#ifdef __SDCC
    SWITCH_ROM(old_bank);
#endif
    return result;
}
uint16_t st_enc_opponent_bounty_cross(const STOpponent *p) ST_BRIDGE_HOME {
    uint16_t result;
#ifdef __SDCC
    uint8_t old_bank=CURRENT_BANK;
    SWITCH_ROM(1u);
#endif
    result=st_enc_opponent_bounty(p);
#ifdef __SDCC
    SWITCH_ROM(old_bank);
#endif
    return result;
}
