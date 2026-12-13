/* BG1 console and practice panels. GPL-2.0-or-later. */
#pragma bank 21 /* Share chart space. The terminal and save prompt fill bank 23. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "approach.h"
#include "panel_draw.h"
#include "drill_tiles.h"
/* Render from the bank containing the constant arrays. */
void st_practice_panel(uint8_t art,uint8_t row) __banked {
    publish(drill+art,0u,row,0u,2u);
}
