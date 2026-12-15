/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_FRONTIER_UI_H
#define ST_FRONTIER_UI_H
#include "frontier.h"
#include "main_screen.h"
#define PAGE_FRONTIER 56u
#define PAGE_CHARTERS 57u
#define PAGE_NEW_GAME 58u
#define SETUP_FRONTIER 6u
enum { FD_STORY, FD_MAP, FD_MARKET, FD_BOARD, FD_SHOP, FD_NEWS, FD_COUNT };
enum { FD_PASS, FD_DRAW, FD_SAVE, FD_FINISH };
enum { FC_FLY=32, FC_JOB, FC_BUY, FC_SELL, FC_INSTALL, FC_FINISH, FC_CONTINUE, FC_REPAIR };
typedef struct {
    uint8_t tab,cursor,confirm,message,chosen,return_page,sell,plus,preferred;
    uint8_t good,quantity;
    STFrontierRecord preview;
} STFrontDesk;
extern STFrontDesk st_desk;
uint8_t st_choose_career(void) ST_GAME_BANKED;
uint8_t st_front_key(uint8_t key) ST_GAME_BANKED;
enum { FD_NO_SERVICE=32, FD_HULL_FULL, FD_NEED_WATER, FD_NEED_FOOD, FD_GO_HAVEN,
       FD_GO_VALE, FD_GO_CAIRN, FD_COMMIT_FIRST, FD_NEED_RESCUE, FD_SEALED,
       FD_NEED_ARRAY, FD_NEED_CRADLE, FD_NEED_RIG, FD_NEED_BAY, FD_NEED_FOUR,
       FD_NEED_CONSENT, FD_NEED_ALLY };
uint8_t st_front_block(void) ST_GAME_BANKED;
void st_front_summary(void) ST_GAME_BANKED;
void st_front_draw(void) ST_GAME_BANKED;
uint8_t st_front_launch(void) ST_GAME_BANKED;
void st_front_resume(void) ST_GAME_BANKED;
uint8_t st_front_choices(uint8_t index) ST_GAME_BANKED;
enum { FG_CLASSIC, FG_PLUS, FG_PATH, FG_LIFE, FG_SILENT, FG_SHIELD, FG_DAWN, FG_LOSS };
void st_front_gallery(uint8_t plate) ST_GAME_BANKED;
void st_front_banner(uint8_t style,uint8_t rival) ST_GAME_BANKED;
void st_front_lanes(uint8_t known,uint8_t closed) ST_GAME_BANKED;
void st_front_hint(void) ST_GAME_BANKED;
#endif
