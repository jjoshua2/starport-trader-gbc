/* Keep bank screens, amount editor and their artwork in roomy ROM bank18.
 * Original Bank.c rules remain in the existing backend. GPL-2.0-or-later.
 */
#pragma bank 18
#include "ui_controls.h"
#include "console_art.h"
#include "cinematic.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "bank_ui.h"
#include "bank_rules.h"
#include "ui_colors.h"
#include "approach.h"
#include "recovery.h"
#include "ui_input.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#define st_game_repay st_ach_live_repay
#endif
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

static void balances(const STGame *g){
    gotoxy(0,4);printf("CURRENT BALANCE");
    bank_field(5u,"Credits: ",g->credits,0u);
    bank_field(6u,"Debt: ",g->debt,0u);
    st_ui_color_row(5u,ST_UI_INFO);
    st_ui_color_row(6u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
}
uint8_t st_bank_edit_open(const STGame *g,STBankAmount *edit,uint8_t repay) ST_GAME_BANKED {
    edit->repay=repay;
    edit->limit=repay?g->debt:st_game_available_loan(g);
    if(repay && edit->limit>g->credits)edit->limit=g->credits;
    edit->amount=edit->limit<500UL?edit->limit:500UL;
    edit->step=100UL;
    return edit->limit!=0UL;
}
/* The editor clamps each proposal to the actual loan/repayment limit.
 * Interest belongs to the next voyage, not the transaction. */
static void proposal(const STGame *g,const STBankAmount *edit,uint8_t clear){
    uint32_t amount=edit->amount;
    uint32_t debt=edit->repay?g->debt-amount:g->debt+amount;
    bank_field(10u,"Amount: ",amount,clear);
    gotoxy(0,11);printf(!amount?"NO CHANGE    ":edit->repay?"AFTER PAYMENT":"AFTER LOAN");
    bank_field(12u,"Credits: ",edit->repay?g->credits-amount:g->credits+amount,clear);
    bank_field(13u,"Debt: ",debt,clear);
    st_ui_color_row(13u,debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:debt?ST_UI_CAUTION:ST_UI_GOOD);
}
void st_bank_edit_key(const STGame *g,STBankAmount *edit,uint8_t key) ST_GAME_BANKED {
    uint32_t previous_amount=edit->amount,previous_step=edit->step;
    if(key & J_SELECT)edit->amount=edit->amount==edit->limit?0UL:edit->limit;
    else if(key & J_LEFT){if(edit->step>1UL)edit->step/=10UL;}
    else if(key & J_RIGHT){if(edit->step<10000000UL)edit->step*=10UL;}
    else if(key & (J_UP|J_DOWN))
        edit->amount=st_ui_amount(edit->amount,edit->limit,edit->step,(uint8_t)((key & J_UP)!=0u));
    if(edit->amount!=previous_amount)proposal(g,edit,1u);
    if(edit->step!=previous_step)bank_field(9u,"Step: ",edit->step,1u);
}
uint8_t st_bank_edit_commit(STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    uint32_t changed=edit->repay?st_game_repay(g,edit->amount):st_game_borrow(g,edit->amount);
    return changed?(edit->repay?2u:1u):0u;
}
/* The main bank is an illustrated location, not a second menu step.
 * The detail pages keep the ledger field positions. */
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
/* Both layouts leave the vault rails and transaction receipt intact.
 * Caps occupy the first interior cell, with a full space before text. */
static void hall_controls(void){
    st_ui_load_caps();
    hall_text(13u,"Up: Loan Dn: Repay");
    hall_text(14u,"  +500   SEL: -500");
#ifdef ST_ACHIEVEMENT_REVIEW
    hall_text(15u,"Right: Pod/Insure");
#else
    hall_text(15u,"Right: Coverage");
#endif
    hall_text(16u,"  Back Start: Save");
    set_bkg_tile_xy(1u,14u,ST_CTL_A_TILE);
    set_bkg_tile_xy(1u,16u,ST_CTL_B_TILE);
    hall_color(13u,ST_UI_HEADING);
    hall_color(15u,ST_UI_HEADING);
    hall_color(16u,ST_UI_INFO);
}
/* A refused loan and a refused repayment can share the same balances.
 * Retain the attempted action, then explain its actual live boundary. */
static const char *hall_feedback(const STGame *g,uint8_t feedback){
    if(feedback==ST_BANK_FEEDBACK_LOAN)return "Loan received";
    if(feedback==ST_BANK_FEEDBACK_REPAID)return "Debt repaid";
    if(feedback==ST_BANK_FEEDBACK_NO_LOAN)
        return g->credits>=ST_MAX_CREDITS?"Credit cap reached":"Loan limit reached";
    if(feedback==ST_BANK_FEEDBACK_NO_REPAY)
        return g->debt?"No cash to repay":"No debt to repay";
    return "";
}
static uint8_t hall_feedback_color(const STGame *g,uint8_t feedback){
    if(!feedback)return 0u;
    if(feedback==ST_BANK_FEEDBACK_NO_REPAY && !g->debt)return ST_UI_INFO;
    return feedback>=ST_BANK_FEEDBACK_NO_LOAN?ST_UI_DANGER:ST_UI_GOOD;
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
    hall_controls();
    if(feedback)hall_text(17u,hall_feedback(g,feedback));
    hall_color(8u,ST_UI_INFO);
    hall_color(9u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
    hall_color(10u,ST_UI_INFO);
    if(g->debt)hall_color(12u,g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?ST_UI_DANGER:ST_UI_INFO);
    if(feedback)hall_color(17u,hall_feedback_color(g,feedback));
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
    hall_replace_text(17u,hall_feedback(g,feedback));
    hall_color(8u,ST_UI_INFO);
    hall_color(9u,g->debt>=ST_BANK_DEBT_WARNING?ST_UI_DANGER:g->debt?ST_UI_CAUTION:ST_UI_GOOD);
    hall_color(10u,ST_UI_INFO);
    hall_color(12u,g->debt?(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?ST_UI_DANGER:ST_UI_INFO):0u);
    hall_color(17u,hall_feedback_color(g,feedback));
}
void st_draw_bank(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    st_finance_hall(st_system_names[g->current]);
    hall_text(11u,"Debt: 10% / warp");
    hall_controls();
    st_refresh_bank(g,feedback);
}
#endif
void st_draw_bank_amount(const STGame *g,const STBankAmount *edit) ST_GAME_BANKED {
    st_finance_begin(st_system_names[g->current]);
    st_panel(ST_VAULT,1u);
#ifdef ST_BANK_MEDIUM_HEADINGS
    st_finance_medium_heading(edit->repay?"REPAY DEBT":"BORROW CREDITS");
#else
    gotoxy(0,3);printf(edit->repay?"REPAY DEBT":"BORROW CREDITS");
#endif
    balances(g);
    gotoxy(0,7);printf("Interest: 10%%/warp");
    bank_field(8u,"Maximum: ",edit->limit,0u);
    bank_field(9u,"Step: ",edit->step,0u);
    proposal(g,edit,0u);
    gotoxy(1,14);printf("Up/Dn: +/- step");
    gotoxy(1,15);printf("L/R:   Step size");
    gotoxy(1,16);printf("SEL:   Max / zero");
    st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,7u);
    st_ui_color_row(9u,ST_UI_INFO);
    st_ui_color_row(10u,ST_UI_INFO);
    st_ui_color_row(11u,ST_UI_HEADING);
    st_ui_color_row(12u,ST_UI_INFO);
    st_cinematic_detail(ST_DETAIL_VAULT);
}

/* Keep insurance display with the other infrequent bank screens. */
void st_draw_coverage(const STGame *g,uint8_t feedback) ST_GAME_BANKED {
    uint8_t pod_status=st_recovery_pod_status(g);
    uint8_t reserved=(uint8_t)(!g->services.escape_pod && (g->preferences&ST_PREF_RESERVE));
    uint32_t spendable=reserved?st_game_spendable(g):g->credits;
    if(!g->services.escape_pod && pod_status!=ST_TRADE_OK)feedback=pod_status;
    st_finance_begin(st_system_names[g->current]);
    st_panel(ST_CAPSULE,1u);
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
    bank_field(12u,reserved?"Spendable: ":"Cash: ",spendable,0u);
    if(feedback==ST_TRADE_NO_FUNDS){gotoxy(0,13);printf("NOT ENOUGH CREDITS");}
    else if(feedback==ST_TRADE_UNAVAILABLE){gotoxy(0,13);printf("NOT SOLD HERE");}
    bank_field(14u,"Fees paid ",g->services.fees_paid,0u);
    gotoxy(0,15);printf("Rescue: 500cr +3d");
    if(reserved){
        /* Report the cash actually withheld, including a balance below
         * the next fee bill; never imply that more cash exists. */
        bank_field(16u,"Reserved: ",g->credits-spendable,0u);
        st_ui_color_row(16u,ST_UI_CAUTION);
    }
    st_ui_action_footer(!g->services.escape_pod?(pod_status==ST_TRADE_OK?ST_CTL_INSTALL_POD:ST_CTL_NONE):
        g->services.insurance?ST_CTL_CANCEL_POLICY:ST_CTL_ENABLE_POLICY,ST_CTL_BACK,7u);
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
