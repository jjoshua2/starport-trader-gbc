/* Original 1.2.2 loan, interest and insurance regression fixtures. */
#include "bank_rules.h"
#include "bank_amount_preview.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static STBank newbank(uint32_t credits,uint32_t debt){
    STBank b;
    memset(&b,0,sizeof(b));
    b.credits=credits;b.debt=debt;
    return b;
}
static void editor_preview(void){
    const uint32_t amounts[]={0,1,9,10,123,500,999,25000,99999999UL,UINT32_MAX};
    const uint32_t balances[]={0,1,9,100,75000,100000,100001,99999999UL};
    unsigned i,j,k,repay;
    for(i=0;i<sizeof(balances)/sizeof(balances[0]);i++)
    for(j=0;j<sizeof(balances)/sizeof(balances[0]);j++)
    for(k=0;k<sizeof(amounts)/sizeof(amounts[0]);k++)
    for(repay=0;repay<2;repay++){
        uint32_t credits=balances[i],debt=balances[j],limit,amount=amounts[k],changed;
        STBank b=newbank(credits,debt);
        STBankAmountPreview p;
        const int32_t worth=250000L;
        limit=repay?(credits<debt?credits:debt):st_bank_available_loan(&b,worth);
        if(!repay && limit>99999999UL-credits)limit=99999999UL-credits;
        p=st_bank_amount_preview(credits,debt,amount,limit,(uint8_t)repay);
        if(amount>limit)amount=limit;
        changed=repay?st_bank_repay(&b,amount):st_bank_borrow(&b,worth,amount);
        assert(changed==amount && p.credits==b.credits && p.debt==b.debt);
    }
}
int main(void){
    editor_preview();
    STBank b;
    uint32_t worth,checks=0,loan;
    int16_t record;
    assert(st_bank_max_loan(-10000,0)==1000);
    assert(st_bank_max_loan(0,0)==1000);
    assert(st_bank_max_loan(9999,0)==1000);
    assert(st_bank_max_loan(100000,0)==10000);
    assert(st_bank_max_loan(250000,0)==25000);
    assert(st_bank_max_loan(1000000,0)==25000);
    assert(st_bank_max_loan(1000000,-1)==500);
    assert(st_bank_max_loan(1000000,-70)==500);
    /* Floors in 500-credit increments before the min/max. */
    assert(st_bank_max_loan(14999,0)==1000);
    assert(st_bank_max_loan(15000,0)==1500);
    assert(st_bank_max_loan(19999,0)==1500);

    b=newbank(1000,0);
    assert(st_bank_available_loan(&b,100000)==10000);
    loan=st_bank_borrow(&b,100000,100000);
    assert(loan==10000 && b.credits==11000 && b.debt==10000);
    assert(st_bank_borrow(&b,100000,1000)==0);
    assert(st_bank_repay(&b,2000)==2000);
    assert(b.debt==8000 && b.credits==9000);
    assert(st_bank_available_loan(&b,100000)==2000);
    assert(st_bank_borrow(&b,100000,2500)==2000);
    assert(b.debt==10000 && b.credits==11000);
    assert(st_bank_repay(&b,100000)==10000);
    assert(b.debt==0 && b.credits==1000);

    b=newbank(100,101);
    assert(st_bank_interest(&b)==10 && b.credits==90 && b.debt==101);
    b=newbank(10,101);
    assert(st_bank_interest(&b)==10 && b.credits==0 && b.debt==101);
    b=newbank(9,101);
    assert(st_bank_interest(&b)==10 && b.credits==0 && b.debt==102);
    b=newbank(0,1);
    assert(st_bank_interest(&b)==1 && b.debt==2 && b.credits==0);
    b=newbank(1000,0);
    assert(st_bank_interest(&b)==0 && b.credits==1000);

    b=newbank(1000,1000);
    assert(st_bank_set_insurance(&b,1)==ST_BANK_NOT_ALLOWED);
    assert(!b.insurance);
    b.escape_pod=1;
    assert(st_bank_set_insurance(&b,1)==ST_BANK_OK && b.insurance);
    assert(st_bank_insurance_daily(&b,10000)==25);
    b.no_claim=90;
    assert(st_bank_insurance_daily(&b,10000)==2);
    b.no_claim=120;
    assert(st_bank_insurance_daily(&b,10000)==2);
    assert(st_bank_insurance_daily(&b,100)==1);
    assert(st_bank_insurance_daily(&b,-200)==1);
    assert(st_bank_set_insurance(&b,0)==ST_BANK_OK);
    assert(!b.insurance && b.no_claim==0 && st_bank_insurance_daily(&b,10000)==0);

    b=newbank(1000,1000);b.escape_pod=1;b.insurance=1;
    assert(st_bank_to_spend(&b,0,100,10000)==1000);
    assert(st_bank_to_spend(&b,1,100,10000)==875);
    assert(st_bank_charge_travel(&b,10000,100,50)==ST_BANK_OK);
    assert(b.credits==725 && b.debt==1000 && b.no_claim==1);
    assert(st_bank_insurance_daily(&b,10000)==24);
    b=newbank(174,1000);b.insurance=1;b.escape_pod=1;
    assert(st_bank_charge_travel(&b,10000,100,50)==ST_BANK_NO_FUNDS);
    assert(b.credits==174 && b.debt==1000 && b.no_claim==0);
    b=newbank(200,100001);
    assert(st_bank_charge_travel(&b,0,0,0)==ST_BANK_NOT_ALLOWED);
    assert(b.credits==200 && b.debt==100001);
    b.debt=100000;
    assert(st_bank_charge_travel(&b,0,0,0)==ST_BANK_OK);
    assert(b.debt>100000 || b.credits<200);

    b=newbank(0,75000);
    assert(st_bank_warn_debt(&b));
    assert(st_bank_remind_loan(&b,5,1));
    assert(!st_bank_remind_loan(&b,6,1));
    assert(!st_bank_remind_loan(&b,5,0));

    for(record=-10;record<=10;record++)
        for(worth=0;worth<=500000;worth+=1000){
            uint32_t value=st_bank_max_loan((int32_t)worth,record);
            if(record<0)assert(value==500);
            else{assert(value>=1000 && value<=25000 && value%500==0);}
            ++checks;
        }
    assert(checks==10521UL);
    printf("PASS: %lu worth/reputation loan invariants, borrow/repay, debt interest, travel fees and no-claim insurance\n",(unsigned long)checks);
    return 0;
}
