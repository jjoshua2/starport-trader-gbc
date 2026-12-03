/* Independent decimal formatting and clipped-tile checks. */
#include "ui_text_row.h"
#include "local_chart_hud.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void compare(uint32_t value,uint8_t start,uint8_t short_path){
    uint8_t guarded[ST_TEXT_COLUMNS+2u],*row=guarded+1u;
    char expected[12];
    unsigned i,n,pos;
    memset(guarded,0,sizeof(guarded));
    guarded[0]=0x93u;guarded[ST_TEXT_COLUMNS+1u]=0x72u;
    n=(unsigned)snprintf(expected,sizeof(expected),"%lu",(unsigned long)value);
    pos=short_path?st_text_u16(row,start,(uint16_t)value):st_text_u32(row,start,value);
    assert(pos==(start+n>ST_TEXT_COLUMNS?ST_TEXT_COLUMNS:start+n));
    for(i=0u;i<ST_TEXT_COLUMNS;i++){
        uint8_t tile=(i>=start && i-start<n)?(uint8_t)(expected[i-start]-' '):0u;
        assert(row[i]==tile);
    }
    assert(guarded[0]==0x93u && guarded[ST_TEXT_COLUMNS+1u]==0x72u);
}
/* Compare every word in every legal column, including overlapping
 * chart text (the name may extend across the later cost field). */
static void compare_local(uint16_t value,uint8_t start){
    uint8_t guarded[22],*row=guarded+1u;
    char expected[6];
    unsigned i,n,pos;
    memset(guarded,0x5a,sizeof(guarded));
    n=(unsigned)snprintf(expected,sizeof(expected),"%u",(unsigned)value);
    pos=st_local_hud_number(row,start,value);
    assert(pos==(start+n>20u?20u:start+n));
    for(i=0u;i<20u;i++){
        uint8_t tile=(i>=start && i-start<n)?(uint8_t)(96u+expected[i-start]-' '):0x5au;
        assert(row[i]==tile);
    }
    assert(guarded[0]==0x5au && guarded[21]==0x5au);
}
int main(void){
    uint32_t n,x=0x7d39a5b1UL;
    static const uint32_t edges[]={0UL,1UL,9UL,10UL,99UL,100UL,999UL,1000UL,9999UL,10000UL,
        65535UL,65536UL,99999UL,100000UL,99999999UL,100000000UL,999999999UL,1000000000UL,UINT32_MAX};
    uint8_t row[ST_TEXT_COLUMNS]={0},pos;
    unsigned i,j;
    for(n=0;n<=65535UL;n++){
        compare(n,0u,1u);
        for(j=0u;j<=20u;j++)compare_local((uint16_t)n,(uint8_t)j);
    }
    for(i=0u;i<sizeof(edges)/sizeof(edges[0]);i++)
        for(j=0u;j<=ST_TEXT_COLUMNS;j++)compare(edges[i],(uint8_t)j,0u);
    for(n=0;n<50000UL;n++){x=x*1664525UL+1013904223UL;compare(x,(uint8_t)(n%21u),0u);}
    pos=st_text_append(row,0u,"Quantity: ");
    pos=st_text_u16(row,pos,75u);
    pos=st_text_append(row,pos," / ");
    pos=st_text_u16(row,pos,75u);
    assert(pos==17u);
    for(i=0u;i<17u;i++)assert(row[i]==(uint8_t)("Quantity: 75 / 75"[i]-' '));
    assert(st_text_append(row,pos,"123456789")==20u && row[19]=='3'-' ');
    puts("PASS: all 65536 word values, 50000 full-width values, boundary offsets, clipping and padding");
    puts("PASS: local HUD digits match snprintf for all 65536 words at all 21 row offsets");
    return 0;
}
