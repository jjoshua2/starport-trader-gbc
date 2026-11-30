#ifndef STARPORT_MAIN_GAME_H
#define STARPORT_MAIN_GAME_H
#ifdef __SDCC
#define ST_MAIN_BANKED __banked
#else
#define ST_MAIN_BANKED
#endif
void st_main_loop(void) ST_MAIN_BANKED;
#endif
