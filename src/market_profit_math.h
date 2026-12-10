/* Exact sign and relative magnitude of observed cargo quote margins.
 * Valid game state: <=75 units, basis <= units*65535. GPL-2.0-or-later. */
#ifndef ST_MARKET_PROFIT_MATH_H
#define ST_MARKET_PROFIT_MATH_H
#include <stdint.h>
typedef struct {
    uint32_t total;
    uint16_t unit;
    int8_t sign;
    uint8_t known,strong;
} STMarketMargin;
static inline STMarketMargin st_market_margin(uint16_t owned,uint16_t quote,uint32_t basis){
    STMarketMargin m={0,0,0,0,0};
    uint32_t proceeds;
    if(!owned || !quote)return m;
    m.known=1u;
    proceeds=(uint32_t)owned*quote;
    if(proceeds==basis)return m;
    m.sign=proceeds>basis?1:-1;
    m.total=proceeds>basis?proceeds-basis:basis-proceeds;
    m.unit=(uint16_t)(m.total/owned);
    /* ceil(basis/5) is the inclusive 20% threshold. Avoid multiplying
     * a difference before comparison, and classify a free cargo gain. */
    m.strong=m.total>=basis/5u+(basis%5u!=0u);
    return m;
}
#endif
