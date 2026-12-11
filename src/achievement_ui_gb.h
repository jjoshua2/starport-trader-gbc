/* GBC renderer for the shared achievement controller. GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_UI_GB_H
#define ST_ACHIEVEMENT_UI_GB_H
#include "achievement_ui.h"
/* Claim the page-local font, palettes and icons once per browser entry. */
void st_ach_gb_begin(const STAchUI *ui,const STAchView *view) ST_ACH_UI_BANKED;
void st_ach_gb_draw(const STAchUI *ui,const STAchView *view) ST_ACH_UI_BANKED;
/* Caller owns a text-only safe region and redraws the prior screen on
 * expiry/cancel. Never use over a confirmation, animation or combat. */
uint8_t st_ach_gb_toast(const STAchToast *toast,const STAchView *view,uint8_t top) ST_ACH_UI_BANKED;
#endif
