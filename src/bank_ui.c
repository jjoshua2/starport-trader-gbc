/* Keep bank screens, amount editor and their artwork in roomy ROM bank18.
 * Original Bank.c rules remain in the existing backend. GPL-2.0-or-later.
 */
#pragma bank 18
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "bank_ui.h"
#include "bank_amount_preview.h"
#include "bank_rules.h"
#include "ui_colors.h"
#include "recovery.h"
#include "ui_input.h"
#ifndef ST_BANK_LEDGER_REFERENCE
#include <string.h>
#include "ui_text_row.h"
#endif

#ifdef ST_BANK_LEDGER_REFERENCE
/* Bounded decimal conversion: at most nine subtractions per place.
 * Shared by the hall and exact amount/coverage screens, full uint32_t. */
static uint8_t decimal_tiles(uint8_t *out,uint32_t value){
    static const uint32_t places[]={1000000000UL,100000000UL,10000000UL,
        1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,n=0u;
    for(i=0u;i<10u;i++){
        uint8_t digit=0u;
        uint32_t place=places[i];
        while(value>=place){value-=place;++digit;}
        if(digit||n||i==9u)out[n++]=(uint8_t)('0'-' '+digit);
    }
    return n;
}
static void amount(uint32_t value){
    uint8_t tiles[10],n=decimal_tiles(tiles,value),i;
    for(i=0u;i<n;i++)putchar(tiles[i]+' ');
}
#endif
/* Exact complete numeric field, including padding to erase old digits.
 * On partial edits, the existing row attributes and artwork stay intact. */
static void bank_field_suffix(uint8_t row,const char *label,uint32_t value,const char *suffix,uint8_t clear){
#ifdef ST_BANK_LEDGER_REFERENCE
    if(clear)fill_bkg_rect(0,row,20u,1u,0u);
    gotoxy(0,row);printf("%s",label);amount(value);
    if(suffix)printf("%s",suffix);
#else
    uint8_t tiles[ST_TEXT_COLUMNS]={0},pos;
    (void)clear;
    pos=st_text_u32(tiles,st_text_append(tiles,0u,label),value);
    if(suffix)st_text_append(tiles,pos,suffix);
    set_bkg_tiles(0u,row,ST_TEXT_COLUMNS,1u,tiles);
#endif
}
static void bank_field(uint8_t row,const char *label,uint32_t value,uint8_t clear){
    bank_field_suffix(row,label,value,0,clear);
}
void st_finance_begin(const char *world) __banked;
void st_finance_hall(const char *world) __banked;
#ifdef ST_BANK_MEDIUM_HEADINGS
void st_finance_medium_heading(const char *label) __banked;
#endif

/* Both account columns share exact right-aligned numeric fields.
 * Keep the same renderer in the old ledger reference build; the A/B
 * optimization benchmark must compare identical visible layouts. */
static void balance_row(uint8_t y,const char *label,uint32_t value){
    uint8_t row[20]={0},digits[20],n,i=0;
    while(*label && i<10u)row[i++]=(uint8_t)(*label++-' ');
#ifdef ST_BANK_LEDGER_REFERENCE
    n=decimal_tiles(digits,value);
#else
    n=st_text_u32(digits,0u,value);
#endif
    for(i=0u;i<n;i++)row[20u-n+i]=digits[i];
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,y,20u,1u,row);
}
static uint8_t debt_role(uint32_t debt){
    return debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:debt?ST_UI_CAUTION:ST_UI_GOOD;
}
static void balances(const STGame *g){
    gotoxy(0,4);printf("CURRENT BALANCE");
    balance_row(5u,"Credits:",g->credits);
    balance_row(6u,"Debt:",g->debt);
    st_ui_color_row(5u,ST_UI_INFO);
    st_ui_color_row(6u,debt_role(g->debt));
}
static void bank_preview(const STGame *g,const STBankAmount *edit){
    STBankAmountPreview p=st_bank_amount_preview(g->credits,g->debt,edit->amount,edit->limit,edit->repay);
    STBank scratch={0};
    balance_row(8u,"Credits:",p.credits);
    balance_row(9u,"Debt:",p.debt);
    st_ui_color_row(8u,ST_UI_INFO);
    st_ui_color_row(9u,debt_role(p.debt));
    if(p.debt>ST_BANK_MAX_DEBT_FOR_TRAVEL){
        fill_bkg_rect(0u,13u,20u,1u,0u);
        gotoxy(0u,13u);printf("BUY/WARP BLOCKED");
        st_ui_color_row(13u,ST_UI_DANGER);
    }else{
        /* Use the exact interest rule on a disposable snapshot. No
         * crew/insurance or route-specific fees are included. */
        scratch.credits=p.credits;scratch.debt=p.debt;
        balance_row(13u,"Int./warp:",st_bank_interest(&scratch));
        st_ui_color_row(13u,p.debt?ST_UI_CAUTION:ST_UI_INFO);
    }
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
void st_bank_edit_key(const STGame *g,STBankAmount *edit,uint8_t key) ST_GAME_BANKED {
    uint32_t previous_amount=edit->amount,previous_step=edit->step;
    if(key & J_SELECT)edit->amount=edit->amount==edit->limit?0UL:edit->limit;
    else if(key & J_LEFT){if(edit->step>1UL)edit->step/=10UL;}
    else if(key & J_RIGHT){if(edit->step<10000000UL)edit->step*=10UL;}
    else if(key & (J_UP|J_DOWN))
        edit->amount=st_ui_amount(edit->amount,edit->limit,edit->step,(uint8_t)((key & J_UP)!=0u));
    if(edit->amount!=previous_amount){bank_field(10u,"Amount: ",edit->amount,1u);bank_preview(g,edit);}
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
/* Publish only the reserved text cells, keeping the side rails untouched.
 * Batch literal and decimal glyphs rather than waiting per printf glyph. */
static uint8_t hall_label(uint8_t *tiles,const char *label){
    uint8_t n=0u;
    while(n<18u && *label)tiles[n++]=(uint8_t)(*label++-' ');
    return n;
}
static void hall_text(uint8_t row,const char *label){
    uint8_t tiles[18],n=hall_label(tiles,label);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,row,n,1u,tiles);
}
#ifdef ST_BANK_LEDGER_REFERENCE
static void hall_amount(uint8_t row,const char *label,uint32_t value){
    uint8_t tiles[18]={0},digits[10],n,i,x;
    /* Fixed labels occupy at most eight cells. Right-align even the full
     * uint32_t value in the remaining cells; no truncation or wrapping. */
    hall_label(tiles,label);
    n=decimal_tiles(digits,value);
    x=18u-n;
    for(i=0u;i<n;i++)tiles[x+i]=digits[i];
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,row,18u,1u,tiles);
}
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_hall(st_system_names[g->current]);
    hall_amount(8u,"Credits:",g->credits);
    hall_amount(9u,"Debt:",g->debt);
    hall_amount(10u,"Loan:",st_game_available_loan(g));
    hall_text(11u,"Debt: 10% / warp");
    /* A zero balance already says there is no debt. Use the empty
     * line to separate the ledger from controls; retain every warning. */
    if(g->debt)hall_text(12u,g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?"BUY/WARP BLOCKED":"Buy/warp max: 100k");
    hall_text(13u,"UP:LOAN DN:REPAY");
    hall_text(14u,"A:+500 SEL:-500");
    hall_text(15u,"RIGHT: COVERAGE");
    hall_text(16u,"B:BACK START:SAVE");
    if(feedback==1u)hall_text(17u,"Loan received");
    if(feedback==2u)hall_text(17u,"Debt repaid");
    if(feedback==3u)hall_text(17u,"NO FUNDS / LIMIT");
    hall_color(8u,ST_UI_INFO);
    hall_color(9u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
    hall_color(10u,ST_UI_INFO);
    if(g->debt)hall_color(12u,g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?ST_UI_DANGER:ST_UI_INFO);
    hall_color(13u,ST_UI_HEADING);
    hall_color(15u,ST_UI_HEADING);
    hall_color(16u,ST_UI_INFO);
    if(feedback)hall_color(17u,feedback==3u?ST_UI_DANGER:ST_UI_GOOD);
}
#else
/* Right-aligned account fields use the same bounded formatter as trades.
 * Use a full 20-byte scratch for the shared formatter; the destination
 * is exactly 18 cells, with eight fixed label cells and up to ten digits. */
