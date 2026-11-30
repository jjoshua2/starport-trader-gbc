/* Keep the bank screens and 32-bit amount editing out of the crowded
 * controller bank (5). Bank 2 has substantial free ROM space.
 * Original Bank.c rules remain in the existing backend. GPL-2.0-or-later.
 */
#pragma bank 2
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "bank_ui.h"
#include "ui_input.h"

static void amount(uint32_t value){
    char digits[11];
    uint8_t i=0u;
    do{digits[i++]=(char)('0'+value%10UL);value/=10UL;}while(value);
    while(i)putchar(digits[--i]);
}
static void balances(const STGame *g){
    gotoxy(0,5);printf("Credits: ");amount(g->credits);
    gotoxy(0,6);printf("Debt: ");amount(g->debt);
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
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    gotoxy(0,3);printf("GALACTIC BANK");
    balances(g);
    gotoxy(0,8);printf("Loan available:");
    gotoxy(0,9);amount(st_game_available_loan(g));
    gotoxy(0,10);printf("UP: LOAN DN: REPAY");
    gotoxy(0,11);printf("Debt: 10%% / warp");
    gotoxy(0,12);
    if(feedback==1u)printf("Loan received");
    if(feedback==2u)printf("Debt repaid");
    if(feedback==3u)printf("NO FUNDS / LIMIT");
    gotoxy(0,13);printf("RIGHT: COVERAGE");
    gotoxy(0,14);printf("A: BORROW 500");
    gotoxy(0,15);printf("SELECT: PAY 500");
    gotoxy(0,16);printf("B: BACK");
    gotoxy(0,17);printf("START: SAVE");
}
void st_draw_bank_amount(const STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    gotoxy(0,3);printf(edit->repay?"REPAY DEBT":"BORROW CREDITS");
    balances(g);
    gotoxy(0,8);printf("Maximum: ");amount(edit->limit);
    bank_field(10u,"Amount: ",edit->amount,0u);
    bank_field(12u,"Step: ",edit->step,0u);
    gotoxy(0,14);printf("UP/DN: +/- STEP");
    gotoxy(0,15);printf("L/R: STEP SIZE");
    gotoxy(0,16);printf("SEL: MAX / ZERO");
    gotoxy(0,17);printf("A: OK  B: CANCEL");
}
