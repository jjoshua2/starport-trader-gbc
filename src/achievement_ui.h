/* Cartridge-facing read-only achievement browser and notification model.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_UI_H
#define ST_ACHIEVEMENT_UI_H
#include <stdint.h>
#include "achievement_catalog.h"
#ifdef __SDCC
#define ST_ACH_UI_BANKED __banked
#else
#define ST_ACH_UI_BANKED
#endif
#define ST_ACH_UI_ROWS 18u
#define ST_ACH_UI_COLS 20u
#define ST_ACH_UI_CATEGORIES 7u
#define ST_ACH_UI_PAGE 6u
#define ST_ACH_UI_TOAST_FRAMES 180u
/* Snapshot supplied by the selected profile; never requires a full STGame
 * or bank switch during rendering. Live values are meaningful only if active. */
typedef struct {
    uint8_t earned[ST_ACH_MASK_BYTES],acknowledged[ST_ACH_MASK_BYTES];
    uint16_t visited,pirates,margin,days,moon_wins;
    uint8_t ships,classic_clears,core_clears;
    /* profile_only describes the caller, not the selected save's status. */
    uint8_t slot,active,profile_only,difficulty,mode,budget,destroyed,large_ship;
} STAchView;
typedef struct { uint8_t screen,category,filter,cursor; } STAchUI;
typedef struct { uint8_t count,ids[2],frames,slot; } STAchToast;
enum { ST_ACH_UI_UP=4,ST_ACH_UI_DOWN=8,ST_ACH_UI_LEFT=2,ST_ACH_UI_RIGHT=1,
       ST_ACH_UI_A=16,ST_ACH_UI_B=32,ST_ACH_UI_SELECT=64 };
enum { ST_ACH_UI_STAY,ST_ACH_UI_REDRAW,ST_ACH_UI_EXIT };
enum { ST_ACH_UI_ALL,ST_ACH_UI_UNFINISHED,ST_ACH_UI_EARNED,ST_ACH_UI_NEW };
/* UI color roles match ui_colors.h: 0 default, 1 heading, 2 info,
 * 3 earned, 4 gold/caution, 5 danger. */
/* Copy an archived, already verified fact title into caller RAM. */
void st_ach_ui_fact_title(uint8_t id,char out[21]) ST_ACH_UI_BANKED;
void st_ach_ui_open(STAchUI *ui) ST_ACH_UI_BANKED;
uint8_t st_ach_ui_key(STAchUI *ui,const STAchView *v,uint8_t hit) ST_ACH_UI_BANKED;
uint8_t st_ach_ui_row(const STAchUI *ui,const STAchView *v,uint8_t row,char out[21]) ST_ACH_UI_BANKED;
uint8_t st_ach_ui_toast_start(STAchToast *toast,const STAchView *v,uint8_t safe) ST_ACH_UI_BANKED;
/* Tick exactly once per displayed VBlank. Unsafe/covered aborts without ack. */
uint8_t st_ach_ui_toast_tick(STAchToast *toast,uint8_t safe) ST_ACH_UI_BANKED;
/* Acknowledge only the completed, actually displayed titles in this batch. */
uint8_t st_ach_ui_toast_ack(STAchToast *toast,uint8_t slot,const uint8_t *earned,uint8_t *ack) ST_ACH_UI_BANKED;
uint8_t st_ach_ui_toast_row(const STAchToast *toast,const STAchView *v,uint8_t row,char out[21]) ST_ACH_UI_BANKED;
#endif
