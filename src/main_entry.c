/* Fixed ROM entrypoint for a controller-driven game loop in bank 5.
 * Space Trader original (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "main_game.h"
void main(void){
    /* CGB-native double speed: CPU and SRAM work accelerate while LCD/APU
     * timings stay fixed. Do this once before graphics and audio initialize. */
#ifndef ST_FORCE_NORMAL_SPEED
    if(_cpu==CGB_TYPE)cpu_fast();
#endif
    st_main_loop();
    for(;;)wait_vbl_done();
}
