/* Starport Trader: controller-first GBC trading/travel ALPHA.
 * Contains real 120-system galaxy; combat, quests, saves still TODO.
 * Space Trader 1.2.2 Copyright (C) 2000-2005 Pieter Spronck.
 * GPL-2.0-or-later.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "sram_gb.h"

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP };
static STGame game;
static uint8_t page=PAGE_TITLE,menu_item=0,good=0,target=0,tab_sell=0,quantity=1,last_keys=0;
static uint32_t ticks=1UL;
static uint8_t saved_game_available=0;
static const char *const menu_names[3]={"MARKET","GALAXY MAP","SHIP / FUEL"};

/* GBDK's compact console printf does not reliably implement %lu.
 * Render full 32-bit credit totals ourselves rather than showing literal "lu".
 */
static void print_credits(uint32_t value) {
    char digits[11];
    uint8_t n=0,i;
    do {
        digits[n++]=(char)('0'+(uint8_t)(value%10UL));
        value/=10UL;
    }while(value && n<10);
    for(i=0;i<n/2u;i++){
        char swap=digits[i];
        digits[i]=digits[n-1u-i];
        digits[n-1u-i]=swap;
    }
    digits[n]='\0';
    printf("%s",digits);
}

static uint8_t max_trade_quantity(void){
    uint16_t n;
    if(tab_sell){
        n=game.cargo[good];
    }else{
        uint16_t price=game.buy_price[good];
        n=game.galaxy.systems[game.current].stock[good];
        if(n>ST_GNAT_CARGO_BAYS-st_game_hold(&game))
           n=ST_GNAT_CARGO_BAYS-st_game_hold(&game);
        if(!price)return 0;
        if(n>game.credits/price)n=(uint16_t)(game.credits/price);
    }
    return (uint8_t)(n>15u?15u:n);
}
static void header(void){
    gotoxy(0,0);printf("STARPORT TRADER");
    gotoxy(0,1);printf("%s",st_system_names[game.current]);
}
static uint8_t route_target(uint8_t from,uint8_t to){
    uint8_t dist;
    if(from==to)return 0;
    if(st_is_wormhole_route(&game.galaxy,from,to))return 1;
    dist=st_rounded_distance(&game.galaxy.systems[from],&game.galaxy.systems[to]);
    return dist>0 && dist<=ST_GNAT_FUEL_TANK;
}
static void choose_target(uint8_t direction){
    uint8_t n=0,idx=target;
    while(n++ < ST_SYSTEMS) {
        if(direction)idx=(uint8_t)((idx+1u)%ST_SYSTEMS);
        else idx=(idx==0)?ST_SYSTEMS-1:idx-1;
        if(route_target(game.current,idx)){target=idx;return;}
    }
}
/* GBC-native four-color palettes: Classic markets, Navigator routes,
 * Cinematic title/warp, without importing copyrighted Palm artwork.
 * Placeholder palettes ahead of the full Hybrid tile-art implementation.
 */
static const palette_color_t palette_classic[4] = {
    RGB(31,30,25), RGB(23,26,25), RGB(10,18,22), RGB(2,6,13)
};
static const palette_color_t palette_navigator[4] = {
    RGB(1,4,9), RGB(3,14,17), RGB(8,22,23), RGB(27,31,28)
};
static const palette_color_t palette_cinematic[4] = {
    RGB(3,4,13), RGB(13,9,23), RGB(23,18,28), RGB(31,27,17)
};
static void apply_palette(void) {
    if(page==PAGE_MAP || page==PAGE_SHIP)
        set_bkg_palette(0,1,palette_navigator);
    else if(page==PAGE_TITLE || page==PAGE_WARP)
        set_bkg_palette(0,1,palette_cinematic);
    else set_bkg_palette(0,1,palette_classic);
}

