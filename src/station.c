/* Console vignettes. BG1 10..92 leaves the academy badges,
 * finance insignia and medium headings resident. GPL-2.0-or-later. */
#pragma bank 31 /* Shared renderer bank. Leave room for the compact newspaper in bank 12. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "approach.h"
#include "panel_draw.h"
#include "station_tiles.h"
void st_panel(uint8_t kind,uint8_t row) __banked {
    const Strip *s=station+kind;
    uint8_t x=kind==ST_BUTTONS?6u:kind==ST_SWITCHES?10u:0u;
    /* Ten objectives in the review game fill the last scenery row. */
    uint8_t rows=kind==ST_TRACKER?15u-row:s->height;
    if(rows)publish(s,x,row,10u,rows);
}
