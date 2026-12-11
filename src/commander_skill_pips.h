/* Native absolute skill-point strips, not percentage/condition bars.
 * Four one-pixel pips per tile, five tiles per strip; the current
 * rules cap effective Pilot at 12+3+2 = 17. GPL-2.0-or-later. */
#ifndef ST_COMMANDER_SKILL_PIPS_H
#define ST_COMMANDER_SKILL_PIPS_H
#include <stdint.h>
#define ST_SKILL_PIP_LIMIT 17u
#define ST_SKILL_PIP_TILES 5u
#define ST_SKILL_PIP_BYTES (ST_SKILL_PIP_TILES*16u)
/* 0=background, 1=unfilled ruler tick, 2=retained base, 3=change.
 * A reduction is hollow/short at the two ends, even without color. */
static inline uint8_t st_skill_pip_pixel(uint8_t point,uint8_t y,uint8_t base,uint8_t effective){
    if(point>=ST_SKILL_PIP_LIMIT || y==0u || y==7u)return 0u;
    if(point<base && point<effective)return 2u;
    if(point<effective)return 3u;
    if(point<base)return (y==1u || y==6u)?3u:0u;
    return (y==3u || y==4u)?1u:0u;
}
static inline void st_skill_pip_strip(uint8_t *out,uint8_t base,uint8_t effective){
    uint8_t t,y,p;
    for(t=0u;t<ST_SKILL_PIP_TILES;t++){
        for(y=0u;y<8u;y++){
            uint8_t lo=0u,hi=0u;
            for(p=0u;p<4u;p++){
                uint8_t color=st_skill_pip_pixel(t*4u+p,y,base,effective);
                uint8_t bit=(uint8_t)(0x80u>>(2u*p));
                if(color&1u)lo|=bit;
                if(color&2u)hi|=bit;
            }
            *out++=lo;*out++=hi;
        }
    }
}
#endif
