/* GPL-2.0-or-later. */
#ifndef ST_DOCK_HULL_H
#define ST_DOCK_HULL_H
#include <stdint.h>
void st_upload_dock_hull(uint8_t ship_type,uint16_t hull,uint16_t maximum) __banked;
/* Scene-local damage effects; no gameplay or saved state. */
void st_dock_fire_begin(uint8_t ship,uint16_t hull,uint16_t maximum,uint8_t reduced) __banked;
void st_dock_fire_clear(void) __banked;
void st_dock_fire_tick(void) __banked;
void st_dock_activity(uint8_t tech,uint8_t elapsed) __banked;
#endif
