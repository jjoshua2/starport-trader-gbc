/* Native 20x18 achievement skin, shared by GBC and host tile preview. */
#ifndef ST_ACHIEVEMENT_SKIN_H
#define ST_ACHIEVEMENT_SKIN_H
#include "achievement_ui.h"
enum { ACH_BODY,ACH_HEADER,ACH_SELECTED,ACH_EARNED,ACH_GOLD,ACH_MUTED,ACH_RULE,ACH_TOAST };
enum { ACH_TROPHY=96,ACH_ROCKET,ACH_COINS,ACH_PLANET,ACH_SWORDS,ACH_MEDAL,ACH_STAR,ACH_SEARCH,
       ACH_CURSOR,ACH_CHECK,ACH_BOX,ACH_A,ACH_B,ACH_LINE,ACH_BAR_LEFT,ACH_BAR_RIGHT,ACH_BAR_0,
       ACH_BAR_8=ACH_BAR_0+8,ACH_QUESTION,ACH_NEW,ACH_ICON_END,
       ACH_BADGE_FIRST=181,ACH_BADGE_END=190 };
extern const uint16_t st_ach_skin_palettes[8][4];
/* Catalog ID, or ST_ACH_COUNT for an unearned secret/invalid selection.
 * The mystery sentinel must not reveal an individual secret's artwork. */
uint8_t st_ach_skin_badge(const STAchUI *u,const STAchView *v) ST_ACH_UI_BANKED;
void st_ach_badge_tile(uint8_t badge,uint8_t tile,uint8_t out[16]) ST_ACH_UI_BANKED;
void st_ach_skin_row(const STAchUI *u,const STAchView *v,uint8_t row,uint8_t tiles[20],uint8_t attrs[20]) ST_ACH_UI_BANKED;
void st_ach_skin_toast(const STAchToast *toast,const STAchView *v,uint8_t row,uint8_t tiles[20],uint8_t attrs[20]) ST_ACH_UI_BANKED;
void st_ach_skin_tile(uint8_t tile,uint8_t badge,uint8_t out[16]) ST_ACH_UI_BANKED;
#endif
