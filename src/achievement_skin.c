/* Original native 2bpp icon set and decorative tiles. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 65
#endif
#include "achievement_skin.h"
#define C(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define NAVY C(1,4,10)
#define WHITE C(29,31,30)
const uint16_t st_ach_skin_palettes[8][4]={
    {NAVY,C(5,9,16),C(10,17,25),WHITE},
    {C(4,11,23),C(8,17,26),C(13,24,30),WHITE},
    {C(3,15,16),C(6,20,20),C(13,26,24),WHITE},
    {NAVY,C(4,12,13),C(8,21,17),C(18,31,23)},
    {NAVY,C(13,9,3),C(22,17,6),C(31,27,13)},
    {NAVY,C(5,9,16),C(10,16,23),C(21,25,29)},
    {NAVY,C(5,13,22),C(7,23,19),C(18,26,30)},
    {C(9,6,2),C(18,12,4),C(26,20,7),C(31,29,17)}
};
/* 8x8 silhouettes: each bit is a physical pixel. */
static const uint8_t icons[][8]={
    {0x7e,0xff,0xa5,0xbd,0x18,0x18,0x3c,0x7e}, /* trophy */
    {0x03,0x07,0x0d,0x1b,0x3e,0x7c,0x68,0x80}, /* rocket */
    {0x3c,0x66,0x3c,0x7e,0x42,0x7e,0x42,0x3c}, /* coins */
    {0x0c,0x1e,0x3e,0x7c,0xfb,0x7e,0x3c,0x00}, /* ringed planet */
    {0xc3,0xe7,0x76,0x3c,0x18,0x3c,0x66,0xc3}, /* swords */
    {0x3c,0x66,0xc3,0xc3,0x66,0x3c,0x24,0x66}, /* medal */
    {0x18,0x18,0x7e,0xff,0x3c,0x3c,0x66,0x42}, /* star */
    {0x00,0x66,0x99,0xff,0x99,0x99,0x66,0x00}, /* discovery */
    {0x00,0x40,0x60,0x70,0x78,0x70,0x60,0x40}, /* cursor */
    {0x7e,0x42,0x46,0x4c,0x68,0x50,0x42,0x7e}, /* check */
    {0x7e,0x42,0x42,0x42,0x42,0x42,0x42,0x7e}, /* locked */
    {0x3c,0x66,0xdb,0xdb,0xc3,0xdb,0x5a,0x3c}, /* standard A keycap */
    {0x3c,0x46,0xdb,0xc7,0xdb,0xdb,0x46,0x3c}  /* standard B keycap */
};
static uint8_t icon_bit(uint8_t icon,uint8_t x,uint8_t y){
    if(icon==ACH_QUESTION){static const uint8_t q[]={0x3c,0x66,0x06,0x0c,0x18,0x00,0x18,0x00};return (q[y]>>(7u-x))&1u;}
    if(icon<ACH_TROPHY || icon>ACH_SEARCH)icon=ACH_TROPHY;
    return (icons[icon-ACH_TROPHY][y]>>(7u-x))&1u;
}
void st_ach_skin_tile(uint8_t tile,uint8_t badge,uint8_t out[16]) ST_ACH_UI_BANKED {
    uint8_t y,x,c,lo,hi;
    if(tile>=ACH_BADGE_FIRST && tile<ACH_BADGE_END){st_ach_badge_tile(badge,tile,out);return;}
    for(y=0u;y<8u;y++){
        lo=hi=0u;
        for(x=0u;x<8u;x++){
            c=0u;
            if(tile>=ACH_TROPHY && tile<=ACH_B)c=(icons[tile-ACH_TROPHY][y]>>(7u-x)&1u)?3u:0u;
            else if(tile==ACH_LINE)c=y==4u?1u:0u;
            else if(tile==ACH_BAR_LEFT || tile==ACH_BAR_RIGHT)c=(y==1u || y==6u || (y>1u && y<6u && x==(tile==ACH_BAR_LEFT?7u:0u)))?3u:0u;
            else if(tile>=ACH_BAR_0 && tile<=ACH_BAR_8)c=(y==1u || y==6u)?3u:(y>1u && y<6u && x<tile-ACH_BAR_0)?2u:0u;
            else if(tile==ACH_QUESTION)c=icon_bit(tile,x,y)?3u:0u;
            else if(tile==ACH_NEW)c=(x==3u || x==4u || y==3u || y==4u) && x>0u && x<7u && y>0u && y<7u?3u:0u;
            lo=(uint8_t)((lo<<1)|(c&1u));hi=(uint8_t)((hi<<1)|(c>>1));
        }
        out[y*2u]=lo;out[y*2u+1u]=hi;
    }
}
