/* Controller bank amount editor; no persistent state. GPL-2.0-or-later. */
#ifndef ST_BANK_UI_H
#define ST_BANK_UI_H
#include "game.h"
typedef struct {
    uint32_t amount,limit,step;
    uint8_t repay;
} STBankAmount;
/* UI-only receipt identity; never stored in the career or save format. */
enum {
    ST_BANK_FEEDBACK_NONE,ST_BANK_FEEDBACK_LOAN,ST_BANK_FEEDBACK_REPAID,
    ST_BANK_FEEDBACK_NO_LOAN,ST_BANK_FEEDBACK_NO_REPAY
};
uint8_t st_bank_edit_open(const STGame *g,STBankAmount *edit,uint8_t repay) ST_GAME_BANKED;
void st_bank_edit_key(const STGame *g,STBankAmount *edit,uint8_t key) ST_GAME_BANKED;
uint8_t st_bank_edit_commit(STGame *g,const STBankAmount *edit) ST_GAME_BANKED;
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED;
#ifndef ST_BANK_LEDGER_REFERENCE
/* Only while the complete bank hall is already displayed. */
void st_refresh_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED;
#endif
void st_draw_bank_amount(const STGame *g,const STBankAmount *edit) ST_GAME_BANKED;
void st_draw_coverage(const STGame *g,uint8_t feedback) ST_GAME_BANKED;
#endif