static void hall_amount_tiles(uint8_t *tiles,const char *label,uint32_t value){
    uint8_t digits[ST_TEXT_COLUMNS],n=st_text_u32(digits,0u,value);
    memset(tiles,0,18u);
    hall_label(tiles,label);
    memcpy(tiles+18u-n,digits,n);
}
static void hall_replace_text(uint8_t row,const char *label){
    uint8_t tiles[18]={0};
    hall_label(tiles,label);
    set_bkg_tiles(1u,row,18u,1u,tiles);
}
/* Only the five changing ledger rows need publication after a quick
 * transaction. No art upload, global clear or palette replacement.
 * Call only when already on the same hall; all actual page transitions
 * still go through st_draw_bank and its full ownership setup. */
void st_refresh_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    uint8_t ledger[3u*18u];
    hall_amount_tiles(ledger,"Credits:",g->credits);
    hall_amount_tiles(ledger+18u,"Debt:",g->debt);
    hall_amount_tiles(ledger+36u,"Loan:",st_game_available_loan(g));
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,8u,18u,3u,ledger);
    hall_replace_text(12u,g->debt?(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?"BUY/WARP BLOCKED":"Buy/warp max: 100k"):"");
    hall_replace_text(17u,feedback==1u?"Loan received":feedback==2u?"Debt repaid":feedback==3u?"NO FUNDS / LIMIT":"");
    hall_color(8u,ST_UI_INFO);
    hall_color(9u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
    hall_color(10u,ST_UI_INFO);
    hall_color(12u,g->debt?(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?ST_UI_DANGER:ST_UI_INFO):0u);
    hall_color(17u,feedback?(feedback==3u?ST_UI_DANGER:ST_UI_GOOD):0u);
}
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_hall(st_system_names[g->current]);
    hall_text(11u,"Debt: 10% / warp");
    hall_text(13u,"UP:LOAN DN:REPAY");
    hall_text(14u,"A:+500 SEL:-500");
    hall_text(15u,"RIGHT: COVERAGE");
    hall_text(16u,"B:BACK START:SAVE");
    hall_color(13u,ST_UI_HEADING);
    hall_color(15u,ST_UI_HEADING);
    hall_color(16u,ST_UI_INFO);
    st_refresh_bank(g,feedback);
}
#endif
void st_draw_bank_amount(const STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    st_finance_begin(st_system_names[g->current]);
#ifdef ST_BANK_MEDIUM_HEADINGS
    st_finance_medium_heading(edit->repay?"REPAY DEBT":"BORROW CREDITS");
#else
    gotoxy(0,3);printf(edit->repay?"REPAY DEBT":"BORROW CREDITS");
#endif
    balances(g);
    gotoxy(0,7);printf("AFTER CONFIRM");
    bank_preview(g,edit);
    bank_field(10u,"Amount: ",edit->amount,0u);
    bank_field(11u,"Maximum: ",edit->limit,0u);
    bank_field(12u,"Step: ",edit->step,0u);
    gotoxy(0,14);printf("UP/DN: +/- STEP");
    gotoxy(0,15);printf("L/R: STEP SIZE");
    gotoxy(0,16);printf("SEL: MAX / ZERO");
    st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,7u);
    st_ui_color_row(7u,ST_UI_HEADING);
    st_ui_color_row(10u,ST_UI_INFO);
    st_ui_color_row(11u,ST_UI_INFO);
    st_ui_color_row(12u,ST_UI_INFO);
}