static void draw(void){
    uint8_t i;
    apply_palette();
    cls();
    if(page==PAGE_TITLE){
        gotoxy(0,1);printf("STARPORT TRADER");
        gotoxy(0,3);printf("Space Trader 1.2.2");
        gotoxy(0,4);printf("Game Boy Color ALPHA");
        gotoxy(0,7);printf("Original economy");
        gotoxy(0,8);printf("120-system galaxy");
        gotoxy(0,11);printf("START: New galaxy");
        if(saved_game_available){gotoxy(0,12);printf("A: Continue saved");}
        gotoxy(0,14);printf("Still in development");
        gotoxy(0,16);printf("No combat/quests yet");
        return;
    }
    header();
    if(page==PAGE_HUB){
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Day %u  Fuel %u/14",(unsigned)game.days,(unsigned)game.fuel);
        gotoxy(0,5);printf("Gnat cargo %u/15",(unsigned)st_game_hold(&game));
        for(i=0;i<3;i++){
           gotoxy(0,(uint8_t)(8+i*2));
           printf("%c %s",i==menu_item?'>':' ',menu_names[i]);
        }
        gotoxy(0,16);printf("A: SELECT");
        gotoxy(0,17);printf("START: SAVE");
    }else if(page==PAGE_MARKET){
        gotoxy(0,2);printf("%s  Cr:",tab_sell?"SELL":"BUY");print_credits(game.credits);
        for(i=0;i<ST_GOODS;i++){
            char short_name[11];
            uint16_t price=tab_sell?game.sell_price[i]:game.buy_price[i];
            strncpy(short_name,st_goods[i].name,10);
            short_name[10]='\0';
            gotoxy(0,(uint8_t)(3+i));
            printf("%c%s",i==good?'>':' ',short_name);
            gotoxy(13,(uint8_t)(3+i));printf("%u",(unsigned)price);
        }
        gotoxy(0,13);printf("%s",st_goods[good].name);
        gotoxy(0,15);printf("LEFT/RIGHT Buy/Sell");
        gotoxy(0,16);printf("A: Quantity");
        gotoxy(0,17);printf("B: Back");
    }else if(page==PAGE_TRADE){
        uint8_t maxq=max_trade_quantity();
        uint16_t price=tab_sell?game.sell_price[good]:game.buy_price[good];
        gotoxy(0,3);printf("%s: %s",tab_sell?"Sell":"Buy",st_goods[good].name);
        gotoxy(0,5);printf("Price: %u",(unsigned)price);
        gotoxy(0,6);printf("Owned: %u",(unsigned)game.cargo[good]);
        gotoxy(0,7);printf("Available: %u",(unsigned)game.galaxy.systems[game.current].stock[good]);
        gotoxy(0,8);printf("Free bays: %u",(unsigned)(ST_GNAT_CARGO_BAYS-st_game_hold(&game)));
        gotoxy(0,10);printf("Quantity: %u / %u",(unsigned)quantity,(unsigned)maxq);
        gotoxy(0,11);printf("Total: ");print_credits((uint32_t)quantity*price);
        gotoxy(0,14);printf("UP/DN +/-1");
        gotoxy(0,15);printf("LEFT/RIGHT +/-5");
        gotoxy(0,17);printf("A: OK  B: Cancel");
    }else if(page==PAGE_MAP || page==PAGE_WARP){
        STSystem *world=&game.galaxy.systems[target];
        uint8_t wormhole=st_is_wormhole_route(&game.galaxy,game.current,target);
        uint8_t dist=st_rounded_distance(&game.galaxy.systems[game.current],world);
        gotoxy(0,3);printf("Target: %s",st_system_names[target]);
        gotoxy(0,5);printf("World %u / 120",(unsigned)(target+1u));
        gotoxy(0,6);printf("Tech %u  Govt %u",(unsigned)world->market.tech,
                            (unsigned)world->market.politics);
        gotoxy(0,7);printf("%s",st_politics[world->market.politics].name);
        gotoxy(0,9);printf("Distance: %u",(unsigned)dist);
        gotoxy(0,10);printf("Fuel: %u/14",(unsigned)game.fuel);
        if(wormhole){gotoxy(0,11);printf("Wormhole fee: %u",ST_WORMHOLE_TAX);}
        else {gotoxy(0,11);printf("Fuel cost: %u",(unsigned)dist);}
        if(page==PAGE_MAP){
            gotoxy(0,14);printf("UP/DOWN: Nearby");
            gotoxy(0,16);printf("A: WARP? B: BACK");
        }else{
            gotoxy(0,14);printf("Confirm voyage?");
            gotoxy(0,16);printf("A: WARP B: BACK");
        }
    }else if(page==PAGE_SHIP){
        gotoxy(0,3);printf("GNAT MK I");
        gotoxy(0,5);printf("Cargo: %u/15",(unsigned)st_game_hold(&game));
        gotoxy(0,6);printf("Fuel: %u / 14",(unsigned)game.fuel);
        gotoxy(0,8);printf("Fuel cost: %u cr",ST_GNAT_FUEL_PRICE);
        gotoxy(0,9);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,12);printf("A: Fill tanks");
        gotoxy(0,15);printf("B: Back");
        gotoxy(0,16);printf("START: SAVE");
        gotoxy(0,17);printf("Full shipyard: TODO");
    }
}
static void start_new(void){
    cls();
    gotoxy(0,5);printf("Creating galaxy...");
    if(st_game_new(&game,ticks ^ 0xBEEF1234UL,2)){
        good=0;menu_item=0;tab_sell=0;
        target=game.current;choose_target(1);
        page=PAGE_HUB;
        st_sram_save(&game);
        saved_game_available=1;
    }else{
        page=PAGE_TITLE;
    }
    draw();
}
static void press(uint8_t key){
    uint8_t limit;
    if(page==PAGE_TITLE){
        if(key & J_START)start_new();
        else if((key & J_A) && st_sram_load(&game)){
            page=PAGE_HUB;good=0;menu_item=0;tab_sell=0;
            target=game.current;choose_target(1);draw();
        }
        return;
    }
    if(key & J_START){st_sram_save(&game);saved_game_available=1;
        page=PAGE_HUB;draw();return;
    }
    if(page==PAGE_HUB){
        if(key & J_UP)menu_item=menu_item?menu_item-1:2;
        if(key & J_DOWN)menu_item=(uint8_t)((menu_item+1u)%3u);
        if(key & J_A){
            page=menu_item==0?PAGE_MARKET:(menu_item==1?PAGE_MAP:PAGE_SHIP);
            if(page==PAGE_MAP){target=game.current;choose_target(1);}
        }
    }else if(page==PAGE_MARKET){
        if(key & J_UP)good=good?good-1:ST_GOODS-1;
        if(key & J_DOWN)good=(uint8_t)((good+1u)%ST_GOODS);
        if(key & (J_LEFT|J_RIGHT|J_SELECT))tab_sell^=1u;
        if(key & J_B)page=PAGE_HUB;
        if(key & J_A){
           if(max_trade_quantity()>0){quantity=1;page=PAGE_TRADE;}
        }
    }else if(page==PAGE_TRADE){
        limit=max_trade_quantity();
        if(key & J_B)page=PAGE_MARKET;
        if(key & J_A){
           if(limit && quantity>0){
              if(tab_sell)st_game_sell(&game,good,quantity);
              else st_game_buy(&game,good,quantity);
              st_sram_save(&game);saved_game_available=1;
           }
           page=PAGE_MARKET;
        }
        if(key & J_UP && quantity<limit)quantity++;
        if(key & J_DOWN && quantity>1)quantity--;
        if(key & J_RIGHT)quantity=(uint8_t)(quantity+5u>limit?limit:quantity+5u);
        if(key & J_LEFT)quantity=quantity>5u?(uint8_t)(quantity-5u):1;
    }else if(page==PAGE_MAP){
        if(key & J_UP)choose_target(0);
        if(key & J_DOWN)choose_target(1);
        if(key & J_B)page=PAGE_HUB;
        if(key & J_A)page=PAGE_WARP;
    }else if(page==PAGE_WARP){
        if(key & J_B)page=PAGE_MAP;
        if(key & J_A){
            uint8_t rc=st_game_travel(&game,target);
            if(rc==ST_TRADE_OK){page=PAGE_HUB;good=0;
                st_sram_save(&game);saved_game_available=1;}
            else page=PAGE_MAP; /* failed travel leaves all state intact */
        }
    }else if(page==PAGE_SHIP){
        if(key & J_B)page=PAGE_HUB;
        if(key & J_A){
            if(st_game_refuel(&game,ST_GNAT_FUEL_TANK)==ST_TRADE_OK){
                st_sram_save(&game);saved_game_available=1;
            }
        }
    }
    draw();
}
void main(void){
    DISPLAY_ON;
    saved_game_available=st_sram_has_save();
    draw();
    while(1){
        uint8_t keys,hit;
        wait_vbl_done();
        ++ticks;
        keys=joypad();hit=(uint8_t)(keys & (uint8_t)~last_keys);
        last_keys=keys;
        if(hit)press(hit);
    }
}
