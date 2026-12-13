/* Little-endian, saturating counters. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 31
#endif
#include "lifetime.h"

uint32_t st_lifetime_read(const STGame *g,uint8_t field) ST_GAME_BANKED {
    const uint8_t *p=g->career_extension+field;
    uint32_t n=(uint16_t)p[0]|((uint16_t)p[1]<<8);
    if(field!=ST_SHIPS_BOUGHT)n|=((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
    return n;
}
void st_lifetime_increment(STGame *g,uint8_t field) ST_GAME_BANKED {
    uint8_t *p=g->career_extension+field,i=0u,n=field==ST_SHIPS_BOUGHT?2u:4u;
    while(i<n && p[i]==255u)i++;
    if(i==n)return;
    p[i]++;
    while(i)p[--i]=0u;
}
/* Bias the signed accumulator into unsigned space before adding. Even a
 * very large sale or a negative running balance cannot overflow int32. */
void st_lifetime_sale(STGame *g,uint32_t received,uint32_t cost) ST_GAME_BANKED {
    uint8_t *p=g->career_extension+ST_MARGIN;
    uint32_t n=st_lifetime_read(g,ST_MARGIN)^0x80000000UL;
    if(received>=cost){
        uint32_t gain=received-cost;
        n=gain>UINT32_MAX-n?UINT32_MAX:n+gain;
    }else{
        uint32_t loss=cost-received;
        n=loss>n?0u:n-loss;
    }
    n^=0x80000000UL;
    p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);p[2]=(uint8_t)(n>>16);p[3]=(uint8_t)(n>>24);
}
