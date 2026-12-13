#ifndef ST_PRACTICE_HOST_GB_H
#define ST_PRACTICE_HOST_GB_H
#include <stdint.h>
#define __banked
#define J_RIGHT 1u
#define J_LEFT 2u
#define J_UP 4u
#define J_DOWN 8u
#define J_A 16u
#define J_B 32u
#define J_SELECT 64u
#define J_START 128u
static uint16_t sys_time;
static uint8_t mock_keys;
static inline uint8_t joypad(void){return mock_keys;}
#endif
