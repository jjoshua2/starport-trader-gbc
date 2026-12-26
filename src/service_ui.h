#ifndef ST_SERVICE_UI_H
#define ST_SERVICE_UI_H
#include "service_quote.h"
/* Keep legacy menu rows unchanged; insert quick service in spare row 12. */
static const uint8_t st_hub_rows[]={7u,9u,11u,12u,13u,15u};
/* Distinct, explicitly proven VRAM ownership hints; never saved. */
#define ST_HUB_RETAIN_SCENE 1u
#define ST_HUB_RETAIN_EMPHASIS 2u
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t retained) ST_GAME_BANKED;
extern uint8_t st_hub_notice_frames;
void st_hub_launch_hint(void) ST_GAME_BANKED;
void st_clear_hub_notice(void) ST_GAME_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
/* Restore only the full terminal's three status rows after a notice. */
void st_restore_hub_header(const STGame *g) ST_GAME_BANKED;
#endif
void st_move_hub_cursor(uint8_t previous,uint8_t selected) ST_GAME_BANKED;
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED;
#ifndef ST_SERVICE_REDRAW_REFERENCE
void st_refresh_service(const STGame *g,uint8_t choice,uint8_t serviced,uint8_t changed) ST_GAME_BANKED;
void st_refresh_shipyard(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED;
#endif
#if defined(ST_ALWAYS_DOUBLE_SPEED) && !defined(ST_VOYAGE_AMOUNT_REFERENCE)
void st_service_print_amount(uint32_t value) ST_GAME_BANKED;
#endif
#define ST_SHIPYARD_ACTION_COUNT 6u
/* BG1 patterns only. The live fuel quote starts at tile 233. */
#define ST_YARD_RETAIN_LOW 1u  /* 0..127, including the owned hull */
#define ST_YARD_RETAIN_HIGH 2u /* 128..232, shared controls */
void st_draw_shipyard_menu(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t item_total,uint8_t retained) ST_GAME_BANKED;
void st_draw_crew_contracts(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED;
void st_draw_dry_dock(uint8_t ship,uint8_t retained) ST_GAME_BANKED;
void st_move_shipyard(uint8_t old,uint8_t selected) ST_GAME_BANKED;
void st_draw_service_tip(const STGame *g,uint8_t yes) ST_GAME_BANKED;
void st_clear_service_tip(void) ST_GAME_BANKED;
#endif
