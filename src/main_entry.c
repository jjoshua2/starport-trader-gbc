/* Fixed ROM entrypoint for a controller-driven game loop in bank 5.
 * Space Trader original (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <gb/gb.h>
#include "main_game.h"
void main(void){
    /* Boot and ordinary play use normal speed. Only new-career
     * generation temporarily enters native CGB double speed. */
    st_main_loop();
    for(;;)wait_vbl_done();
}
