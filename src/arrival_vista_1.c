/* Original technology-dependent native approach vista; GPL-2.0-or-later. */
#pragma bank 25
#include <gb/gb.h>
#include <gb/cgb.h>
#include "arrival_vista.h"
#include "arrival_vista_1_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t vista_inks[5][4]={
    {SPACE,RGB(5,10,20),RGB(13,20,28),RGB(26,28,31)},
    {SPACE,RGB(13,10,22),RGB(25,18,10),RGB(31,28,18)},
    {SPACE,RGB(5,11,12),RGB(11,21,20),RGB(23,31,27)},
    {SPACE,RGB(10,9,6),RGB(19,16,11),RGB(30,26,17)},
    {SPACE,RGB(6,9,18),RGB(11,18,24),RGB(28,22,13)}
};
#include "arrival_vista_draw.h"
void st_draw_arrival_vista_1(uint8_t accent) __banked {
    draw_vista(accent);
}
