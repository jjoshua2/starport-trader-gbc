/* Original technology-dependent native approach vista; GPL-2.0-or-later. */
#pragma bank 24
#include <gb/gb.h>
#include <gb/cgb.h>
#include "arrival_vista.h"
#include "arrival_vista_0_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t vista_inks[5][4]={
    {SPACE,RGB(5,10,20),RGB(13,20,28),RGB(26,28,31)},
    {SPACE,RGB(13,10,22),RGB(25,18,10),RGB(31,28,18)},
    {SPACE,RGB(13,7,5),RGB(23,15,8),RGB(31,25,15)},
    {SPACE,RGB(9,5,4),RGB(19,11,7),RGB(28,18,12)},
    {SPACE,RGB(6,9,18),RGB(11,18,24),RGB(28,22,13)}
};
#include "arrival_vista_draw.h"
/* Original STPolitics table order. No resource, status, stock or RNG
 * is read; these motifs only reflect public government names. */
static const uint8_t government_accent[17]={0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2};
void st_draw_arrival_vista(uint8_t tech,uint8_t politics) __banked {
    uint8_t accent=politics<17u?government_accent[politics]:0u;
    if(tech<2u)draw_vista(accent);
    else if(tech<4u)st_draw_arrival_vista_1(accent);
    else if(tech<6u)st_draw_arrival_vista_2(accent);
    else st_draw_arrival_vista_3(accent);
}
