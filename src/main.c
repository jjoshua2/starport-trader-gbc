#ifdef __SDCC
#pragma bank 5
#endif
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
#include "main_game.h"
#include "sram_gb.h"
#include "galaxy_render.h"
#include "map_projection.h"

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP, PAGE_SHIP_LIST, PAGE_SHIP_CONFIRM, PAGE_GEAR_LIST, PAGE_GEAR_CONFIRM, PAGE_GEAR_SELL, PAGE_GEAR_SELL_CONFIRM, PAGE_SETUP, PAGE_ENCOUNTER, PAGE_DESTROYED, PAGE_BANK };
static STGame game;
static uint8_t page=PAGE_TITLE,menu_item=0,good=0,target=0,tab_sell=0,quantity=1,last_keys=0;
static uint32_t ticks=1UL;
static uint8_t setup_difficulty=2u,setup_selection=0u;
static uint8_t setup_skills[4]={5u,5u,5u,5u};
static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","DIFFICULTY"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};
static uint8_t setup_points_remaining(void){
    uint8_t i,sum=0;
    for(i=0;i<4;i++)sum=(uint8_t)(sum+setup_skills[i]);
    return (uint8_t)(20u-sum);
}
static uint8_t saved_game_available=0;
static uint8_t enc_feedback=ST_ENC_OUTCOME_ADVANCED;
static uint8_t bank_feedback=0u,warp_error=ST_TRADE_OK;
static uint8_t ship_menu=0,chosen_ship=2,gear_category=0,gear_item=0,gear_slot=0,ship_feedback=255;
static const char *const menu_names[4]={"MARKET","GALAXY MAP","SHIPYARD","BANK"};
static const char *const ship_actions[5]={"FILL FUEL","REPAIR HULL","BUY SHIP","BUY EQUIPMENT","SELL EQUIPMENT"};
static const char *const gear_categories[3]={"LASERS","SHIELDS","GADGETS"};
static uint8_t item_count(void){
    if(gear_category==ST_EQUIP_WEAPON)return ST_BUYABLE_WEAPONS;
    if(gear_category==ST_EQUIP_SHIELD)return ST_BUYABLE_SHIELDS;
    return ST_BUYABLE_GADGETS;
}
static const char *gear_name(uint8_t index){
    if(gear_category==ST_EQUIP_WEAPON)return st_weapons[index].name;
    if(gear_category==ST_EQUIP_SHIELD)return st_shields[index].name;
    return st_gadgets[index].name;
}
static uint32_t gear_cost(uint8_t index){
    uint32_t price;
    if(gear_category==ST_EQUIP_WEAPON)price=st_weapons[index].price;
    else if(gear_category==ST_EQUIP_SHIELD)price=st_shields[index].price;
    else price=st_gadgets[index].price;
    return (price*(uint32_t)(100u-game.trader_skill))/100u;
}
static int8_t gear_owned(uint8_t slot){
    if(gear_category==ST_EQUIP_WEAPON)return game.weapon[slot];
    if(gear_category==ST_EQUIP_SHIELD)return game.shield[slot];
    return game.gadget[slot];
}
static void feedback_line(void){
    gotoxy(0,15);
    if(ship_feedback==ST_TRADE_OK)printf("DONE");
    else if(ship_feedback==ST_TRADE_NO_FUNDS)printf("NOT ENOUGH CREDITS");
    else if(ship_feedback==ST_TRADE_NO_SPACE)printf("CARGO TOO FULL");
    else if(ship_feedback==ST_TRADE_NO_SLOT)printf("NO EQUIPMENT SLOTS");
    else if(ship_feedback==ST_TRADE_UNAVAILABLE)printf("NOT SOLD HERE");
}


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
        if(n>st_game_cargo_bays(&game)-st_game_hold(&game))
           n=st_game_cargo_bays(&game)-st_game_hold(&game);
        if(!price)return 0;
        if(n>game.credits/price)n=(uint16_t)(game.credits/price);
    }
    return (uint8_t)(n>75u?75u:n);
}
static void header(void){
    gotoxy(0,0);printf("STARPORT TRADER");
    gotoxy(0,1);printf("%s",st_system_names[game.current]);
}
static uint8_t route_target(uint8_t from,uint8_t to){
    (void)from;
    return st_map_is_reachable(&game,to);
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
    if(page==PAGE_MAP || (page>=PAGE_SHIP && page<=PAGE_GEAR_SELL_CONFIRM))
        set_bkg_palette(0,1,palette_navigator);
    else if(page==PAGE_TITLE || page==PAGE_WARP || page==PAGE_ENCOUNTER || page==PAGE_DESTROYED)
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
        gotoxy(0,13);printf("SELECT: Set skills");
        gotoxy(0,14);printf("Still in development");
        gotoxy(0,16);printf("Combat alpha; quests TBD");
        return;
    }
    if(page==PAGE_SETUP){
        gotoxy(0,0);printf("NEW COMMANDER");
        gotoxy(0,2);printf("Allocate 20 points");
        gotoxy(0,3);printf("Left: %u",(unsigned)setup_points_remaining());
        for(i=0;i<5;i++){
            gotoxy(0,(uint8_t)(5u+i*2u));
            printf("%c%s: ",i==setup_selection?'>':' ',skill_names[i]);
            if(i<4u)printf("%u",(unsigned)setup_skills[i]);
            else printf("%s",level_names[setup_difficulty]);
        }
        gotoxy(0,16);printf("LR CHANGE  UD SELECT");
        gotoxy(0,17);printf("A/START OK  B BACK");
        return;
    }
    header();
    if(page==PAGE_ENCOUNTER){
        const STEncounterSession *enc=&game.encounter.session;
        uint8_t hostile=enc->hostile;
        gotoxy(0,3);printf("SPACE ENCOUNTER");
        gotoxy(0,4);
        if(game.encounter.kind==ST_ENC_PIRATE)printf("PIRATE SHIP");
        else if(game.encounter.kind==ST_ENC_POLICE)printf("POLICE PATROL");
        else printf("TRADING VESSEL");
        gotoxy(0,5);printf("%s",st_shiptypes[enc->opponent.ship.ship_type].name);
        gotoxy(0,7);printf("Your hull: %u",(unsigned)game.hull);
        gotoxy(0,8);printf("Enemy hull: %u",(unsigned)enc->opponent.ship.hull);
        gotoxy(0,9);printf("Battle round: %u",(unsigned)enc->rounds);
        gotoxy(0,11);printf("%s",enc->opponent_fleeing?"Opponent fleeing":(hostile?"Hostile contact":"Contact is neutral"));
        if(enc_feedback==ST_ENC_OUTCOME_INVALID){
            gotoxy(0,12);printf("ACTION UNAVAILABLE");
        }
        gotoxy(0,14);printf("A: %s",hostile?"ATTACK":"PASS");
        gotoxy(0,15);printf("B: FLEE");
        if(!hostile){gotoxy(0,16);printf("SELECT: ATTACK");}
        gotoxy(0,17);printf("START: SAVE");
        return;
    }
    if(page==PAGE_DESTROYED){
        gotoxy(0,4);printf("SHIP DESTROYED");
        gotoxy(0,6);printf("Day %u",(unsigned)game.days);
        gotoxy(0,8);printf("A/B: TITLE");
        gotoxy(0,10);printf("START: TITLE");
        gotoxy(0,14);printf("New game? Use START");
        gotoxy(0,15);printf("on the title screen.");
        return;
    }
    if(page==PAGE_BANK){
        gotoxy(0,3);printf("GALACTIC BANK");
        gotoxy(0,5);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,6);printf("Debt: ");print_credits(game.debt);
        gotoxy(0,8);printf("Loan available:");
        gotoxy(0,9);print_credits(st_game_available_loan(&game));
        gotoxy(0,11);printf("Debt: 10%% / warp");
        gotoxy(0,12);
        if(bank_feedback==1u)printf("Loan received");
        if(bank_feedback==2u)printf("Debt repaid");
        if(bank_feedback==3u)printf("NO FUNDS / LIMIT");
        gotoxy(0,14);printf("A: BORROW 500");
        gotoxy(0,15);printf("SELECT: PAY 500");
        gotoxy(0,16);printf("B: BACK");
        gotoxy(0,17);printf("START: SAVE");
    }else if(page==PAGE_HUB){
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)game.days,(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,5);printf("%s %u/%u bays",st_shiptypes[game.ship_type].name,(unsigned)st_game_hold(&game),(unsigned)st_game_cargo_bays(&game));
        for(i=0;i<4;i++){
           gotoxy(0,(uint8_t)(7+i*2));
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
        gotoxy(0,8);printf("Free bays: %u",(unsigned)(st_game_cargo_bays(&game)-st_game_hold(&game)));
        gotoxy(0,10);printf("Quantity: %u / %u",(unsigned)quantity,(unsigned)maxq);
        gotoxy(0,11);printf("Total: ");print_credits((uint32_t)quantity*price);
        gotoxy(0,14);printf("UP/DN +/-1");
        gotoxy(0,15);printf("LEFT/RIGHT +/-5");
        gotoxy(0,17);printf("A: OK  B: Cancel");
    }else if(page==PAGE_MAP){
        uint8_t wormhole=st_is_wormhole_route(&game.galaxy,game.current,target);
        uint8_t dist=st_rounded_distance(&game.galaxy.systems[game.current],
                                          &game.galaxy.systems[target]);
        gotoxy(0,2);printf("GALAXY NAVIGATOR");
        st_draw_galaxy_map(&game,target);
        gotoxy(0,13);printf("Destination:");
        gotoxy(0,14);printf("%s",st_system_names[target]);
        gotoxy(0,15);
        if(!route_target(game.current,target))printf("NO FUEL / ROUTE");
        else if(wormhole)printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(&game)));
        else printf("%u parsecs  Fuel:%u",(unsigned)dist,(unsigned)game.fuel);
        gotoxy(0,16);printf("A: WARP  B: BACK");
        gotoxy(0,17);printf("UP/DN: NEXT PLANET");
    }else if(page==PAGE_WARP){
        STSystem *world=&game.galaxy.systems[target];
        uint8_t wormhole=st_is_wormhole_route(&game.galaxy,game.current,target);
        uint8_t dist=st_rounded_distance(&game.galaxy.systems[game.current],world);
        gotoxy(0,3);printf("Target: %s",st_system_names[target]);
        gotoxy(0,5);printf("World %u / 120",(unsigned)(target+1u));
        gotoxy(0,6);printf("Tech %u  Govt %u",(unsigned)world->market.tech,
                            (unsigned)world->market.politics);
        gotoxy(0,7);printf("%s",st_politics[world->market.politics].name);
        gotoxy(0,9);printf("Distance: %u",(unsigned)dist);
        gotoxy(0,10);printf("Fuel: %u/%u",(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        if(wormhole){gotoxy(0,11);printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(&game)));}
        else {gotoxy(0,11);printf("Fuel cost: %u",(unsigned)dist);}
        gotoxy(0,13);
        if(warp_error==ST_TRAVEL_DEBT_LIMIT)printf("DEBT LIMIT: NO WARP");
        else if(warp_error!=ST_TRADE_OK)printf("TRAVEL UNAVAILABLE");
        gotoxy(0,14);printf("Confirm voyage?");
        gotoxy(0,16);printf("A: WARP B: BACK");
    }else if(page==PAGE_SHIP){
        const STShipType *ship=&st_shiptypes[game.ship_type];
        gotoxy(0,2);printf("%s SHIPYARD",ship->name);
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Cargo %u/%u  Fuel %u/%u",(unsigned)st_game_hold(&game),
          (unsigned)st_game_cargo_bays(&game),(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,5);printf("Hull: %u/%u",(unsigned)game.hull,(unsigned)ship->hull_strength);
        for(i=0;i<5;i++){
            gotoxy(0,(uint8_t)(8u+i));
            printf("%c%s",ship_menu==i?'>':' ',ship_actions[i]);
        }
        feedback_line();
        gotoxy(0,17);printf("A SELECT  B BACK");
    }else if(page==PAGE_SHIP_LIST || page==PAGE_SHIP_CONFIRM){
        const STShipType *ship=&st_shiptypes[chosen_ship];
        int32_t delta=st_game_ship_delta(&game,chosen_ship);
        gotoxy(0,3);printf("SHIP %u / 10",(unsigned)(chosen_ship+1u));
        gotoxy(0,4);printf("%s",ship->name);
        gotoxy(0,6);printf("Cargo %u  Fuel %u",(unsigned)ship->cargo_bays,(unsigned)ship->fuel_tanks);
        gotoxy(0,7);printf("Hull %u  Fuel/cr %u",(unsigned)ship->hull_strength,(unsigned)ship->fuel_cost);
        gotoxy(0,8);printf("W:%u S:%u G:%u",(unsigned)ship->weapon_slots,
          (unsigned)ship->shield_slots,(unsigned)ship->gadget_slots);
        gotoxy(0,9);printf("Needs tech %u",(unsigned)ship->min_tech);
        gotoxy(0,11);
        if(chosen_ship==game.ship_type)printf("CURRENT SHIP");
        else if(game.galaxy.systems[game.current].market.tech<ship->min_tech)
             printf("NOT SOLD HERE");
        else if(delta<0){printf("Refund: ");print_credits((uint32_t)(-delta));}
        else {printf("Cost: ");print_credits((uint32_t)delta);}
        gotoxy(0,14);printf("Cr: ");print_credits(game.credits);
        gotoxy(0,16);
        if(page==PAGE_SHIP_CONFIRM)printf("A: CONFIRM TRADE");
        else printf("UP/DN: NEXT SHIP");
        gotoxy(0,17);printf("A: OK   B: BACK");
    }else if(page==PAGE_GEAR_LIST || page==PAGE_GEAR_CONFIRM){
        gotoxy(0,3);printf("EQUIPMENT BUY");
        gotoxy(0,4);printf("%s %u/%u",gear_categories[gear_category],
            (unsigned)(gear_item+1u),(unsigned)item_count());
        gotoxy(0,6);printf("%s",gear_name(gear_item));
        gotoxy(0,8);printf("Cost: ");print_credits(gear_cost(gear_item));
        gotoxy(0,9);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,11);printf("Tech level: %u",(unsigned)game.galaxy.systems[game.current].market.tech);
        feedback_line();
        gotoxy(0,16);
        if(page==PAGE_GEAR_CONFIRM)printf("A: CONFIRM BUY");
        else printf("LR: TYPE UP/DN: ITEM");
        gotoxy(0,17);printf("A: OK   B: BACK");
    }else if(page==PAGE_GEAR_SELL || page==PAGE_GEAR_SELL_CONFIRM){
        int8_t owned=gear_owned(gear_slot);
        gotoxy(0,3);printf("EQUIPMENT SELL");
        gotoxy(0,4);printf("%s SLOT %u",gear_categories[gear_category],(unsigned)(gear_slot+1u));
        gotoxy(0,6);
        if(owned<0)printf("(empty slot)");
        else printf("%s",gear_name((uint8_t)owned));
        gotoxy(0,8);printf("Cr: ");print_credits(game.credits);
        feedback_line();
        gotoxy(0,16);
        if(page==PAGE_GEAR_SELL_CONFIRM)printf("A: CONFIRM SELL");
        else printf("LR: TYPE UP/DN: SLOT");
        gotoxy(0,17);printf("A: OK   B: BACK");
    }
}
static void start_new(void){
    cls();
    gotoxy(0,5);printf("Creating galaxy...");
    if(st_game_new_commander(&game,ticks ^ 0xBEEF1234UL,setup_difficulty,
          setup_skills[0],setup_skills[1],setup_skills[2],setup_skills[3])){
        good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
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
        else if(key & J_SELECT){page=PAGE_SETUP;draw();}
        else if((key & J_A) && st_sram_load(&game)){
            page=game.game_over ? PAGE_DESTROYED :
                (game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB);
            good=0;menu_item=0;tab_sell=0;
            target=game.current;choose_target(1);draw();
        }
        return;
    }
    if(page==PAGE_SETUP){
        if(key & J_B){page=PAGE_TITLE;draw();return;}
        if(key & J_UP)setup_selection=setup_selection?setup_selection-1u:4u;
        if(key & J_DOWN)setup_selection=(uint8_t)((setup_selection+1u)%5u);
        if(setup_selection<4u){
            if((key & J_LEFT) && setup_skills[setup_selection]>1u)setup_skills[setup_selection]--;
            if((key & J_RIGHT) && setup_skills[setup_selection]<10u &&
                setup_points_remaining()>0u)setup_skills[setup_selection]++;
        }else{
            if((key & J_LEFT) && setup_difficulty>0u)setup_difficulty--;
            if((key & J_RIGHT) && setup_difficulty<4u)setup_difficulty++;
        }
        if((key & (J_A|J_START)) && setup_points_remaining()==0u){
            start_new();return;
        }
        draw();return;
    }
    if(page==PAGE_DESTROYED){
        if(key & (J_A|J_B|J_START))page=PAGE_TITLE;
        draw();return;
    }
    if(page==PAGE_ENCOUNTER){
        if(key & J_START){
            st_sram_save(&game);saved_game_available=1;
            draw();return;
        }
        if(key & (J_A|J_B|J_SELECT)){
            uint8_t act=(key & J_B) ? ST_ENC_ACTION_FLEE :
                (key & J_SELECT) ? ST_ENC_ACTION_ATTACK :
                (game.encounter.session.hostile ? ST_ENC_ACTION_ATTACK : ST_ENC_ACTION_IGNORE);
            enc_feedback=st_game_encounter_action(&game,act);
            if(enc_feedback!=ST_ENC_OUTCOME_INVALID){
                st_sram_save(&game);saved_game_available=1;
                if(game.game_over)page=PAGE_DESTROYED;
                else page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
            }
        }
        draw();return;
    }
    if(key & J_START){st_sram_save(&game);saved_game_available=1;
        page=PAGE_HUB;draw();return;
    }
    if(page==PAGE_HUB){
        if(key & J_UP)menu_item=menu_item?menu_item-1:3;
        if(key & J_DOWN)menu_item=(uint8_t)((menu_item+1u)%4u);
        if(key & J_A){
            page=menu_item==0?PAGE_MARKET:
                 (menu_item==1?PAGE_MAP:(menu_item==2?PAGE_SHIP:PAGE_BANK));
            if(page==PAGE_MAP){target=game.current;choose_target(1);}
            if(page==PAGE_BANK)bank_feedback=0u;
        }
    }else if(page==PAGE_BANK){
        if(key & J_B)page=PAGE_HUB;
        else if(key & (J_A|J_SELECT)){
            uint32_t amount=0;
            if(key & J_A)amount=st_game_borrow(&game,500u);
            else amount=st_game_repay(&game,500u);
            bank_feedback=amount ? (key & J_A ? 1u : 2u) : 3u;
            if(amount){st_sram_save(&game);saved_game_available=1;}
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
        if((key & J_A) && route_target(game.current,target)){
            warp_error=ST_TRADE_OK;page=PAGE_WARP;
        }
    }else if(page==PAGE_WARP){
        if(key & J_B)page=PAGE_MAP;
        if(key & J_A){
            uint8_t rc=st_game_travel(&game,target);
            if(rc==ST_TRADE_OK){
                page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
                enc_feedback=ST_ENC_OUTCOME_ADVANCED;good=0;
                st_sram_save(&game);saved_game_available=1;
            }
            else if(rc==ST_TRAVEL_DEBT_LIMIT){warp_error=rc;page=PAGE_WARP;}
            else page=PAGE_MAP; /* failed travel leaves all state intact */
        }
    }else if(page==PAGE_SHIP){
        if(key & J_UP)ship_menu=ship_menu?ship_menu-1u:4u;
        if(key & J_DOWN)ship_menu=(uint8_t)((ship_menu+1u)%5u);
        if(key & J_B){page=PAGE_HUB;ship_feedback=255;}
        else if(key & J_A){
            ship_feedback=255;
            if(ship_menu==0u)ship_feedback=st_game_refuel(&game,st_game_fuel_tanks(&game));
            else if(ship_menu==1u)ship_feedback=st_game_repair(&game,65535u);
            else if(ship_menu==2u){chosen_ship=2u;page=PAGE_SHIP_LIST;}
            else if(ship_menu==3u){gear_category=0u;gear_item=0u;page=PAGE_GEAR_LIST;}
            else if(ship_menu==4u){gear_category=0u;gear_slot=0u;page=PAGE_GEAR_SELL;}
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_available=1;}
        }
    }else if(page==PAGE_SHIP_LIST){
        if(key & J_UP)chosen_ship=chosen_ship?chosen_ship-1u:ST_BUYABLE_SHIPS-1u;
        if(key & J_DOWN)chosen_ship=(uint8_t)((chosen_ship+1u)%ST_BUYABLE_SHIPS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_A && chosen_ship!=game.ship_type)page=PAGE_SHIP_CONFIRM;
    }else if(page==PAGE_SHIP_CONFIRM){
        if(key & J_B)page=PAGE_SHIP_LIST;
        else if(key & J_A){
            ship_feedback=st_game_purchase_ship(&game,chosen_ship);
            if(ship_feedback==ST_TRADE_OK){
                st_sram_save(&game);saved_game_available=1;
                target=game.current;choose_target(1);
                page=PAGE_SHIP;
            }else page=PAGE_SHIP_LIST;
        }
    }else if(page==PAGE_GEAR_LIST){
        if(key & J_LEFT)gear_category=gear_category?gear_category-1u:2u,gear_item=0u;
        if(key & J_RIGHT)gear_category=(uint8_t)((gear_category+1u)%3u),gear_item=0u;
        if(key & J_UP)gear_item=gear_item?gear_item-1u:(uint8_t)(item_count()-1u);
        if(key & J_DOWN)gear_item=(uint8_t)((gear_item+1u)%item_count());
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_A)page=PAGE_GEAR_CONFIRM;
    }else if(page==PAGE_GEAR_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_LIST;
        else if(key & J_A){
            ship_feedback=st_game_buy_equipment(&game,gear_category,gear_item);
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_available=1;}
            page=PAGE_GEAR_LIST;
        }
    }else if(page==PAGE_GEAR_SELL){
        if(key & J_LEFT)gear_category=gear_category?gear_category-1u:2u,gear_slot=0u;
        if(key & J_RIGHT)gear_category=(uint8_t)((gear_category+1u)%3u),gear_slot=0u;
        if(key & J_UP)gear_slot=gear_slot?gear_slot-1u:ST_SLOTS-1u;
        if(key & J_DOWN)gear_slot=(uint8_t)((gear_slot+1u)%ST_SLOTS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_A && gear_owned(gear_slot)>=0)page=PAGE_GEAR_SELL_CONFIRM;
    }else if(page==PAGE_GEAR_SELL_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_SELL;
        else if(key & J_A){
            ship_feedback=st_game_sell_equipment(&game,gear_category,gear_slot);
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_available=1;}
            page=PAGE_GEAR_SELL;
        }
    }
    draw();
}
void st_main_loop(void) ST_MAIN_BANKED {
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
