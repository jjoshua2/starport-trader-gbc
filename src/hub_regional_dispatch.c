/* Explicit ROM-bank-safe dispatch; callers never hold pointers into another
 * bank. The per-port DMA source and renderer share a bank. GPL-2.0-or-later. */
#pragma bank 39
#include <gb/gb.h>
#include "hub_landscape.h"
void st_port_1_draw(uint8_t accent) __banked;
void st_port_1_restore(uint8_t notice_only) __banked;
void st_port_1_focus(uint8_t item,uint8_t selected) __banked;
void st_port_2_draw(uint8_t accent) __banked;
void st_port_2_restore(uint8_t notice_only) __banked;
void st_port_2_focus(uint8_t item,uint8_t selected) __banked;
void st_port_3_draw(uint8_t accent) __banked;
void st_port_3_restore(uint8_t notice_only) __banked;
void st_port_3_focus(uint8_t item,uint8_t selected) __banked;
void st_port_4_draw(uint8_t accent) __banked;
void st_port_4_restore(uint8_t notice_only) __banked;
void st_port_4_focus(uint8_t item,uint8_t selected) __banked;
void st_port_5_draw(uint8_t accent) __banked;
void st_port_5_restore(uint8_t notice_only) __banked;
void st_port_5_focus(uint8_t item,uint8_t selected) __banked;
void st_port_6_draw(uint8_t accent) __banked;
void st_port_6_restore(uint8_t notice_only) __banked;
void st_port_6_focus(uint8_t item,uint8_t selected) __banked;
void st_regional_draw(uint8_t tech, uint8_t accent) __banked {
    switch(tech){
    case 1u:st_port_1_draw(accent);break;
    case 2u:st_port_2_draw(accent);break;
    case 3u:st_port_3_draw(accent);break;
    case 4u:st_port_4_draw(accent);break;
    case 5u:st_port_5_draw(accent);break;
    case 6u:st_port_6_draw(accent);break;
    default:break;
    }
}
void st_regional_restore(uint8_t tech,uint8_t notice_only) __banked {
    switch(tech){
    case 1u:st_port_1_restore(notice_only);break;
    case 2u:st_port_2_restore(notice_only);break;
    case 3u:st_port_3_restore(notice_only);break;
    case 4u:st_port_4_restore(notice_only);break;
    case 5u:st_port_5_restore(notice_only);break;
    case 6u:st_port_6_restore(notice_only);break;
    default:break;
    }
}
void st_regional_focus(uint8_t tech, uint8_t item,uint8_t selected) __banked {
    switch(tech){
    case 1u:st_port_1_focus(item,selected);break;
    case 2u:st_port_2_focus(item,selected);break;
    case 3u:st_port_3_focus(item,selected);break;
    case 4u:st_port_4_focus(item,selected);break;
    case 5u:st_port_5_focus(item,selected);break;
    case 6u:st_port_6_focus(item,selected);break;
    default:break;
    }
}
