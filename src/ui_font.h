#ifndef ST_UI_FONT_H
#define ST_UI_FONT_H
#include <stdint.h>
void st_load_ui_font(void) __banked;
#define ST_UI_EMPHASIS_BASE 128u
void st_ui_emphasis_load(void) __banked;
void st_ui_emphasize(uint8_t x,uint8_t row,uint8_t length) __banked;
#endif
