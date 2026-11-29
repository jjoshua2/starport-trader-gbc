/* Controller market quantity limit, extracted from main.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 6
#endif
#include "trade_screen.h"

uint8_t st_trade_screen_max_quantity(const STGame *g,uint8_t good,uint8_t selling) ST_GAME_BANKED {
    uint16_t price,n,used,capacity;
    if(!g || good>=ST_GOODS)return 0u;
    price=selling ? g->sell_price[good] : g->buy_price[good];
    if(!price)return 0u;
    if(selling){
        n=g->cargo[good];
    }else{
        capacity=st_game_cargo_bays(g);
        used=st_game_hold(g);
        if(used>=capacity)return 0u;
        n=g->galaxy.systems[g->current].stock[good];
        if(n>capacity-used)n=capacity-used;
        /* Never narrow a large credits/price quotient before clamping. */
        if(n>g->credits/price)n=(uint16_t)(g->credits/price);
    }
    return (uint8_t)(n>75u?75u:n);
}
