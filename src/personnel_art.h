#ifndef ST_PERSONNEL_ART_H
#define ST_PERSONNEL_ART_H
#include <stdint.h>
void st_personnel_draw_portrait(uint8_t id) __banked;
void st_personnel_draw_berths(uint8_t row,uint8_t used,uint8_t cap,uint8_t palette) __banked;
void st_personnel_load_roles(void) __banked;
void st_personnel_load_rule(void) __banked;
#endif
