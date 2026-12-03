/* Dense local map tile indices, without a dictionary or extra cache bank.
 * GPL-2.0-or-later. */
#ifndef ST_LOCAL_CHART_PACK_H
#define ST_LOCAL_CHART_PACK_H
#include <stdint.h>
#include <string.h>
#define ST_LOCAL_PACK_BLANK 234u
#define ST_LOCAL_PACK_TOP 236u
#define ST_LOCAL_PACK_BOTTOM 237u
static const uint8_t st_local_pack_top[16]={255u};
static const uint8_t st_local_pack_bottom[16]={0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,255u,0u};
/* Input: a complete strip or its consecutive subset, raw occupancy
 * bytes and first free dense tile. Output: compacted pattern prefix,
 * exact cell indices, and number of dynamic tiles in this batch.
 * Only compare plain borders on their respective boundary rows. */
static uint8_t st_local_pack_tiles(uint8_t *pixels,uint8_t *used,uint8_t n,
                                  uint8_t row,uint8_t first){
    uint8_t i,packed=0u;
    const uint8_t *border=row==0u?st_local_pack_top:row==12u?st_local_pack_bottom:0;
    for(i=0u;i<n;i++){
        uint8_t *p=pixels+((uint16_t)i<<4u);
        if(!used[i]){used[i]=ST_LOCAL_PACK_BLANK;continue;}
        if(border && !memcmp(p,border,16u)){
            used[i]=row==0u?ST_LOCAL_PACK_TOP:ST_LOCAL_PACK_BOTTOM;
            continue;
        }
        used[i]=first+packed;
        if(i!=packed)memcpy(pixels+((uint16_t)packed<<4u),p,16u);
        ++packed;
    }
    return packed;
}
#endif