/* Keep insurance display with the other infrequent bank screens. */
void st_draw_coverage(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_begin(st_system_names[g->current]);
#ifdef ST_BANK_MEDIUM_HEADINGS
    st_finance_medium_heading("SHIP COVERAGE");
#else
    gotoxy(0,3);printf("SHIP COVERAGE");
#endif
    gotoxy(0,4);printf(g->services.escape_pod?"Pod saves captain":"No pod: death final");
    gotoxy(0,5);printf("Escape pod: %s",g->services.escape_pod ? "READY" : "NONE");
    gotoxy(0,6);printf("Policy: %s",g->services.insurance ? "ACTIVE" : "OFF");
    gotoxy(0,7);printf("RECOVERY TERMS");
    gotoxy(0,8);
    if(g->services.escape_pod){
        if(g->services.insurance){
            bank_field_suffix(8u,"Premium: ",st_recovery_premium(g)," cr",0u);
            gotoxy(0,9);printf("Charged per warp");
            gotoxy(0,10);printf("Cover: ship value");
        }else{
            printf("Flea costs 500 cr");
            gotoxy(0,9);printf("Policy pays value");
            gotoxy(0,10);printf("No cargo insurance");
        }
    }else{
        bank_field_suffix(8u,"Pod cost: ",ST_ESCAPE_POD_COST," cr",0u);
        gotoxy(0,9);printf("Pod saves captain");
        gotoxy(0,10);printf("Policy requires pod");
    }
    gotoxy(0,11);printf("New Flea; cargo lost");
    bank_field(12u,"Cash: ",g->credits,0u);
    if(feedback==ST_TRADE_NO_FUNDS){gotoxy(0,13);printf("NOT ENOUGH CREDITS");}
    else if(feedback==ST_TRADE_UNAVAILABLE){gotoxy(0,13);printf("NOT SOLD HERE");}
    bank_field(14u,"Fees paid ",g->services.fees_paid,0u);
    gotoxy(0,15);
    if(!g->services.escape_pod)printf("A: INSTALL POD");
    else printf("A: %s POLICY",g->services.insurance ? "CANCEL" : "ENABLE");
    gotoxy(0,16);printf("Rescue: 500cr +3d");
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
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
