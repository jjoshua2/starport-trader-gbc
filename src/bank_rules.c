/* Original banking formulas sourced from Space Trader 1.2.2:
 * Src/Bank.c MaxLoan/GetLoan/PayBack, Src/Money.c PayInterest,
 * Src/Traveler.c InsuranceMoney, DoWarp and ToSpend.
 * Pieter Spronck (C) 2000-2005, GPL-2.0-or-later.
 * This is pure backend logic, not yet connected to game state/UI.
 */
#ifdef __SDCC
#ifdef ST_ACHIEVEMENT_REVIEW
/* Share the review cartridge's economy bank with trade_screen. */
#pragma bank 94
#else
#pragma bank 1
#endif
#endif
#include "bank_rules.h"
#include <stdint.h>

static uint32_t min_u32(uint32_t a,uint32_t b){return a<b?a:b;}
uint32_t st_bank_max_loan(int32_t worth,int16_t police_record) ST_BANK_BANKED {
    int32_t loan;
    if(police_record<ST_BANK_CLEAN_RECORD)return 500u;
    /* Original exactly: ((worth / 10) / 500) * 500, min 1k, max 25k. */
    loan=((worth/10L)/500L)*500L;
    if(loan<1000L)loan=1000L;
    if(loan>25000L)loan=25000L;
    return (uint32_t)loan;
}
uint32_t st_bank_available_loan(const STBank *b,int32_t worth) ST_BANK_BANKED {
    uint32_t max;
    if(!b)return 0;
    max=st_bank_max_loan(worth,b->police_record);
    return b->debt<max?max-b->debt:0;
}
uint32_t st_bank_borrow(STBank *b,int32_t worth,uint32_t requested) ST_BANK_BANKED {
    uint32_t amount;
    if(!b || !requested)return 0;
    amount=min_u32(requested,st_bank_available_loan(b,worth));
    if(amount>UINT32_MAX-b->credits)amount=UINT32_MAX-b->credits;
    if(amount>UINT32_MAX-b->debt)amount=UINT32_MAX-b->debt;
    b->credits+=amount;b->debt+=amount;
    return amount;
}
uint32_t st_bank_repay(STBank *b,uint32_t requested) ST_BANK_BANKED {
    uint32_t amount;
    if(!b || !requested)return 0;
    amount=min_u32(requested,b->debt);
    amount=min_u32(amount,b->credits);
    b->credits-=amount;b->debt-=amount;
    return amount;
}
uint32_t st_bank_interest(STBank *b) ST_BANK_BANKED {
    uint32_t interest;
    if(!b || !b->debt)return 0;
    interest=b->debt/10u;
    if(!interest)interest=1u;
    if(b->credits>interest)b->credits-=interest;
    else{
        uint32_t shortage=interest-b->credits;
        b->debt= shortage>UINT32_MAX-b->debt ? UINT32_MAX : b->debt+shortage;
        b->credits=0u;
    }
    return interest;
}
uint32_t st_bank_insurance_daily(const STBank *b,int32_t ship_value) ST_BANK_BANKED {
    int32_t premium;
    uint16_t discount;
    if(!b || !b->insurance)return 0u;
    if(ship_value<=0)return 1u;
    discount=b->no_claim>90u?90u:b->no_claim;
    /* Source performs truncation in two stages. Original ship value
     * is below 500,000 in normal play, so signed 32-bit product is safe.
     */
    premium=((ship_value*5L)/2000L);
    premium=(premium*(100L-(int32_t)discount))/100L;
    return premium<1 ? 1u:(uint32_t)premium;
}
uint8_t st_bank_set_insurance(STBank *b,uint8_t enable) ST_BANK_BANKED {
    if(!b)return ST_BANK_NOT_ALLOWED;
    if(enable){
        if(!b->escape_pod)return ST_BANK_NOT_ALLOWED;
        b->insurance=1u;
    }else{
        b->insurance=0u;
        b->no_claim=0u;
    }
    return ST_BANK_OK;
}
uint8_t st_bank_charge_travel(STBank *b,int32_t ship_value,
                              uint32_t mercenary_fee,uint32_t wormhole_tax) ST_BANK_BANKED {
    uint32_t premium,cost;
    if(!b)return ST_BANK_NOT_ALLOWED;
    if(b->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return ST_BANK_NOT_ALLOWED;
    premium=st_bank_insurance_daily(b,ship_value);
    if(mercenary_fee>UINT32_MAX-premium)return ST_BANK_NO_FUNDS;
    cost=mercenary_fee+premium;
    if(wormhole_tax>UINT32_MAX-cost)return ST_BANK_NO_FUNDS;
    cost+=wormhole_tax;
    if(b->credits<cost)return ST_BANK_NO_FUNDS;
    b->credits-=cost;
    (void)st_bank_interest(b);
    if(b->insurance && b->no_claim!=UINT16_MAX)++b->no_claim;
    return ST_BANK_OK;
}
uint32_t st_bank_to_spend(const STBank *b,uint8_t reserve_money,
                           uint32_t mercenary_fee,int32_t ship_value) ST_BANK_BANKED {
    uint32_t hold;
    if(!b)return 0;
    if(!reserve_money)return b->credits;
    hold=st_bank_insurance_daily(b,ship_value);
    if(mercenary_fee>UINT32_MAX-hold)return 0;
    hold+=mercenary_fee;
    return b->credits>hold?b->credits-hold:0;
}
uint8_t st_bank_warn_debt(const STBank *b) ST_BANK_BANKED {
    return b && b->debt>=ST_BANK_DEBT_WARNING;
}
uint8_t st_bank_remind_loan(const STBank *b,uint16_t days,uint8_t reminders_on) ST_BANK_BANKED {
    return b && reminders_on && b->debt>0 && days%5u==0;
}
