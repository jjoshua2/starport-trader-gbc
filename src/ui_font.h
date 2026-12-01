#ifndef ST_UI_FONT_H
#define ST_UI_FONT_H
#include <stdint.h>
void st_load_ui_font(void) __banked;
void st_ui_heading_caps(uint8_t x,uint8_t row,uint8_t length,uint8_t role) __banked;
/* Bank hall reserves VRAM bank 1 tiles 0..93 for scene/rails.
 * Medium text is explicitly remapped into a disjoint tile range. */
#define ST_BANK_MEDIUM_FIRST 96u
#define ST_BANK_MEDIUM_SPACE 122u
#ifdef ST_BANK_MEDIUM_HEADINGS
void st_ui_load_bank_medium_caps(void) __banked;
#endif
#ifdef ST_STORY_MEDIUM_HEADINGS
#define ST_STORY_MEDIUM_FIRST 200u
/* label must point to fixed memory (normally caller's stack). */
void st_ui_story_heading_ram(uint8_t row,const char *label,uint8_t role) __banked;
#ifdef ST_WIDE_JAREK_OFFER
void st_ui_load_story_medium_caps(void) __banked;
#endif
#endif
#endif
