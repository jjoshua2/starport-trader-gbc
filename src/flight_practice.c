/* Deterministic, optional first-flight drills. No STGame instance or
 * pointer, no RNG, no SRAM, no profile flags, no hidden market hints.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 13
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "flight_practice.h"
#include "ui_input.h"
#include "ui_colors.h"
#include "game.h" /* share actual fast-cadence constant only */

enum { OFF, PORT_A, BUY, BUY_QTY, DEPART, MAP, WARP, PORT_B, SELL,
       SELL_QTY, SERVICE, EQUIP, FIT, COMBAT, AUTO_READY, AUTO_RUN,
       SAVE, DONE };
enum { BOOST_SEEN=1u, RELEASE_SEEN=2u };
/* Eleven bytes of transient state; deliberately not a saved career. */
static uint8_t stage,choice,quantity,cargo,fuel,hull,rounds,flags,started;
static uint16_t credits;
static const palette_color_t practice_palette[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
#define CAPACITY 5u
#define BUY_PRICE 20u
#define SELL_PRICE 35u
#define FULL_FUEL 14u
#define FULL_HULL 100u
#define LASER_PRICE 2000u

void st_practice_begin(void) __banked {
    stage=PORT_A;choice=0u;quantity=1u;cargo=0u;fuel=10u;hull=100u;
    credits=3000u;rounds=flags=started=0u;
}
void st_practice_end(void) __banked {stage=OFF;}
static uint8_t move_to(uint8_t next){
    stage=next;
    return 2u;
}
static uint8_t distance(void){return choice?9u:6u;}
static uint16_t service_cost(void){
    uint16_t cost=0u;
    if(choice!=1u)cost=(FULL_FUEL-fuel)*2u;
    if(choice!=0u)cost+=FULL_HULL-hull;
    return cost;
}
static void line(uint8_t row,const char *str){
    gotoxy(0,row);printf("%s",str);
}
static void cash_line(void){
    gotoxy(0,4);printf("Credits: %u",(unsigned)credits);
}
static void cargo_line(void){
    gotoxy(0,5);printf("Water: %u/%u bays",(unsigned)cargo,(unsigned)CAPACITY);
}
static void qty_values(void){
    uint8_t limit=stage==BUY_QTY?CAPACITY:cargo;
    uint8_t price=stage==BUY_QTY?BUY_PRICE:SELL_PRICE;
    fill_bkg_rect(0,8u,20u,3u,0u);
    gotoxy(0,8);printf("Quantity: %u/%u",(unsigned)quantity,(unsigned)limit);
    gotoxy(0,9);printf("Total: %u cr",(unsigned)quantity*price);
    if(stage==SELL_QTY){gotoxy(0,10);printf("Profit: +%u cr",(unsigned)quantity*(SELL_PRICE-BUY_PRICE));}
}
/* Update just two numeric tiles; never blank a visible revealed result.
 * A fixed two-digit field also avoids leftover glyphs at 9 -> 10. */
static void auto_round(void){
    gotoxy(7u,4u);
    putchar('0'+rounds/10u);
    putchar('0'+rounds%10u);
}
static void auto_status(void){
    line(10u,flags&BOOST_SEEN?"Boost: DONE":"Boost: TRY ");
    line(11u,flags&RELEASE_SEEN?"Release: DONE":"Release: TRY ");
}
uint8_t st_practice_draw(void) __banked {
    uint8_t title;
    if(stage==OFF)return 0u;
    set_bkg_palette(0u,1u,practice_palette);
    st_ui_colors_begin(1u);
    title=stage<=BUY_QTY?1u:stage<=WARP?2u:stage<=SELL_QTY?3u:
          stage<=FIT?4u:stage<=AUTO_RUN?5u:6u;
    gotoxy(0,0);printf("FLIGHT DRILL %u/6",(unsigned)title);
    line(1u,"SIMULATION - NO SAVE");
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    st_ui_color_row(2u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_INFO);
    switch(stage){
    case PORT_A:
        line(2u,"TRAINING PORT A");cash_line();cargo_line();
        line(7u,"Practice a small");
        line(8u,"purchase of Water.");
        line(11u,"Keep cash and space.");
        line(14u,"LEFT / A: MARKET");
        break;
    case BUY:
        line(2u,"BUY MARKET");cash_line();cargo_line();
        line(8u,"> Water       20 cr");
        line(10u,"Stock: 10");
        line(14u,"A: CHOOSE QUANTITY");
        break;
    case BUY_QTY: case SELL_QTY:
        line(2u,stage==BUY_QTY?"BUY WATER":"SELL WATER");
        cash_line();cargo_line();
        gotoxy(0,6);printf("Price: %u cr",(unsigned)(stage==BUY_QTY?BUY_PRICE:SELL_PRICE));
        qty_values();
        line(12u,"UP/DOWN: +/-1");
        line(13u,"LEFT/RIGHT: +/-5");
        line(14u,"SELECT: MAX / ONE");
        line(16u,"A: CONFIRM");
        line(17u,"B: CANCEL");
        if(stage==SELL_QTY)st_ui_color_row(10u,ST_UI_GOOD);
        return 1u;
    case DEPART:
        line(2u,"TRAINING PORT A");cash_line();cargo_line();
        gotoxy(0,6);printf("Fuel: %u/14",(unsigned)fuel);
        line(9u,"Cargo aboard!");
        line(11u,"Pick a reachable");
        line(12u,"world, check fuel.");
        line(14u,"RIGHT / A: MAP");
        break;
    case MAP:
        line(2u,"TRAINING NAVIGATOR");
        gotoxy(0,4);printf("Fuel range: %u pc",(unsigned)fuel);
        gotoxy(0,7);printf("%c Boreal       6 pc",choice?' ':'>');
        gotoxy(0,8);printf("%c Cinder       9 pc",choice?'>':' ');
        line(10u," Distant     17 OUT");
        line(12u,"Only reachable");
        line(13u,"worlds selectable.");
        line(15u,"UP/DOWN: TARGET");
        line(16u,"A: CHECK ROUTE");
        st_ui_color_row(7u+choice,ST_UI_INFO);
        st_ui_color_row(10u,ST_UI_CAUTION);
        break;
    case WARP:
        line(2u,choice?"WARP TO CINDER":"WARP TO BOREAL");
        gotoxy(0,5);printf("Distance: %u pc",(unsigned)distance());
        gotoxy(0,6);printf("Fuel left: %u pc",(unsigned)(fuel-distance()));
        line(8u,"Known fees: 0 cr");
        line(11u,"Actual encounters");
        line(12u,"can change a voyage.");
        line(16u,"A: WARP");
        line(17u,"B: CANCEL");
        return 1u;
    case PORT_B:
        line(2u,"TRAINING PORT B");cash_line();cargo_line();
        line(9u,"You've arrived.");
        line(11u,"Open local market.");
        line(14u,"LEFT / A: MARKET");
        break;
    case SELL:
        line(2u,choice?"SELL MARKET":"BUY MARKET");cash_line();cargo_line();
        line(8u,choice?"> Water       35 cr":"  Water       40 cr");
        line(10u,"Paid: 20 cr/unit");
        line(12u,"R: SELL   L: BUY");
        line(14u,choice?"A: CHOOSE QUANTITY":"RIGHT: SELL FIRST");
        break;
    case SERVICE:
        line(2u,"SERVICE SHIP");cash_line();
        gotoxy(0,5);printf("Fuel: %u/14",(unsigned)fuel);
        gotoxy(0,6);printf("Hull: %u/100",(unsigned)hull);
        if(fuel==FULL_FUEL && hull==FULL_HULL){
            line(9u,"Service complete.");
            line(14u,"A: CONTINUE");
            st_ui_color_row(9u,ST_UI_GOOD);
        }else{
            gotoxy(0,8);printf("%c Fuel",choice==0u?'>':' ');
            gotoxy(0,9);printf("%c Repair",choice==1u?'>':' ');
            gotoxy(0,10);printf("%c Fuel + repair",choice==2u?'>':' ');
            gotoxy(0,12);printf("Total: %u cr",(unsigned)service_cost());
            line(14u,"A: BUY SERVICE");
            line(16u,"UP/DOWN: SELECT");
            st_ui_color_row(8u+choice,ST_UI_INFO);
        }
        break;
    case EQUIP:
        line(2u,"SHIPYARD EQUIPMENT");cash_line();
        line(6u,"Free weapon slot");
        line(8u,"> Pulse laser");
        line(9u,"Price: 2000 cr");
        line(11u,"Fit a practice");
        line(12u,"weapon for combat.");
        line(14u,"A: CHECK PURCHASE");
        break;
    case FIT:
        line(2u,"BUY PULSE LASER?");
        line(6u,"Cost: 2000 cr");
        gotoxy(0,8);printf("Left: %u cr",(unsigned)(credits-LASER_PRICE));
        line(16u,"A: CONFIRM");
        line(17u,"B: CANCEL");
        return 1u;
    case COMBAT:
        line(2u,"PRACTICE CONTACT");
        line(4u,"Pulse laser fitted");
        line(6u,"Training drone");
        gotoxy(0,8);printf("%c Attack",choice?' ':'>');
        gotoxy(0,9);printf("%c Retreat",choice?'>':' ');
        line(10u,"UP/DOWN: ACTION");
        st_ui_color_row(8u+choice,ST_UI_INFO);
        line(11u,"A: ONE ROUND");
        line(12u,"B: RETREAT");
        line(14u,"No real damage.");
        line(16u,"SELECT: AUTO ATTACK");
        line(17u,"Auto enabled here.");
        return 1u;
    case AUTO_READY: case AUTO_RUN:
        line(2u,stage==AUTO_RUN?"AUTO ATTACK":"AUTO PAUSED");
        line(4u,"Round: 00");auto_round();auto_status();
        line(6u,"HOLD RIGHT: FAST");
        line(7u,"RELEASE: MEDIUM");
        line(8u,"OTHER KEYS: STOP");
        if(stage==AUTO_RUN){
            line(14u,"B: STOP REPEATING");
        }else{
            line(13u,"SELECT: AUTO ATTACK");
            line(14u,"A: ONE ROUND");
            line(16u,"B: RETREAT / NEXT");
        }
        st_ui_color_row(2u,stage==AUTO_RUN?ST_UI_INFO:ST_UI_CAUTION);
        return 1u;
    case SAVE:
        line(2u,"SAFE AT PORT");cash_line();
        line(7u,"START saves a real");
        line(8u,"career at the port.");
        line(10u,"Practice never");
        line(11u,"writes the cartridge.");
        line(15u,"START: SAVE (SIM)");
        break;
    case DONE:
        line(2u,"DRILL COMPLETE");
        line(6u,"No career changed.");
        line(8u,"Trade, travel and");
        line(9u,"combat controls.");
        line(11u,"Replay any time.");
        line(15u,"A / B: BACK TO HELP");
        st_ui_color_row(2u,ST_UI_GOOD);
        return 1u;
    default: break;
    }
    line(17u,"B: BACK / EXIT");
    return 1u;
}
uint8_t st_practice_repeat(void) __banked {
    return stage==BUY_QTY || stage==SELL_QTY?J_UP|J_DOWN|J_LEFT|J_RIGHT:0u;
}
uint8_t st_practice_poll(uint8_t keys,uint8_t hit) __banked {
    uint8_t limit;
    if(stage==OFF)return 0u;
    if(stage==AUTO_RUN){
        /* Same momentary override / fresh edge priority as real combat.
         * No speculative result exists: publish only a scripted counter. */
        if(hit & (uint8_t)~J_RIGHT)return move_to(AUTO_READY);
        if(keys & (uint8_t)~J_RIGHT)return 1u;
        if((uint8_t)((uint8_t)sys_time-started)<((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:30u))return 1u;
        keys=joypad();
        if(keys & (uint8_t)~J_RIGHT)return move_to(AUTO_READY);
        if((uint8_t)((uint8_t)sys_time-started)<((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:30u))return 1u;
        if(rounds>=99u)return move_to(AUTO_READY);
        ++rounds;started=(uint8_t)sys_time;
        limit=flags;
        if(keys&J_RIGHT)flags|=BOOST_SEEN;
        else if(flags&BOOST_SEEN)flags|=RELEASE_SEEN;
        auto_round();
        if(limit!=flags)auto_status();
        return 1u;
    }
    if(!hit)return 1u;
    if(hit&J_B){
        switch(stage){
        case BUY: return move_to(PORT_A);
        case BUY_QTY:return move_to(BUY);
        case MAP:return move_to(DEPART);
        case WARP:return move_to(MAP);
        case SELL:return move_to(PORT_B);
        case SELL_QTY:return move_to(SELL);
        case FIT:return move_to(EQUIP);
        case COMBAT:case AUTO_READY:return move_to(SAVE);
        default:return move_to(OFF);
        }
    }
    switch(stage){
    case PORT_A:if(hit&(J_LEFT|J_A))return move_to(BUY);break;
    case BUY:if(hit&J_A){quantity=1u;return move_to(BUY_QTY);}break;
    case BUY_QTY:case SELL_QTY:
        limit=stage==BUY_QTY?CAPACITY:cargo;
        if(hit&J_A){
            if(stage==BUY_QTY){cargo=quantity;credits-=quantity*BUY_PRICE;return move_to(DEPART);}
            cargo-=quantity;credits+=quantity*SELL_PRICE;
            if(cargo)return move_to(SELL);
            hull=80u;choice=2u;return move_to(SERVICE);
        }
        if(hit&J_SELECT)quantity=st_ui_quantity_toggle_max(quantity,limit);
        else if(hit&J_UP)quantity=st_ui_quantity(quantity,limit,1);
        else if(hit&J_DOWN)quantity=st_ui_quantity(quantity,limit,-1);
        else if(hit&J_RIGHT)quantity=st_ui_quantity(quantity,limit,5);
        else if(hit&J_LEFT)quantity=st_ui_quantity(quantity,limit,-5);
        else break;
        qty_values();break;
    case DEPART:if(hit&(J_RIGHT|J_A)){choice=0u;return move_to(MAP);}break;
    case MAP:
        if(hit&J_A)return move_to(WARP);
        if(hit&(J_UP|J_DOWN)){choice^=1u;return 2u;}break;
    case WARP:
        if(hit&J_A){fuel-=distance();choice=0u;return move_to(PORT_B);}break;
    case PORT_B:if(hit&(J_LEFT|J_A))return move_to(SELL);break;
    case SELL:
        if(hit&J_RIGHT){choice=1u;return 2u;}
        if(hit&J_LEFT){choice=0u;return 2u;}
        if((hit&J_A) && choice){quantity=1u;return move_to(SELL_QTY);}break;
    case SERVICE:
        if(hit&J_A){
            if(fuel==FULL_FUEL && hull==FULL_HULL)return move_to(EQUIP);
            credits-=service_cost();
            if(choice!=1u)fuel=FULL_FUEL;
            if(choice!=0u)hull=FULL_HULL;
            return 2u;
        }
        if(hit&J_UP){choice=choice?choice-1u:2u;return 2u;}
        if(hit&J_DOWN){choice=(choice+1u)%3u;return 2u;}break;
    case EQUIP:if(hit&J_A)return move_to(FIT);break;
    case FIT:if(hit&J_A){credits-=LASER_PRICE;choice=0u;return move_to(COMBAT);}break;
    case COMBAT:
        if(hit&J_A){if(choice)return move_to(SAVE);rounds=1u;return move_to(AUTO_READY);}
        if(hit&J_SELECT){rounds=1u;started=(uint8_t)sys_time;return move_to(AUTO_RUN);}
        if(hit&(J_UP|J_DOWN)){choice^=1u;return 2u;}break;
    case AUTO_READY:
        if(hit&J_SELECT){started=(uint8_t)sys_time;return move_to(AUTO_RUN);}
        if(hit&J_A){if(rounds<99u)++rounds;auto_round();}break;
    case SAVE:if(hit&J_START)return move_to(DONE);break;
    case DONE:if(hit&J_A)return move_to(OFF);break;
    default:break;
    }
    return 1u;
}
