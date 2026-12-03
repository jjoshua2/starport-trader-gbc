/* Bounded local Navigator number encoding. GPL-2.0-or-later.
 * The thin chart font maps printable ASCII to tile 96 + char - 32.
 * Encode directly into a caller-owned 20-cell row, without stdio or
 * division. Return the next column, including when clipped at 20. */
#ifndef ST_LOCAL_CHART_HUD_H
#define ST_LOCAL_CHART_HUD_H
#include <stdint.h>
static uint8_t st_local_hud_number(uint8_t *row,uint8_t col,uint16_t value){
    static const uint16_t places[]={10000u,1000u,100u,10u,1u};
    uint8_t i=0u,started=0u;
    if(value<100u)i=3u;
    else if(value<1000u)i=2u;
    else if(value<10000u)i=1u;
    for(;i<5u && col<20u;++i){
        uint16_t place=places[i];
        uint8_t digit=0u;
        while(value>=place){value-=place;++digit;}
        if(digit || started || i==4u){
            row[col++]=(uint8_t)(96u+'0'-' '+digit);
            started=1u;
        }
    }
    return col;
}
#endif
