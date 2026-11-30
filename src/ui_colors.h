/* Screen-local CGB text accents. GPL-2.0-or-later. */
#ifndef ST_UI_COLORS_H
#define ST_UI_COLORS_H
#include <stdint.h>
/* Only text-only screens opt in; never use over art-owned palettes. */
enum { ST_UI_HEADING=1, ST_UI_INFO, ST_UI_GOOD, ST_UI_CAUTION, ST_UI_DANGER };
void st_ui_colors_begin(uint8_t dark) __banked;
void st_ui_color_row(uint8_t row,uint8_t role) __banked;
void st_ui_colors_clear(void) __banked;
#endif
