/* Portable bank, loan, debt-interest and insurance formulas from
 * Space Trader 1.2.2, Pieter Spronck (C) 2000-2005.
 * Adaptation GPL-2.0-or-later. Not yet wired into STGame or ROM UI.
 */
#ifndef ST_BANK_RULES_H
#define ST_BANK_RULES_H
#include <stdint.h>
#ifdef __SDCC
#define ST_BANK_BANKED __banked
#else
#define ST_BANK_BANKED
#endif
#define ST_BANK_CLEAN_RECORD 0
#define ST_BANK_MAX_DEBT_FOR_TRAVEL 100000UL
#define ST_BANK_DEBT_WARNING 75000UL
#define ST_BANK_OK 0u
#define ST_BANK_NOT_ALLOWED 1u
#define ST_BANK_NO_FUNDS 2u

typedef struct {
    uint32_t credits, debt;
    int16_t police_record;
    uint8_t escape_pod, insurance;
    uint16_t no_claim;
} STBank;

uint32_t st_bank_max_loan(int32_t current_worth, int16_t police_record) ST_BANK_BANKED;
uint32_t st_bank_available_loan(const STBank *b, int32_t current_worth) ST_BANK_BANKED;
uint32_t st_bank_borrow(STBank *b, int32_t current_worth,uint32_t requested) ST_BANK_BANKED;
uint32_t st_bank_repay(STBank *b,uint32_t requested) ST_BANK_BANKED;
/* Interest is assessed each normal warp: max(1, debt/10) if indebted.
 * If insufficient cash, unpaid interest grows debt. Returns assessment.
 */
uint32_t st_bank_interest(STBank *b) ST_BANK_BANKED;
uint32_t st_bank_insurance_daily(const STBank *b,int32_t insured_ship_value) ST_BANK_BANKED;
uint8_t st_bank_set_insurance(STBank *b,uint8_t enable) ST_BANK_BANKED;
/* Pay mercenaries, insurance and wormhole tax before charging interest.
 * A successful normal trip increments insurance's no-claim discount.
 */
uint8_t st_bank_charge_travel(STBank *b,int32_t insured_ship_value,
                              uint32_t mercenary_fee,uint32_t wormhole_tax) ST_BANK_BANKED;
uint32_t st_bank_to_spend(const STBank *b,uint8_t reserve_money,
                           uint32_t mercenary_fee,int32_t insured_ship_value) ST_BANK_BANKED;
uint8_t st_bank_warn_debt(const STBank *b) ST_BANK_BANKED;
uint8_t st_bank_remind_loan(const STBank *b,uint16_t days,uint8_t reminders_on) ST_BANK_BANKED;
#endif
