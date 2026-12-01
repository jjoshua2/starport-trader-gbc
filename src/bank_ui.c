/* Keep the bank screens and 32-bit amount editing out of the crowded
 * controller bank (5); the finance art initializer is in bank 9.
 * Original Bank.c rules remain in the existing backend. GPL-2.0-or-later.
 */
#pragma bank 2
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "bank_ui.h"
#include "bank_rules.h"
#include "ui_colors.h"
#include "recovery.h"
#include "ui_input.h"

static void amount(uint32_t value){
    char digits[11];
    uint8_t i=0u;
    do{digits[i++]=(char)('0'+value%10UL);value/=10UL;}while(value);
    while(i)putchar(digits[--i]);
}
void st_finance_begin(void) __banked;
void st_finance_hall(void) __banked;

static void balances(const STGame *g){
    gotoxy(0,4);printf("ACCOUNT BALANCE");
    gotoxy(0,5);printf("Credits: ");amount(g->credits);
    gotoxy(0,6);printf("Debt: ");amount(g->debt);
    st_ui_color_row(5u,ST_UI_INFO);
    st_ui_color_row(6u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
}
uint8_t st_bank_edit_open(const STGame *g,STBankAmount *edit,uint8_t repay) ST_GAME_BANKED {
    uint32_t cash=repay?g->credits:ST_MAX_CREDITS-g->credits;
    edit->repay=repay;
    edit->limit=repay?g->debt:st_game_available_loan(g);
    if(edit->limit>cash)edit->limit=cash;
    edit->amount=edit->limit<500UL?edit->limit:500UL;
    edit->step=100UL;
    return edit->limit!=0UL;
}
static void bank_field(uint8_t row,const char *label,uint32_t value,uint8_t clear){
    if(clear)fill_bkg_rect(0,row,20u,1u,0u);
    gotoxy(0,row);printf("%s",label);amount(value);
}
void st_bank_edit_key(STBankAmount *edit,uint8_t key) ST_GAME_BANKED {
    uint32_t previous_amount=edit->amount,previous_step=edit->step;
    if(key & J_SELECT)edit->amount=edit->amount==edit->limit?0UL:edit->limit;
    else if(key & J_LEFT){if(edit->step>1UL)edit->step/=10UL;}
    else if(key & J_RIGHT){if(edit->step<10000000UL)edit->step*=10UL;}
    else if(key & (J_UP|J_DOWN))
        edit->amount=st_ui_amount(edit->amount,edit->limit,edit->step,(uint8_t)((key & J_UP)!=0u));
    if(edit->amount!=previous_amount)bank_field(10u,"Amount: ",edit->amount,1u);
    if(edit->step!=previous_step)bank_field(12u,"Step: ",edit->step,1u);
}
uint8_t st_bank_edit_commit(STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    uint32_t changed=edit->repay?st_game_repay(g,edit->amount):st_game_borrow(g,edit->amount);
    return changed?(edit->repay?2u:1u):0u;
}
/* The main bank is an illustrated location, not a second menu step.
 * Only the existing amount/coverage pages retain their dense layout. */
static void hall_color(uint8_t row,uint8_t role){
    fill_bkg_rect_attributes(1u,row,18u,1u,role);
    VBK_REG=VBK_TILES;
}
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_hall();
    gotoxy(1u,8u);printf("Credits: ");amount(g->credits);
    gotoxy(1u,9u);printf("Debt: ");amount(g->debt);
    gotoxy(1u,10u);printf("Loan: ");amount(st_game_available_loan(g));
    gotoxy(1u,11u);printf("Debt: 10%% / warp");
    gotoxy(1u,12u);
    if(g->debt)printf(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?"BUY/WARP BLOCKED":"Buy/warp max: 100k");
    else printf("No debt");
    gotoxy(1u,13u);printf("UP:LOAN DN:REPAY");
    gotoxy(1u,14u);printf("A:+500 SEL:-500");
    gotoxy(1u,15u);printf("RIGHT: COVERAGE");
    gotoxy(1u,16u);printf("B:BACK START:SAVE");
    gotoxy(1u,17u);
    if(feedback==1u)printf("Loan received");
    if(feedback==2u)printf("Debt repaid");
    if(feedback==3u)printf("NO FUNDS / LIMIT");
    hall_color(8u,ST_UI_INFO);
    hall_color(9u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
    hall_color(10u,ST_UI_INFO);
    hall_color(12u,g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?ST_UI_DANGER:ST_UI_INFO);
    hall_color(13u,ST_UI_HEADING);
    hall_color(15u,ST_UI_HEADING);
    hall_color(16u,ST_UI_INFO);
    if(feedback)hall_color(17u,feedback==3u?ST_UI_DANGER:ST_UI_GOOD);
}
void st_draw_bank_amount(const STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    st_finance_begin();
    gotoxy(0,3);printf(edit->repay?"REPAY DEBT":"BORROW CREDITS");
    balances(g);
    gotoxy(0,8);printf("Maximum: ");amount(edit->limit);
    gotoxy(0,9);printf(edit->repay?"PROPOSED PAYMENT":"PROPOSED LOAN");
    bank_field(10u,"Amount: ",edit->amount,0u);
    bank_field(12u,"Step: ",edit->step,0u);
    gotoxy(0,14);printf("UP/DN: +/- STEP");
    gotoxy(0,15);printf("L/R: STEP SIZE");
    gotoxy(0,16);printf("SEL: MAX / ZERO");
    gotoxy(0,17);printf("A: OK  B: CANCEL");
    st_ui_color_row(8u,ST_UI_INFO);
    st_ui_color_row(9u,ST_UI_HEADING);
    st_ui_color_row(10u,ST_UI_INFO);
    st_ui_color_row(12u,ST_UI_INFO);
}

/* Keep insurance display with the other infrequent bank screens. */
void st_draw_coverage(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_begin();
    gotoxy(0,3);printf("SHIP COVERAGE");
    gotoxy(0,4);printf(g->services.escape_pod?"Pod saves captain":"No pod: death final");
    gotoxy(0,5);printf("Escape pod: %s",g->services.escape_pod ? "READY" : "NONE");
    gotoxy(0,6);printf("Policy: %s",g->services.insurance ? "ACTIVE" : "OFF");
    gotoxy(0,7);printf("RECOVERY TERMS");
    gotoxy(0,8);
    if(g->services.escape_pod){
        if(g->services.insurance){
            printf("Premium: ");amount(st_recovery_premium(g));printf(" cr");
            gotoxy(0,9);printf("Charged per warp");
            gotoxy(0,10);printf("Cover: ship value");
        }else{
            printf("Flea costs 500 cr");
            gotoxy(0,9);printf("Policy pays value");
            gotoxy(0,10);printf("No cargo insurance");
        }
    }else{
        printf("Pod cost: ");amount(ST_ESCAPE_POD_COST);printf(" cr");
        gotoxy(0,9);printf("Pod saves captain");
        gotoxy(0,10);printf("Policy requires pod");
    }
    gotoxy(0,11);printf("New Flea; cargo lost");
    gotoxy(0,12);printf("Cash: ");amount(g->credits);
    if(feedback==ST_TRADE_NO_FUNDS){gotoxy(0,13);printf("NOT ENOUGH CREDITS");}
    else if(feedback==ST_TRADE_UNAVAILABLE){gotoxy(0,13);printf("NOT SOLD HERE");}
    gotoxy(0,14);printf("Fees paid ");amount(g->services.fees_paid);
    gotoxy(0,15);
    if(!g->services.escape_pod)printf("A: INSTALL POD");
    else printf("A: %s POLICY",g->services.insurance ? "CANCEL" : "ENABLE");
    gotoxy(0,16);printf("Rescue: 500cr +3d");
    gotoxy(0,17);printf("B: BANK");
    st_ui_color_row(4u,g->services.escape_pod?ST_UI_INFO:ST_UI_CAUTION);
    st_ui_color_row(7u,ST_UI_HEADING);
    st_ui_color_row(11u,ST_UI_CAUTION);
    st_ui_color_row(15u,ST_UI_HEADING);
    st_ui_color_row(5u,g->services.escape_pod?ST_UI_GOOD:ST_UI_CAUTION);
    st_ui_color_row(6u,g->services.insurance?ST_UI_GOOD:ST_UI_CAUTION);
    st_ui_color_row(12u,ST_UI_INFO);
    if(feedback==ST_TRADE_NO_FUNDS || feedback==ST_TRADE_UNAVAILABLE)
        st_ui_color_row(13u,ST_UI_DANGER);
}
