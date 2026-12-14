/* Read-only eligibility for the equipment management shortcut.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 31
#endif
#include "equipment_ui.h"

uint8_t st_equipment_manage_slot(const STGame *g,uint8_t category,uint8_t buy_status) ST_GAME_BANKED {
    uint8_t slot;
    uint32_t refund;
    if(buy_status!=ST_TRADE_NO_SLOT)return ST_SLOTS;
    for(slot=0u;slot<ST_SLOTS;slot++)
        if(st_game_equipment_sell_quote(g,category,slot,&refund)==ST_TRADE_OK)return slot;
    return ST_SLOTS;
}
