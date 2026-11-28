/* Starport Trader (GPL-2.0-or-later) market ROM smoke test.
 * Not the full Palm Space Trader port. A buy, B sell, Start next demo world.
 */
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>
#include "original_market.h"
static const STWorldMarket worlds[4]={
 {4,1,0,0,0},{6,5,0,0,2},{3,7,0,0,3},{7,4,0,0,4}
};
static const char * const names[4]={"Aldea","Deneb","Sol","Picard"};
static uint8_t world,good,cargo[ST_GOODS],last_keys;
static uint32_t credits;
static uint16_t price_now(void) {
 uint16_t v=(uint16_t)st_goods[good].variance;
 int32_t p=st_price_after_event(good,worlds[world],
      (uint16_t)((good*19u+world*37u)%v),
      (uint16_t)((good*17u+world*11u)%v));
 return (uint16_t)(p>65535L?65535L:p);
}
static void draw(void){
 uint8_t i,hold=0;
 uint16_t price=price_now();
 for(i=0;i<ST_GOODS;i++)hold=(uint8_t)(hold+cargo[i]);
 cls();
 gotoxy(0,0);printf("STARPORT TRADER");
 gotoxy(0,1);printf("MARKET BUILD TEST");
 gotoxy(0,3);printf("World: %s",names[world]);
 gotoxy(0,5);printf("Credits: %lu",(unsigned long)credits);
 gotoxy(0,6);printf("Cargo: %u/20",(unsigned int)hold);
 gotoxy(0,8);printf("> %s",st_goods[good].name);
 gotoxy(0,9);printf("Price: %u",(unsigned int)price);
 gotoxy(0,10);printf("Owned: %u",(unsigned int)cargo[good]);
 gotoxy(0,13);printf("A: BUY  B: SELL");
 gotoxy(0,14);printf("UP/DOWN: ITEM");
 gotoxy(0,15);printf("START: NEXT WORLD");
 gotoxy(0,17);printf("PREVIEW - NOT FULL");
}
void main(void){
 uint8_t keys,pressed,i,hold;
 world=0;good=0;credits=1000UL;last_keys=0;
 for(i=0;i<ST_GOODS;i++)cargo[i]=0;
 DISPLAY_ON;draw();
 while(1){
  wait_vbl_done();
  keys=joypad();pressed=(uint8_t)(keys & (uint8_t)~last_keys);last_keys=keys;
  if(pressed & J_UP){good=(good==0)?ST_GOODS-1:good-1;draw();}
  if(pressed & J_DOWN){good=(uint8_t)((good+1u)%ST_GOODS);draw();}
  if(pressed & J_START){world=(uint8_t)((world+1u)%4u);draw();}
  if(pressed & J_A){
   uint16_t p=price_now();hold=0;
   for(i=0;i<ST_GOODS;i++)hold=(uint8_t)(hold+cargo[i]);
   if(p && hold<20u && credits>=p){cargo[good]++;credits-=p;}
   draw();
  }
  if(pressed & J_B){
   uint16_t p=price_now();
   if(cargo[good] && p){cargo[good]--;credits+=p;}
   draw();
  }
 }
}
