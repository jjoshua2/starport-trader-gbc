#ifdef __SDCC
#pragma bank 7
#endif
/* Two-slot SRAM save encoding and CRC-16/CCITT.
 * The unmodified second slot survives interrupted writes to the first.
 * Space Trader adaptation under GPL-2.0-or-later.
 */
#include "save_codec.h"
#include <stdint.h>
static uint16_t crc_byte(uint16_t crc, uint8_t b){
    uint8_t bit;
    crc^=(uint16_t)b<<8;
    for(bit=0;bit<8;bit++) {
        uint8_t carry=(uint8_t)(crc&0x8000u ? 1u : 0u);
        crc=(uint16_t)(crc<<1);
        if(carry)crc^=0x1021u;
    }
    return crc;
}
static uint16_t read16(const volatile uint8_t *buf,uint16_t off){
    return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off+1u]<<8));
}
static uint32_t read32(const volatile uint8_t *buf,uint16_t off){
    uint32_t x;
    x=read16(buf,off);
    x|=(uint32_t)read16(buf,(uint16_t)(off+2u))<<16;
    return x;
}
static void write16(volatile uint8_t *buf,uint16_t off,uint16_t v){
    buf[off]=(uint8_t)v;buf[off+1u]=(uint8_t)(v>>8);
}
static void write32(volatile uint8_t *buf,uint16_t off,uint32_t v){
    write16(buf,off,(uint16_t)v);
    write16(buf,(uint16_t)(off+2u),(uint16_t)(v>>16));
}
static uint16_t slot_checksum(const volatile uint8_t *s){
    uint16_t i,crc=0xffffu;
    for(i=4u;i<12u;i++)crc=crc_byte(crc,s[i]);
    for(i=0;i<sizeof(STGame);i++)
        crc=crc_byte(crc,s[(uint16_t)(ST_SAVE_HEADER_BYTES+i)]);
    return crc;
}
uint8_t st_save_slot_valid(const volatile uint8_t *s,uint32_t *seq) ST_SAVE_BANKED {
    if(s[0]!='S' || s[1]!='T' || s[2]!='G' || s[3]!='B')return 0;
    if(read16(s,4u)!=ST_SAVE_VERSION || read16(s,6u)!=sizeof(STGame))return 0;
    if(slot_checksum(s)!=read16(s,12u))return 0;
    if(seq)*seq=read32(s,8u);
    return 1;
}
static uint8_t newer_is_slot1(uint8_t valid0,uint32_t n0,uint8_t valid1,uint32_t n1){
    if(!valid0)return valid1;
    if(!valid1)return 0;
    return (int32_t)(n1-n0)>0;
}
uint8_t st_save_load_slots(STGame *g,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint32_t seq0=0,seq1=0;
    uint8_t valid0=st_save_slot_valid(ram,&seq0);
    uint8_t valid1=st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&seq1);
    uint16_t i;
    const volatile uint8_t *slot;
    uint8_t *dst=(uint8_t*)g;
    if(!valid0 && !valid1)return 0;
    slot=ram+(newer_is_slot1(valid0,seq0,valid1,seq1)?ST_SAVE_SLOT_BYTES:0u);
    for(i=0;i<sizeof(STGame);i++)
        dst[i]=slot[(uint16_t)(ST_SAVE_HEADER_BYTES+i)];
    if(g->current>=ST_SYSTEMS || g->difficulty>=ST_DIFFICULTIES ||
       g->ship_type>=ST_BUYABLE_SHIPS ||
       g->trader_skill<1u || g->trader_skill>12u ||
       g->commander_pilot<1u || g->commander_pilot>10u ||
       g->commander_fighter<1u || g->commander_fighter>10u ||
       g->commander_trader<1u || g->commander_trader>10u ||
       g->commander_engineer<1u || g->commander_engineer>10u ||
       (uint16_t)g->commander_pilot+g->commander_fighter+
           g->commander_trader+g->commander_engineer!=20u ||
       g->trader_skill!=st_game_effective_skill(g,ST_SKILL_TRADER) ||
       g->fuel>st_game_fuel_tanks(g) ||
       g->hull>st_shiptypes[g->ship_type].hull_strength ||
       g->game_over>1u || g->encounter.active>1u ||
       g->encounter.ticks_left>ST_ROUTE_ROLLS ||
       (g->encounter.active && (g->encounter.kind<ST_ENC_PIRATE ||
                                g->encounter.kind>ST_ENC_TRADER ||
                                g->encounter.session.opponent.ship.ship_type>=ST_SHIPS)) ||
       g->credits>ST_MAX_CREDITS || g->debt>ST_MAX_CREDITS ||
       st_game_hold(g)>st_game_cargo_bays(g))return 0;
    {uint8_t i;
     for(i=0;i<ST_SLOTS;i++){
         if(g->weapon[i]<-1 || g->weapon[i]>=(int)ST_WEAPONS ||
            g->shield[i]<-1 || g->shield[i]>=(int)ST_SHIELDS ||
            g->gadget[i]<-1 || g->gadget[i]>=(int)ST_GADGETS)return 0;
     }
    }
    return 1;
}
static void slot_write(volatile uint8_t *s,const STGame *g,uint32_t seq){
    const uint8_t *src=(const uint8_t*)g;
    uint16_t i,checksum;
    /* Clear commit marker first, and publish it only after writing all bytes. */
    for(i=0;i<4;i++)s[i]=0;
    for(i=0;i<sizeof(STGame);i++)
        s[(uint16_t)(ST_SAVE_HEADER_BYTES+i)]=src[i];
    write16(s,4u,ST_SAVE_VERSION);
    write16(s,6u,(uint16_t)sizeof(STGame));
    write32(s,8u,seq);
    s[14]=0;s[15]=0;
    checksum=slot_checksum(s);
    write16(s,12u,checksum);
    s[0]='S';s[1]='T';s[2]='G';s[3]='B';
}
void st_save_store_slots(volatile uint8_t *ram,const STGame *g) ST_SAVE_BANKED {
    uint32_t n0=0,n1=0,last;
    uint8_t v0=st_save_slot_valid(ram,&n0);
    uint8_t v1=st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&n1);
    uint8_t latest1=newer_is_slot1(v0,n0,v1,n1);
    uint8_t next_slot;
    if(!v0 && !v1){next_slot=0;last=0;}
    else if(latest1){next_slot=0;last=n1;}
    else {next_slot=1;last=n0;}
    slot_write(ram+(next_slot?ST_SAVE_SLOT_BYTES:0u),g,last+1u);
}
