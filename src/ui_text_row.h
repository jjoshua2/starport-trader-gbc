/* Bounded native 20-column console tile formatting. GPL-2.0-or-later.
 * Pure helpers, no bank switch, global state, stdio or software division.
 * The initialized game font maps printable ASCII to tile = char - 32.
 * Callers zero-initialize the row and publish it using the safe VRAM API.
 */
#ifndef ST_UI_TEXT_ROW_H
#define ST_UI_TEXT_ROW_H
#include <stdint.h>
#define ST_TEXT_COLUMNS 20u

static uint8_t st_text_append(uint8_t *row,uint8_t pos,const char *s){
    while(pos<ST_TEXT_COLUMNS && *s)row[pos++]=(uint8_t)(*s++-' ');
    return pos;
}
static uint8_t st_text_u16(uint8_t *row,uint8_t pos,uint16_t value){
    static const uint16_t places[]={10000u,1000u,100u,10u,1u};
    uint8_t i,started=0u;
    for(i=0u;i<5u && pos<ST_TEXT_COLUMNS;i++){
        uint16_t place=places[i];
        uint8_t digit=0u;
        while(value>=place){value-=place;++digit;}
        if(digit || started || i==4u){
            row[pos++]=(uint8_t)('0'-' '+digit);
            started=1u;
        }
    }
    return pos;
}
static uint8_t st_text_u32(uint8_t *row,uint8_t pos,uint32_t value){
    static const uint32_t places[]={1000000000UL,100000000UL,10000000UL,1000000UL,100000UL,
                                   10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,started=0u;
    /* Prices, ordinary totals and quantities normally fit in a word. */
    if(value<=65535UL)return st_text_u16(row,pos,(uint16_t)value);
    for(i=0u;i<10u && pos<ST_TEXT_COLUMNS;i++){
        uint32_t place=places[i];
        uint8_t digit=0u;
        while(value>=place){value-=place;++digit;}
        if(digit || started || i==9u){
            row[pos++]=(uint8_t)('0'-' '+digit);
            started=1u;
        }
    }
    return pos;
}
#endif
