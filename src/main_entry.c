/* Fixed ROM entrypoint for a controller-driven game loop in bank 5.
 * Space Trader original (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <gb/gb.h>
#include "main_game.h"
/* Fixed-bank ISR; no foreground joypad call while armed. Short taps
 * during the synchronous simulation/CRC are latched at display frequency.
 * Nothing here reads the speculative game, changes banks, or runs gameplay. */
static volatile uint8_t auto_capture,auto_pressed;
static void sample_auto_cancel(void){
    if(auto_capture)auto_pressed|=joypad();
}
void st_auto_capture_begin(void){
    auto_pressed=0u;auto_capture=1u;
}
uint8_t st_auto_capture_end(void){
    auto_capture=0u;
    return auto_pressed|joypad();
}
void main(void){
    disable_interrupts();
    add_VBL(sample_auto_cancel);
    enable_interrupts();
    /* Boot and normal gameplay run at normal speed. Loading may boost. */
    st_main_loop();
    for(;;)wait_vbl_done();
}
