/* Deterministic, optional first-flight drills. No STGame instance or
 * pointer, no RNG or hidden market hints. Only integrated Flight School
 * completion publishes its existing per-player achievement token; the
 * simulated career and ordinary practice never enter real storage.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 13
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "flight_practice.h"
#include "audio.h"
#include "ui_input.h"
#include "ui_colors.h"
#include "approach.h"
#include "ui_controls.h"
#include "game.h" /* share actual fast-cadence constant only */
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#include "pilot_ui.h"
static uint8_t award_status;
#endif

enum { OFF, PORT_A, BUY, BUY_QTY, DEPART, MAP, WARP, PORT_B, SELL,
       SELL_QTY, SERVICE, EQUIP, FIT, COMBAT, AUTO_READY, AUTO_RUN,
       SAVE, DONE };
/* Eleven bytes of transient state; deliberately not a saved career. */
static uint8_t stage,choice,quantity,cargo,fuel,hull,rounds,fast,started;
static uint16_t credits;
#if defined(ST_ACHIEVEMENT_SAVE_LAB) || defined(ST_ACHIEVEMENT_LAB)
static uint8_t completed;
uint8_t st_practice_take_completed(void) __banked {uint8_t result=completed;completed=0u;return result;}
#endif
static const palette_color_t practice_palette[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
#define CAPACITY 5u
#define BUY_PRICE 20u
#define SELL_PRICE 35u
#define FULL_FUEL 14u
#define FULL_HULL 100u
#define LASER_PRICE 2000u
#define DRONE_ROUNDS 50u

void st_practice_begin(void) __banked {
#if defined(ST_ACHIEVEMENT_SAVE_LAB) || defined(ST_ACHIEVEMENT_LAB)
    completed=0u;
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
    award_status=ST_ACH_TRAINING_FAILED;
#endif
    stage=PORT_A;choice=0u;quantity=1u;cargo=0u;fuel=10u;hull=100u;
    credits=3000u;rounds=fast=started=0u;
}
void st_practice_end(void) __banked {stage=OFF;}
uint8_t st_practice_active(void) __banked {return stage!=OFF;}
static uint8_t move_to(uint8_t next){
#if defined(ST_ACHIEVEMENT_SAVE_LAB) || defined(ST_ACHIEVEMENT_LAB)
    if(stage==SAVE && next==DONE){
        completed=1u;
#ifdef ST_ACHIEVEMENT_REVIEW
        award_status=st_ach_live_training();completed=0u;
#endif
    }
#endif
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
static void round_progress(void){
    gotoxy(0,4);printf("Round: 00/%u",(unsigned)DRONE_ROUNDS);
    auto_round();
}
/* Hold and release are speed controls, not objectives. Show the current
 * speed and the opposite gesture, even between revealed rounds. */
static void auto_speed(void){
    line(7u,fast?"Speed: Fast  ":"Speed: Medium");
    line(8u,fast?"Let go for Medium  ":"Hold Right for Fast");
}
static uint8_t attack_round(void){
    if(++rounds==DRONE_ROUNDS){
        st_audio_play(ST_AUDIO_WIN);
        return move_to(SAVE);
    }
    st_audio_play(ST_AUDIO_COMBAT);
    auto_round();
    return 1u;
}
uint8_t st_practice_draw(void) __banked {
    uint8_t title,a=ST_CTL_NONE,b=ST_CTL_EXIT;
    if(stage==OFF)return 0u;
    set_bkg_palette(0u,1u,practice_palette);
    st_ui_colors_begin(1u);
    title=stage<=BUY_QTY?1u:stage<=WARP?2u:stage<=SELL_QTY?3u:
          stage<=FIT?4u:stage<=AUTO_RUN?5u:6u;
    gotoxy(0,0);printf("FLIGHT DRILL %u/6",(unsigned)title);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_first_flight && stage==PORT_A)line(0u,"FLIGHT SCHOOL 1/6");
    line(1u,"SIMULATED CAREER");
#else
    line(1u,"SIMULATION - NO SAVE");
#endif
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    st_ui_color_row(2u,ST_UI_HEADING);
    /* Practice art shares the info and caution palettes and BG1 0..39. Palette 7 and
     * the console's BG0 keycaps 95/96 are free on all drill stages. */
    switch(stage){
    case PORT_A:
        line(2u,"TRAINING PORT A");cash_line();cargo_line();
        line(7u,"Practice a small");
        line(8u,"purchase of Water.");
        st_practice_panel(ART_DOCK,9u);
        line(11u,"Keep cash and space.");
#ifdef ST_ACHIEVEMENT_REVIEW
        line(12u,"Only Flight School");
        line(13u,"uses real storage.");
        if(st_first_flight){
            line(16u,"B: Skip to skills");
            st_ui_color_row(16u,ST_UI_CAUTION);
            b=ST_CTL_SKIP;
        }
#endif
        line(14u,"Left: Market");a=ST_CTL_MARKET;
        break;
    case BUY:
        line(2u,"BUY MARKET");cash_line();cargo_line();
        line(8u,"> Water       20 cr");
        line(10u,"Stock: 10");
        st_practice_panel(ART_WATER,11u);
        a=ST_CTL_QUANTITY;b=ST_CTL_BACK;
        break;
    case BUY_QTY: case SELL_QTY:
        line(2u,stage==BUY_QTY?"BUY WATER":"SELL WATER");
        cash_line();cargo_line();
        gotoxy(0,6);printf("Price: %u cr",(unsigned)(stage==BUY_QTY?BUY_PRICE:SELL_PRICE));
        st_practice_panel(ART_WATER,15u);
        qty_values();
        line(12u,"Up/Down: +/-1");
        line(13u,"Left/Right: +/-5");
        line(14u,"Select: Max / 1");
        a=stage==BUY_QTY?ST_CTL_BUY:ST_CTL_SELL;b=ST_CTL_CANCEL;
        if(stage==SELL_QTY)st_ui_color_row(10u,ST_UI_GOOD);
        break;
    case DEPART:
        line(2u,"TRAINING PORT A");cash_line();cargo_line();
        gotoxy(0,6);printf("Fuel: %u/14",(unsigned)fuel);
        st_practice_panel(ART_DOCK,7u);
        line(9u,"Cargo aboard!");
        line(11u,"Pick a reachable");
        line(12u,"world, check fuel.");
        line(14u,"Right: Map");a=ST_CTL_MAP;
        break;
    case MAP:
        line(2u,"TRAINING NAVIGATOR");
        gotoxy(0,4);printf("Fuel range: %u pc",(unsigned)fuel);
        st_practice_panel(ART_ROUTE,5u);
        gotoxy(0,7);printf("%c Boreal       6 pc",choice?' ':'>');
        gotoxy(0,8);printf("%c Cinder       9 pc",choice?'>':' ');
        line(10u," Distant     17 OUT");
        line(12u,"Only reachable");
        line(13u,"worlds selectable.");
        line(15u,"Up/Down: Target");a=ST_CTL_ROUTE;b=ST_CTL_BACK;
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
        st_practice_panel(ART_ROUTE,9u);
        a=ST_CTL_WARP;b=ST_CTL_CANCEL;
        break;
    case PORT_B:
        line(2u,"TRAINING PORT B");cash_line();cargo_line();
        line(9u,"You've arrived.");
        st_practice_panel(ART_DOCK,6u);
        line(11u,"Open local market.");
        line(14u,"Left: Market");a=ST_CTL_MARKET;
        break;
    case SELL:
        line(2u,choice?"SELL MARKET":"BUY MARKET");cash_line();cargo_line();
        line(8u,choice?"> Water       35 cr":"  Water       40 cr");
        st_practice_panel(ART_WATER,6u);
        line(10u,"Paid: 20 cr/unit");
        line(12u,"Sell all your Water.");
        if(choice){
            line(14u,"Left: Open Buy tab");
            a=ST_CTL_QUANTITY;
        }else{
            line(14u,"Right: Open Sell tab");
            st_ui_color_row(14u,ST_UI_INFO);
        }
        b=ST_CTL_BACK;
        break;
    case SERVICE:
        st_practice_panel(ART_DOCK,13u);
        line(2u,"SERVICE SHIP");cash_line();
        gotoxy(0,5);printf("Fuel: %u/14",(unsigned)fuel);
        gotoxy(0,6);printf("Hull: %u/100",(unsigned)hull);
        if(fuel==FULL_FUEL && hull==FULL_HULL){
            line(9u,"Service complete.");
            a=ST_CTL_NEXT;
            st_ui_color_row(9u,ST_UI_GOOD);
        }else{
            gotoxy(0,8);printf("%c Fuel",choice==0u?'>':' ');
            gotoxy(0,9);printf("%c Repair",choice==1u?'>':' ');
            gotoxy(0,10);printf("%c Fuel + repair",choice==2u?'>':' ');
            gotoxy(0,12);printf("Total: %u cr",(unsigned)service_cost());
            a=ST_CTL_SERVICE;
            line(16u,"Up/Down: Select");
            st_ui_color_row(8u+choice,ST_UI_INFO);
        }
        break;
    case EQUIP:
        st_practice_panel(ART_LASER,13u);
        line(2u,"SHIPYARD EQUIPMENT");cash_line();
        line(6u,"Free weapon slot");
        line(8u,"> Pulse laser");
        line(9u,"Price: 2000 cr");
        line(11u,"Fit a practice");
        line(12u,"weapon for combat.");
        a=ST_CTL_SELECT;
        break;
    case FIT:
        line(2u,"BUY PULSE LASER?");
        line(6u,"Cost: 2000 cr");
        gotoxy(0,8);printf("Left: %u cr",(unsigned)(credits-LASER_PRICE));
        st_practice_panel(ART_LASER,10u);
        a=ST_CTL_BUY;b=ST_CTL_CANCEL;
        break;
    case COMBAT:
        line(2u,"PRACTICE CONTACT");
        line(3u,"Pulse laser fitted");
        line(4u,"Training drone");
        st_practice_panel(ART_DRONE,5u);
        gotoxy(0,8);printf("%c Attack",choice?' ':'>');
        gotoxy(0,9);printf("%c Retreat",choice?'>':' ');
        line(10u,"Up/Down: Action");
        st_ui_color_row(8u+choice,ST_UI_INFO);
        gotoxy(0,12);printf("Win in %u rounds.",(unsigned)DRONE_ROUNDS);
        line(14u,"No real damage.");
        line(15u,"Auto enabled here.");
        line(16u,"Select: Auto attack");
        a=choice?ST_CTL_RETREAT:ST_CTL_ATTACK;b=ST_CTL_RETREAT;
        break;
    case AUTO_READY: case AUTO_RUN:
        st_practice_panel(ART_DRONE,15u);
        line(2u,stage==AUTO_RUN?"AUTO ATTACK":"AUTO PAUSED");
        round_progress();
        gotoxy(0,5);printf("Win at round %u.",(unsigned)DRONE_ROUNDS);
        if(stage==AUTO_RUN){
            auto_speed();
            st_ui_color_row(7u,ST_UI_INFO);
            line(11u,"Any other button");
            line(12u,"pauses auto attack.");
            b=ST_CTL_STOP;
        }else{
            line(7u,"A: One round only");
            line(8u,"Select: Auto attack");
            st_ui_color_row(8u,ST_UI_INFO);
            line(9u,"Retreat ends combat.");
            line(11u,"During auto attack");
            line(12u,"Hold Right for Fast");
            line(13u,"Let go for Medium");
            a=ST_CTL_ATTACK;b=ST_CTL_RETREAT;
        }
        st_ui_color_row(2u,stage==AUTO_RUN?ST_UI_INFO:ST_UI_CAUTION);
        break;
    case SAVE:
        line(2u,"SAFE AT PORT");cash_line();
        if(rounds==DRONE_ROUNDS){
            line(5u,"Drone defeated!");
            gotoxy(0,6);printf("Round: %u/%u",(unsigned)rounds,(unsigned)DRONE_ROUNDS);
            st_ui_color_row(5u,ST_UI_GOOD);
        }
        line(7u,"Port: Tap Start to");
        line(8u,"save a real career.");
#ifdef ST_ACHIEVEMENT_REVIEW
        line(10u,"Only Flight School");
        line(11u,"uses real storage.");
#else
        line(10u,"Practice never");
        line(11u,"writes cartridge.");
#endif
        st_practice_panel(ART_SAVE,12u);
        line(15u,"Start: Save (sim)");
        break;
    case DONE:
        line(2u,"DRILL COMPLETE");
        st_practice_panel(ART_SAVE,3u);
        line(6u,"No career changed.");
        line(8u,"Trade, travel and");
        line(9u,"combat controls.");
        a=ST_CTL_DONE;b=ST_CTL_BACK;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(award_status==ST_ACH_TRAINING_FAILED){
            line(11u,"Flight School award");
            line(12u,"Not saved. Retry?");
            st_ui_color_row(11u,ST_UI_CAUTION);
            st_ui_color_row(12u,ST_UI_CAUTION);
            a=ST_CTL_RETRY;
        }else if(award_status==ST_ACH_TRAINING_NEW){
            line(11u,"* FLIGHT SCHOOL! *");line(12u,"Achievement earned");st_ui_color_row(11u,ST_UI_CAUTION);
        }
        else
#endif
        line(11u,"Replay any time.");
#ifdef ST_ACHIEVEMENT_REVIEW
        if(award_status==ST_ACH_TRAINING_FAILED)line(15u,st_first_flight?"B: Go to skills":"Back opens guide.");
        else
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
        line(15u,st_first_flight?"Next: Skill points":"Return to guide");
#else
        line(15u,"Return to guide");
#endif
        st_ui_color_row(2u,ST_UI_GOOD);
        break;
    default: break;
    }
    st_ui_action_footer(a,b,7u);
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
        if(hit & (uint8_t)~J_RIGHT){st_audio_play(ST_AUDIO_CANCEL);return move_to(AUTO_READY);}
        if(keys & (uint8_t)~J_RIGHT)return 1u;
        if(fast!=(keys&J_RIGHT)){fast=keys&J_RIGHT;auto_speed();}
        if((uint8_t)((uint8_t)sys_time-started)<((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:30u))return 1u;
        keys=joypad();
        if(keys & (uint8_t)~J_RIGHT)return move_to(AUTO_READY);
        if((uint8_t)((uint8_t)sys_time-started)<((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:30u))return 1u;
        started=(uint8_t)sys_time;
        return attack_round();
    }
    if(!hit)return 1u;
    if(hit&J_B)st_audio_play(ST_AUDIO_CANCEL);
    else if(hit&(J_A|J_SELECT|J_START))st_audio_play(ST_AUDIO_CONFIRM);
    else if(hit&(J_UP|J_DOWN|J_LEFT|J_RIGHT))st_audio_play(ST_AUDIO_MOVE);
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
            st_audio_play(stage==BUY_QTY?ST_AUDIO_TRADE:ST_AUDIO_SELL);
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
        if(hit&J_A){fuel-=distance();choice=0u;st_audio_play(ST_AUDIO_WARP);return move_to(PORT_B);}break;
    case PORT_B:if(hit&(J_LEFT|J_A))return move_to(SELL);break;
    case SELL:
        if(hit&J_RIGHT){choice=1u;return 2u;}
        if(hit&J_LEFT){choice=0u;return 2u;}
        if((hit&J_A) && choice){quantity=1u;return move_to(SELL_QTY);}break;
    case SERVICE:
        if(hit&J_A){
            if(fuel==FULL_FUEL && hull==FULL_HULL)return move_to(EQUIP);
            credits-=service_cost();
            st_audio_play(choice==2u?ST_AUDIO_SERVICE:(choice?ST_AUDIO_REPAIR:ST_AUDIO_FUEL));
            if(choice!=1u)fuel=FULL_FUEL;
            if(choice!=0u)hull=FULL_HULL;
            return 2u;
        }
        if(hit&J_UP){choice=choice?choice-1u:2u;return 2u;}
        if(hit&J_DOWN){choice=(choice+1u)%3u;return 2u;}break;
    case EQUIP:if(hit&J_A)return move_to(FIT);break;
    case FIT:if(hit&J_A){credits-=LASER_PRICE;choice=0u;st_audio_play(ST_AUDIO_EQUIP);return move_to(COMBAT);}break;
    case COMBAT:
        if(hit&J_A){
            st_audio_play(choice?ST_AUDIO_EVADE:ST_AUDIO_COMBAT);
            if(choice)return move_to(SAVE);
            rounds=1u;return move_to(AUTO_READY);
        }
        if(hit&J_SELECT){rounds=1u;fast=keys&J_RIGHT;started=(uint8_t)sys_time;st_audio_play(ST_AUDIO_COMBAT);return move_to(AUTO_RUN);}
        if(hit&(J_UP|J_DOWN)){choice^=1u;return 2u;}break;
    case AUTO_READY:
        if(hit&J_SELECT){fast=keys&J_RIGHT;started=(uint8_t)sys_time;return move_to(AUTO_RUN);}
        if(hit&J_A)return attack_round();
        break;
    case SAVE:if(hit&J_START){st_audio_play(ST_AUDIO_SAVE);return move_to(DONE);}break;
    case DONE:
        if(hit&J_A){
#ifdef ST_ACHIEVEMENT_REVIEW
            if(award_status==ST_ACH_TRAINING_FAILED){
                award_status=st_ach_live_training();
                /* Redraw and retain held-button history in the main input loop. */
                return 2u;
            }
#endif
            return move_to(OFF);
        }
        break;
    default:break;
    }
    return 1u;
}
