/* Achievement-enabled game integration (review build). GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_LIVE_H
#define ST_ACHIEVEMENT_LIVE_H
#include "save_codec.h"
#include "achievement_ui.h"
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_ach_live_load(STGame *g) ST_ACH_BANKED;
void st_ach_live_start(void) ST_ACH_BANKED;
uint8_t st_ach_live_save(const STGame *g,const STHighScores *scores) ST_ACH_BANKED;
uint8_t st_ach_live_trade(STGame *g,uint8_t good,uint16_t quantity,uint8_t sell) ST_ACH_BANKED;
uint8_t st_ach_live_training(void) ST_ACH_BANKED;
void st_ach_live_view(STAchView *view,const STGame *g) ST_ACH_BANKED;
void st_ach_live_browse(const STGame *g) ST_ACH_BANKED;
/* Quiet-time notification controller. No SRAM or game mutation per frame.
 * Only the displayed, durably earned batch is eligible for acknowledgment. */
#define ST_ACH_NOTICE_QUIET 30u
typedef struct { STAchToast toast; uint8_t quiet; } STAchNotice;
enum { ST_ACH_NOTICE_NONE, ST_ACH_NOTICE_SHOW, ST_ACH_NOTICE_RESTORE, ST_ACH_NOTICE_ACK };
uint8_t st_ach_live_notice_step(STAchNotice *notice,STAchView *view,uint8_t safe) ST_ACH_BANKED;
/* Full-scene landed port only; restore the HUD before dispatching input.
 * Returns one when a completed batch requires the normal dirty-save timer. */
uint8_t st_ach_live_notice_gb(const STGame *g,uint8_t safe) ST_ACH_BANKED;
#endif
#endif
