/* Screen-local CGB text accents. GPL-2.0-or-later. */
#ifndef ST_UI_COLORS_H
#define ST_UI_COLORS_H
#include <stdint.h>
/* Shared text colors are for text-only pages; custom art pages may
 * claim cleanup ownership and load their own palettes instead. */
enum { ST_UI_HEADING=1, ST_UI_INFO, ST_UI_GOOD, ST_UI_CAUTION, ST_UI_DANGER };
/* Ordinary fixed-screen clear; retain full console fallback. */
void st_ui_clear_screen(void) __banked;
void st_ui_colors_claim(void) __banked;
void st_ui_colors_begin(uint8_t dark) __banked;
void st_ui_color_row(uint8_t row,uint8_t role) __banked;
void st_ui_colors_clear(void) __banked;
void st_ui_footer_color(uint8_t slot) __banked;
/* Publish a full bottom row without the console's last-cell scroll.
 * Caller ROM literals are accessible because this helper is fixed-bank. */
void st_ui_footer_text(const char *text) __nonbanked;
#endif
