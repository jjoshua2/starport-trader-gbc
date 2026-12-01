#ifndef ST_UI_FONT_H
#define ST_UI_FONT_H
#include <stdint.h>
void st_load_ui_font(void) __banked;
void st_ui_heading_caps(uint8_t x,uint8_t row,uint8_t length,uint8_t role) __banked;
#endif
