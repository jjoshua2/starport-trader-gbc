/* Pure display projection for a bounded, already opened bank editor.
 * No live state mutation or new transaction rule. GPL-2.0-or-later. */
#ifndef ST_BANK_AMOUNT_PREVIEW_H
#define ST_BANK_AMOUNT_PREVIEW_H
#include <stdint.h>
typedef struct { uint32_t credits,debt; } STBankAmountPreview;
static inline STBankAmountPreview st_bank_amount_preview(uint32_t credits,uint32_t debt,uint32_t amount,uint32_t limit,uint8_t repay){
    STBankAmountPreview p;
    if(amount>limit)amount=limit;
    if(repay){
        if(amount>credits)amount=credits;
        if(amount>debt)amount=debt;
        p.credits=credits-amount;p.debt=debt-amount;
    }else{
        if(amount>UINT32_MAX-credits)amount=UINT32_MAX-credits;
        if(amount>UINT32_MAX-debt)amount=UINT32_MAX-debt;
        p.credits=credits+amount;p.debt=debt+amount;
    }
    return p;
}
#endif
