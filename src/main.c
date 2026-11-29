#ifdef __SDCC
#pragma bank 5
#endif
/* Starport Trader: Game Boy Color menus and controller input.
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
#include "recovery.h"
#include "career.h"
#include "campaign_rules.h"
#include "campaign_ui.h"
#include "crew.h"
#include "main_game.h"
#include "audio.h"
#include "cinematic.h"
#include "hangar.h"
#include "sram_gb.h"
#include "galaxy_render.h"
#include "trade_render.h"
#include "map_projection.h"
#include "port_ui.h"

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP, PAGE_SHIP_LIST, PAGE_SHIP_CONFIRM, PAGE_GEAR_LIST, PAGE_GEAR_CONFIRM, PAGE_GEAR_SELL, PAGE_GEAR_SELL_CONFIRM, PAGE_SETUP, PAGE_ENCOUNTER, PAGE_ENDING, PAGE_BANK, PAGE_CAREER, PAGE_RETIRE, PAGE_RANKINGS, PAGE_RESTART, PAGE_COVERAGE };
enum { PAGE_PORT_REPORT = 30, PAGE_FLIGHT_HELP, PAGE_CREW };
enum { PAGE_SERVICES = 33, PAGE_CONTRACTS, PAGE_NEWS };
enum { PAGE_BEACON = 36, PAGE_HABITAT };
enum { PAGE_CARGO_RECYCLE = 40, PAGE_RECYCLE_QUANTITY };
static STGame game;
static STHighScores scores;
static uint8_t page=PAGE_TITLE,menu_item=0,good=0,target=0,tab_sell=0,quantity=1,last_keys=0;
static uint32_t ticks=1UL;
static uint8_t setup_difficulty=2u,setup_selection=0u;
static uint8_t setup_skills[4]={5u,5u,5u,5u};
static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};
static uint8_t setup_points_remaining(void){
    uint8_t i,sum=0;
    for(i=0;i<4;i++)sum=(uint8_t)(sum+setup_skills[i]);
    return (uint8_t)(20u-sum);
}
static uint8_t saved_game_status=ST_SAVE_EMPTY;
static uint8_t restart_origin;
static uint8_t arrival_frames;
static uint16_t drawn_encounter_round;
static uint8_t enc_feedback=ST_ENC_OUTCOME_ADVANCED;
static uint8_t enc_choice=0u,enc_good=0u;
static const char *const enc_action_names[]={
    "PASS","FLEE","ATTACK","ALLOW INSPECTION","OFFER BRIBE","SURRENDER CARGO","BUY CARGO","SELL CARGO",
    "SALVAGE HOLD","BOARD FOR CARGO","RECOVER RECORDER"
};
static uint8_t bank_feedback=0u,warp_error=ST_TRADE_OK;
static uint8_t beacon_feedback=ST_TRADE_NONE;
static uint8_t coverage_feedback=ST_TRADE_NONE;
static uint8_t ship_menu=0,chosen_ship=2,gear_category=0,gear_item=0,gear_slot=0,ship_feedback=255;
static uint8_t crew_role;
static uint8_t service_selection,contract_selection,contract_feedback,news_edition,map_return;
static uint8_t cargo_good,cargo_return_page;
static const char *const menu_names[]={"MARKET","GALAXY MAP","SHIPYARD","BANK","CAREER"};
static const uint8_t menu_pages[]={PAGE_MARKET,PAGE_MAP,PAGE_SHIP,PAGE_BANK,PAGE_CAREER};
#define HUB_ITEMS ((uint8_t)(sizeof(menu_pages)/sizeof(menu_pages[0])))
static const char *const ship_actions[]={"FILL FUEL","REPAIR HULL","BUY SHIP","BUY EQUIPMENT","SELL EQUIPMENT","CREW"};
#define SHIP_ITEMS ((uint8_t)(sizeof(ship_actions)/sizeof(ship_actions[0])))
static uint8_t ship_item_count(void){
    return st_crew_capacity(game.ship_type) ? SHIP_ITEMS : SHIP_ITEMS-1u;
}
static const char *const gear_categories[3]={"LASERS","SHIELDS","GADGETS"};
static const char *const gadget_effects[ST_GADGETS]={
    "+5 cargo bays","Engineer +3","Pilot +3","Fighter +3","Pilot +2","18 fuel capacity"
};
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
static uint8_t gear_already_installed(void){
    return gear_category==ST_EQUIP_GADGET && gear_item!=ST_GADGET_EXTRA_BAYS &&
           st_game_has_gadget(&game,gear_item);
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

static void print_balance(int32_t amount){
    if(amount<0)printf("-");
    print_credits(amount<0 ? 0UL-(uint32_t)amount : (uint32_t)amount);
}

static void draw_rankings(void){
    static const char *const results[]={"SHIP LOST","RETIRED","CHARTERED"};
    uint8_t i;
    gotoxy(0,1);printf("CAREER RANKINGS");
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores.entries[i];
        uint8_t row=(uint8_t)(4u+i*4u);
        gotoxy(0,row);printf("%u. ",(unsigned)(i+1u));
        if(entry->name[0]){
            printf("%s",results[entry->ending]);
            gotoxy(0,(uint8_t)(row+1u));printf("Score: ");print_balance(st_career_entry_points(entry));
            gotoxy(0,(uint8_t)(row+2u));printf("Day %u  %s",(unsigned)entry->days,level_names[entry->difficulty]);
        }else printf("EMPTY");
    }
    gotoxy(0,17);printf("A/B: TITLE");
}

static uint8_t max_trade_quantity(void){
    uint16_t price=tab_sell ? game.sell_price[good] : game.buy_price[good];
    uint16_t n;
    if(!price)return 0;
    if(tab_sell){
        n=game.cargo[good];
    }else{
        n=game.galaxy.systems[game.current].stock[good];
        if(n>st_game_cargo_bays(&game)-st_game_hold(&game))
           n=st_game_cargo_bays(&game)-st_game_hold(&game);
        if(n>game.credits/price)n=(uint16_t)(game.credits/price);
    }
    return (uint8_t)(n>75u?75u:n);
}
static uint8_t max_recycle_quantity(void){
    uint16_t held=game.cargo[cargo_good];
    return (uint8_t)(held>75u ? 75u : held);
}
static void open_cargo_recycle(uint8_t return_page){
    for(cargo_good=0u;cargo_good<ST_GOODS;cargo_good++){
        if(game.cargo[cargo_good])break;
    }
    if(cargo_good==ST_GOODS)cargo_good=0u;
    cargo_return_page=return_page;
    page=PAGE_CARGO_RECYCLE;
}
static void adjust_quantity(uint8_t key,uint8_t limit){
    if(key & J_UP && quantity<limit)quantity++;
    if(key & J_DOWN && quantity>1u)quantity--;
    if(key & J_RIGHT)quantity=(uint8_t)(quantity+5u>limit ? limit : quantity+5u);
    if(key & J_LEFT)quantity=quantity>5u ? (uint8_t)(quantity-5u) : 1u;
}
static void header(void){
    gotoxy(0,0);printf("STARPORT TRADER");
    gotoxy(0,1);printf("%s",st_system_names[game.current]);
}
static void choose_target(uint8_t direction){
    uint8_t n=0,idx=target;
    while(n++ < ST_SYSTEMS) {
        if(direction)idx=(uint8_t)((idx+1u)%ST_SYSTEMS);
        else idx=(idx==0)?ST_SYSTEMS-1:idx-1;
        if(st_map_is_reachable(&game,idx)){target=idx;return;}
    }
}
/* Palette zero is reserved for console characters. */
static const palette_color_t palette_classic[4] = {
    RGB(31,30,25), RGB(23,26,25), RGB(10,18,22), RGB(2,6,13)
};
static const palette_color_t palette_navigator[4] = {
    RGB(1,4,9), RGB(3,14,17), RGB(8,22,23), RGB(27,31,28)
};
static const palette_color_t palette_cinematic[4] = {
    RGB(2,4,10), RGB(13,9,23), RGB(23,18,28), RGB(31,27,17)
};
static void apply_palette(void) {
    if(arrival_frames || page==PAGE_TITLE || page==PAGE_WARP || page==PAGE_ENCOUNTER || page==PAGE_ENDING)
        set_bkg_palette(0,1,palette_cinematic);
    else if(page==PAGE_MAP || page==PAGE_PORT_REPORT || page==PAGE_CREW ||
            (page>=PAGE_SHIP && page<=PAGE_GEAR_SELL_CONFIRM))
        set_bkg_palette(0,1,palette_navigator);
    else set_bkg_palette(0,1,palette_classic);
}

static uint8_t encounter_good(uint8_t action,uint8_t direction,uint8_t next);
static uint8_t encounter_options(uint8_t actions[4]){
    const STEncounterState *e=&game.encounter;
    uint8_t offer;
    if(e->kind==ST_ENC_DISTRESS){
        actions[0]=ST_ENC_ACTION_RECOVER;
        actions[1]=ST_ENC_ACTION_IGNORE;
        return 2u;
    }
    if(e->session.phase==ST_ENC_WON){
        actions[0]=ST_ENC_ACTION_IGNORE;
        actions[1]=ST_ENC_ACTION_SALVAGE;
        return 2u;
    }
    if(e->session.hostile){
        actions[0]=ST_ENC_ACTION_ATTACK;
        actions[1]=ST_ENC_ACTION_FLEE;
        if(st_game_encounter_boarding_yield(&game)){
            actions[2]=ST_ENC_ACTION_BOARD;
            return 3u;
        }
        if(e->kind==ST_ENC_PIRATE && !e->session.opponent_fleeing && st_game_hold(&game)){
            actions[2]=ST_ENC_ACTION_SURRENDER;
            return 3u;
        }
        return 2u;
    }
    actions[1]=ST_ENC_ACTION_ATTACK;
    if(e->kind==ST_ENC_POLICE){
        actions[0]=ST_ENC_ACTION_INSPECT;
        actions[2]=ST_ENC_ACTION_FLEE;
        if(st_game_encounter_bribe(&game)){
            actions[3]=ST_ENC_ACTION_BRIBE;
            return 4u;
        }
        return 3u;
    }
    actions[0]=ST_ENC_ACTION_IGNORE;
    offer=st_game_encounter_trade_direction(&game);
    if(offer==ST_ENC_ACTION_IGNORE || !encounter_good(offer,1u,0u))return 2u;
    actions[2]=offer;
    return 3u;
}
static uint8_t encounter_good(uint8_t action,uint8_t direction,uint8_t next){
    uint8_t i,g=enc_good;
    for(i=0u;i<ST_GOODS;i++){
        if(i || next)g=direction ? (uint8_t)((g+1u)%ST_GOODS) : (g ? g-1u : ST_GOODS-1u);
        if(st_game_encounter_quote(&game,action,g)){enc_good=g;return 1u;}
    }
    return 0u;
}
static const char *encounter_notice(void){
    switch(enc_feedback){
    case ST_ENC_OUTCOME_INVALID:return "Action unavailable";
    case ST_ENC_OUTCOME_CLEARED:return "Inspection cleared";
    case ST_ENC_OUTCOME_SEIZED:return "Cargo seized / fine";
    case ST_ENC_OUTCOME_BRIBED:return "Patrol let you pass";
    case ST_ENC_OUTCOME_SURRENDERED:return "Cargo surrendered";
    case ST_ENC_OUTCOME_TRADED:return "Cargo transferred";
    case ST_ENC_OUTCOME_SALVAGED:return "Cargo recovered";
    case ST_ENC_OUTCOME_RESCUED:return "Escape pod recovered";
    case ST_ENC_OUTCOME_BOARDED:return "Boarding complete";
    case ST_ENC_OUTCOME_BEACON:return "Recorder recovered";
    case ST_ENC_OUTCOME_ESCAPED:return "Escaped";
    case ST_ENC_OUTCOME_WON:return "Opponent defeated";
    default:return 0;
    }
}
static void draw(void){
    uint8_t i;
    if(arrival_frames || page==PAGE_TITLE || page==PAGE_SETUP || page==PAGE_ENDING ||
       page==PAGE_FLIGHT_HELP || page==PAGE_RANKINGS || page==PAGE_RESTART)
        st_audio_set_scene(ST_MUSIC_NONE);
    else st_audio_set_scene(page==PAGE_ENCOUNTER ? ST_MUSIC_ENCOUNTER : ST_MUSIC_DOCK);
    st_cinematic_clear();
    st_trade_render_clear();
    st_clear_ship_portrait();
    apply_palette();
    cls();
    if(arrival_frames){
        gotoxy(1,14);printf("ARRIVING AT");
        gotoxy(1,15);printf("%s",st_system_names[game.current]);
        gotoxy(1,17);printf("A/B: SKIP");
        st_cinematic_arrival(game.current,game.ship_type);
        return;
    }
    if(page==PAGE_TITLE){
        gotoxy(1,12);printf("START: NEW GAME");
        if(saved_game_status){
            gotoxy(1,13);printf("%s",saved_game_status==ST_SAVE_RESULT ? "A: LAST RESULT" : "A: CONTINUE");
        }
        gotoxy(1,14);printf("SELECT: COMMANDER");
        gotoxy(1,15);printf("DOWN: RANKINGS");
        gotoxy(1,16);printf("B: SOUND %s",st_audio_enabled() ? "ON" : "OFF");
        gotoxy(1,17);printf("RIGHT: HELP");
        st_cinematic_title();
        return;
    }
    if(page==PAGE_FLIGHT_HELP){st_draw_flight_help();return;}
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
    if(page==PAGE_RANKINGS){draw_rankings();return;}
    if(page==PAGE_RESTART){
        gotoxy(0,2);printf("START A NEW CAREER");
        gotoxy(0,6);printf("Replace the saved");
        gotoxy(0,7);printf("career?");
        gotoxy(0,10);printf("Rankings are kept.");
        gotoxy(0,15);printf("A: START NEW CAREER");
        gotoxy(0,17);printf("B: CANCEL");
        return;
    }
    header();
    if(page==PAGE_PORT_REPORT){st_draw_port_report(&game);return;}
    if(page==PAGE_SERVICES){st_draw_services(service_selection);return;}
    if(page==PAGE_CONTRACTS){st_draw_contracts(&game,contract_selection,contract_feedback);return;}
    if(page==PAGE_NEWS){st_draw_port_news(&game,news_edition);return;}
    if(page==PAGE_BEACON){st_draw_beacon(&game,beacon_feedback);return;}
    if(page==PAGE_HABITAT){st_draw_habitat(&game);return;}
    if(page==PAGE_ENCOUNTER){
        const STEncounterSession *enc=&game.encounter.session;
        const char *notice=encounter_notice();
        uint8_t actions[4],count=encounter_options(actions),action;
        st_cinematic_contact(game.encounter.kind,enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING &&
                             enc->rounds>drawn_encounter_round,game.ship_type);
        drawn_encounter_round=enc->rounds;
        if(enc_choice>=count)enc_choice=0u;
        action=actions[enc_choice];
        gotoxy(0,3);printf("SPACE ENCOUNTER");
        gotoxy(0,4);
        if(game.encounter.kind==ST_ENC_DISTRESS)printf("DISTRESS BEACON");
        else if(game.encounter.kind==ST_ENC_CORSAIR)printf("RUST CORSAIR");
        else if(game.encounter.kind==ST_ENC_PIRATE)printf("PIRATE SHIP");
        else if(game.encounter.kind==ST_ENC_POLICE)printf("POLICE PATROL");
        else printf("TRADING VESSEL");
        gotoxy(0,5);
        if(game.encounter.kind==ST_ENC_DISTRESS)printf("MORNING TERN");
        else for(i=0;i<11u && st_shiptypes[enc->opponent.ship.ship_type].name[i];++i)
            putchar(st_shiptypes[enc->opponent.ship.ship_type].name[i]);
        gotoxy(0,7);printf("Your hull: %u",(unsigned)game.hull);
        if(game.encounter.kind==ST_ENC_DISTRESS){
            gotoxy(0,9);printf("No crew on board");
        }else{
            gotoxy(0,8);printf("Enemy hull: %u",(unsigned)enc->opponent.ship.hull);
            gotoxy(0,9);printf("Battle round: %u",(unsigned)enc->rounds);
        }
        gotoxy(0,11);
        if(game.encounter.kind==ST_ENC_DISTRESS)printf("Recorder located");
        else if(action==ST_ENC_ACTION_BUY || action==ST_ENC_ACTION_SELL){
            if(encounter_good(action,1u,0u)){
                printf("%s < >",st_goods[enc_good].name);
                gotoxy(0,10);printf("%u cr / unit",(unsigned)st_game_encounter_quote(&game,action,enc_good));
            }else printf("No cargo offered");
        }else if(action==ST_ENC_ACTION_BRIBE){
            printf("Cost: %u cr",(unsigned)st_game_encounter_bribe(&game));
        }else if(action==ST_ENC_ACTION_BOARD){
            printf("Recover %u units",(unsigned)st_game_encounter_boarding_yield(&game));
        }else if(enc->phase==ST_ENC_WON){
            printf("Drifting cargo");
        }else{
            printf("%s",enc->opponent_fleeing ? "Opponent fleeing" :
                          (enc->hostile ? "Hostile contact" : "Contact is neutral"));
        }
        if(notice){gotoxy(0,12);printf("%s",notice);}
        for(i=0;i<count;i++){
            gotoxy(0,(uint8_t)(13u+i));printf("%c %s",i==enc_choice?'>':' ',enc_action_names[actions[i]]);
        }
        gotoxy(0,17);printf("%s",enc->phase==ST_ENC_WON || game.encounter.kind==ST_ENC_DISTRESS ?
                          "A OK B PASS ST SAVE" : "A OK B FLEE ST SAVE");
        return;
    }
    if(page==PAGE_ENDING){
        gotoxy(0,4);
        if(game.game_over==ST_CAREER_CHARTERED)printf("SETTLEMENT FOUNDED");
        else if(game.game_over==ST_CAREER_RETIRED)printf("CAREER COMPLETE");
        else printf("SHIP DESTROYED");
        gotoxy(0,6);printf("Day %u",(unsigned)game.days);
        gotoxy(0,8);printf("Score: ");print_balance(st_career_points(&game));
        if(game.game_over==ST_CAREER_CHARTERED){
            gotoxy(0,10);printf("Credits: ");print_credits(game.credits);
        }
        gotoxy(0,15);printf("A: RANKINGS");
        gotoxy(0,16);printf("START: NEW GAME");
        gotoxy(0,17);printf("B: TITLE");
        return;
    }
    if(page==PAGE_CAREER || page==PAGE_RETIRE){
        gotoxy(0,3);printf("%s",page==PAGE_RETIRE ? "CONFIRM RETIREMENT" : "COMMANDER CAREER");
        gotoxy(0,5);printf("Day %u  %s",(unsigned)game.days,level_names[game.difficulty]);
        gotoxy(0,7);printf("Net worth:");gotoxy(0,8);print_balance(st_career_worth(&game));
        gotoxy(0,10);printf("Police: ");print_balance(game.police_score);
        gotoxy(0,11);printf("Reputation: %u",(unsigned)game.reputation);
        if(page==PAGE_RETIRE){gotoxy(0,13);printf("End this career?");}
        gotoxy(0,15);printf("%s",page==PAGE_RETIRE ? "A: END CAREER" : "A: RETIRE");
        if(page==PAGE_CAREER){gotoxy(0,16);printf("RIGHT: HABITAT");}
        gotoxy(0,17);printf("B: BACK");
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
        gotoxy(0,13);printf("RIGHT: COVERAGE");
        gotoxy(0,14);printf("A: BORROW 500");
        gotoxy(0,15);printf("SELECT: PAY 500");
        gotoxy(0,16);printf("B: BACK");
        gotoxy(0,17);printf("START: SAVE");
    }else if(page==PAGE_COVERAGE){
        gotoxy(0,3);printf("SHIP COVERAGE");
        gotoxy(0,5);printf("Escape pod: %s",game.services.escape_pod ? "READY" : "NONE");
        gotoxy(0,6);printf("Policy: %s",game.services.insurance ? "ACTIVE" : "OFF");
        gotoxy(0,8);
        if(game.services.escape_pod){
            if(game.services.insurance){
                printf("Premium: ");print_credits(st_recovery_premium(&game));printf(" cr");
                gotoxy(0,9);printf("Charged per warp");
                gotoxy(0,10);printf("Cover: same model");
            }else{
                printf("Backup hull only");
                gotoxy(0,9);printf("Policy covers hull");
            }
            gotoxy(0,11);printf("Cargo and gear lost");
        }else{
            printf("Pod cost: ");print_credits(ST_ESCAPE_POD_COST);printf(" cr");
            gotoxy(0,10);printf("Policy requires pod");
        }
        gotoxy(0,12);printf("Cash: ");print_credits(game.credits);
        if(coverage_feedback==ST_TRADE_NO_FUNDS){gotoxy(0,13);printf("NOT ENOUGH CREDITS");}
        gotoxy(0,14);printf("Fees paid ");print_credits(game.services.fees_paid);
        gotoxy(0,15);
        if(!game.services.escape_pod)printf("A: INSTALL POD");
        else printf("A: %s POLICY",game.services.insurance ? "CANCEL" : "ENABLE");
        gotoxy(0,17);printf("B: BANK");
    }else if(page==PAGE_HUB){
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)game.days,(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,5);printf("%s %u/%u bays",st_shiptypes[game.ship_type].name,(unsigned)st_game_hold(&game),(unsigned)st_game_cargo_bays(&game));
        if(encounter_notice()){gotoxy(0,6);printf("%s",encounter_notice());}
        for(i=0;i<HUB_ITEMS;i++){
           gotoxy(0,(uint8_t)(7+i*2));
           printf("%c %s",i==menu_item?'>':' ',menu_names[i]);
        }
        gotoxy(0,16);printf("A: OPEN SEL: REPORT");
        gotoxy(0,17);printf("START: SAVE");
    }else if(page==PAGE_MARKET){
        uint16_t price=tab_sell ? game.sell_price[good] : game.buy_price[good];
        gotoxy(0,2);printf("%s  Cr:",tab_sell?"SELL":"BUY");print_credits(game.credits);
        st_draw_market_prices(&game,good,tab_sell);
        gotoxy(0,14);printf("%s",st_goods[good].name);
        gotoxy(0,15);printf("LEFT/RIGHT Buy/Sell");
        gotoxy(0,16);printf("%s",price ? "A: Quantity" : "No local quote");
        gotoxy(0,17);printf("B: Back");
    }else if(page==PAGE_TRADE){
        uint8_t maxq=max_trade_quantity();
        uint16_t price=tab_sell?game.sell_price[good]:game.buy_price[good];
        gotoxy(0,3);printf("%s: %s",tab_sell?"Sell":"Buy",st_goods[good].name);
        gotoxy(0,5);printf("Price: %u",(unsigned)price);
        st_draw_trade_icon(good);
        gotoxy(0,6);printf("Owned: %u",(unsigned)game.cargo[good]);
        gotoxy(0,7);printf("Available: %u",(unsigned)game.galaxy.systems[game.current].stock[good]);
        gotoxy(0,8);printf("Free bays: %u",(unsigned)(st_game_cargo_bays(&game)-st_game_hold(&game)));
        gotoxy(0,10);printf("Quantity: %u / %u",(unsigned)quantity,(unsigned)maxq);
        gotoxy(0,11);printf("Total: ");print_credits((uint32_t)quantity*price);
        gotoxy(0,14);printf("UP/DN +/-1");
        gotoxy(0,15);printf("LEFT/RIGHT +/-5");
        gotoxy(0,17);printf("A: OK  B: Cancel");
    }else if(page==PAGE_CARGO_RECYCLE || page==PAGE_RECYCLE_QUANTITY){
        st_draw_cargo_recycle(&game,cargo_good,page==PAGE_RECYCLE_QUANTITY ? quantity : 0u,
                              max_recycle_quantity());
    }else if(page==PAGE_MAP){
        st_draw_galaxy_map(&game,target);
    }else if(page==PAGE_WARP){
        STSystem *world=&game.galaxy.systems[target];
        uint32_t services=st_game_next_service_cost(&game);
        uint8_t wormhole=st_is_wormhole_route(&game.galaxy,game.current,target);
        uint8_t dist=st_travel_distance(&game.galaxy.systems[game.current],world);
        gotoxy(0,3);printf("Target: %s",st_system_names[target]);
        gotoxy(0,5);printf("World %u / 120",(unsigned)(target+1u));
        gotoxy(0,6);printf("Tech %u  Govt %u",(unsigned)world->market.tech,
                            (unsigned)world->market.politics);
        gotoxy(0,7);printf("%s",st_politics[world->market.politics].name);
        gotoxy(0,9);printf("Distance: %u",(unsigned)dist);
        gotoxy(0,10);printf("Fuel: %u/%u",(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        if(wormhole){gotoxy(0,11);printf("Wormhole: %u cr",(unsigned)(25u*st_game_fuel_cost(&game)));}
        else {gotoxy(0,11);printf("Fuel cost: %u",(unsigned)dist);}
        if(services){gotoxy(0,12);printf("Crew/cover: ");print_credits(services);}
        gotoxy(0,13);
        if(warp_error==ST_TRAVEL_DEBT_LIMIT)printf("DEBT LIMIT: NO WARP");
        else if(warp_error==ST_TRAVEL_NO_FUNDS)printf("CANT PAY TRIP COSTS");
        else if(warp_error!=ST_TRADE_OK)printf("TRAVEL UNAVAILABLE");
        gotoxy(0,14);printf("Confirm voyage?");
        gotoxy(0,16);printf("A: WARP B: BACK");
    }else if(page==PAGE_SHIP){
        const STShipType *ship=&st_shiptypes[game.ship_type];
        uint8_t item_total=ship_item_count();
        if(ship_menu>=item_total)ship_menu=0u;
        gotoxy(0,2);printf("%s SHIPYARD",ship->name);
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Cargo %u/%u",(unsigned)st_game_hold(&game),(unsigned)st_game_cargo_bays(&game));
        gotoxy(0,5);printf("Fuel  %u/%u",(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,6);printf("Hull %u/%u",(unsigned)game.hull,(unsigned)ship->hull_strength);
        st_draw_ship_gauges(&game);
        for(i=0;i<item_total;i++){
            gotoxy(0,(uint8_t)(8u+i));
            printf("%c%s",ship_menu==i?'>':' ',ship_actions[i]);
        }
        feedback_line();
        gotoxy(0,17);printf("A SELECT  B BACK");
    }else if(page==PAGE_CREW){
        st_draw_crew(&game,crew_role,ship_feedback);
    }else if(page==PAGE_SHIP_LIST || page==PAGE_SHIP_CONFIRM){
        const STShipType *ship=&st_shiptypes[chosen_ship];
        int32_t delta=st_game_ship_delta(&game,chosen_ship);
        gotoxy(0,3);printf("SHIP %u / 10",(unsigned)(chosen_ship+1u));
        gotoxy(0,4);printf("%s",ship->name);
        gotoxy(0,6);printf("Cargo %u",(unsigned)ship->cargo_bays);
        gotoxy(0,7);printf("Fuel %u",(unsigned)ship->fuel_tanks);
        gotoxy(0,8);printf("Hull %u",(unsigned)ship->hull_strength);
        gotoxy(0,9);printf("Cr/fuel %u",(unsigned)ship->fuel_cost);
        gotoxy(0,10);printf("W:%u S:%u G:%u",(unsigned)ship->weapon_slots,
          (unsigned)ship->shield_slots,(unsigned)ship->gadget_slots);
        gotoxy(0,11);
        if(chosen_ship==game.ship_type)printf("CURRENT SHIP");
        else if(game.galaxy.systems[game.current].market.tech<ship->min_tech)
             printf("NOT SOLD HERE");
        else if(st_crew_count(&game)>st_crew_capacity(chosen_ship))printf("TOO FEW CREW BERTHS");
        else if(!st_game_ship_gear_fits(&game,chosen_ship))printf("RARE GEAR WONT FIT");
        else if(delta<0){printf("Refund: ");print_credits((uint32_t)(-delta));}
        else {printf("Cost: ");print_credits((uint32_t)delta);}
        gotoxy(0,12);printf("Needs tech %u",(unsigned)ship->min_tech);
        gotoxy(0,13);printf("Crew berths: %u",(unsigned)st_crew_capacity(chosen_ship));
        gotoxy(0,14);printf("Cr: ");print_credits(game.credits);
        gotoxy(0,16);
        if(page==PAGE_SHIP_CONFIRM)printf("A: CONFIRM TRADE");
        else printf("UP/DN: NEXT SHIP");
        gotoxy(0,17);printf("A: OK   B: BACK");
        st_draw_ship_portrait(chosen_ship);
    }else if(page==PAGE_GEAR_LIST || page==PAGE_GEAR_CONFIRM){
        uint8_t installed=gear_already_installed();
        gotoxy(0,3);printf("EQUIPMENT BUY");
        gotoxy(0,4);printf("%s %u/%u",gear_categories[gear_category],
            (unsigned)(gear_item+1u),(unsigned)item_count());
        gotoxy(0,6);printf("%s",gear_name(gear_item));
        if(gear_category==ST_EQUIP_GADGET){gotoxy(0,7);printf("%s",gadget_effects[gear_item]);}
        gotoxy(0,8);printf("Cost: ");print_credits(gear_cost(gear_item));
        gotoxy(0,9);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,11);printf("Tech level: %u",(unsigned)game.galaxy.systems[game.current].market.tech);
        if(installed){gotoxy(0,15);printf("ALREADY INSTALLED");}
        else feedback_line();
        gotoxy(0,16);
        if(page==PAGE_GEAR_CONFIRM)printf("A: CONFIRM BUY");
        else printf("LR: TYPE UP/DN: ITEM");
        gotoxy(0,17);printf("%s",installed ? "B: BACK" : "A: OK   B: BACK");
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
static void finish_warp(void){
    page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
    enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;good=0u;
    st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
    drawn_encounter_round=0u;
    st_audio_play(ST_AUDIO_WARP);
    arrival_frames=st_cinematic_reduced_motion() ? 0u : ST_CINEMATIC_DURATION;
}
static void start_new(void){
    st_cinematic_clear();
    cls();
    gotoxy(0,5);printf("Creating galaxy...");
    if(st_game_new_commander(&game,ticks ^ 0xBEEF1234UL,setup_difficulty,
          setup_skills[0],setup_skills[1],setup_skills[2],setup_skills[3])){
        good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
        enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        target=game.current;choose_target(1);
        page=PAGE_HUB;
        st_sram_save(&game);
        saved_game_status=ST_SAVE_ACTIVE;
    }else{
        page=PAGE_TITLE;
    }
    draw();
}
static void request_new(void){
    if(!saved_game_status){start_new();return;}
    restart_origin=page;
    page=PAGE_RESTART;
    draw();
}
static void save_preferences(void){
    uint8_t flags=0u;
    if(!st_audio_enabled())flags|=ST_PREF_MUTE;
    if(!st_audio_music_enabled())flags|=ST_PREF_NO_MUSIC;
    if(st_cinematic_reduced_motion())flags|=ST_PREF_REDUCED_MOTION;
    st_sram_save_preferences(flags);
}
static void press(uint8_t key){
    uint8_t limit;
    if(page==PAGE_TITLE && (key & J_B)){
        st_audio_toggle();
        save_preferences();
        draw();return;
    }
    if(key & J_B)st_audio_play(ST_AUDIO_CANCEL);
    else if(key & (J_A|J_START|J_SELECT))st_audio_play(ST_AUDIO_CONFIRM);
    else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_audio_play(ST_AUDIO_MOVE);
    if(page==PAGE_TITLE){
        if(key & J_START)request_new();
        else if(key & J_SELECT){page=PAGE_SETUP;draw();}
        else if(key & J_DOWN){page=PAGE_RANKINGS;draw();}
        else if(key & J_RIGHT){page=PAGE_FLIGHT_HELP;draw();}
        else if((key & J_A) && st_sram_load(&game)){
            if(game.game_over==ST_CAREER_PENDING_DEFEAT &&
                st_career_finish(&game,&scores,ST_CAREER_DEFEAT)){
                st_sram_save_profile(&game,&scores);
            }
            page=game.game_over ? PAGE_ENDING :
                (game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB);
            good=0;menu_item=0;tab_sell=0;
            enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
            if(!game.game_over){target=game.current;choose_target(1);}
            draw();
        }
        return;
    }
    if(page==PAGE_FLIGHT_HELP){
        if(key & J_B){page=PAGE_TITLE;draw();}
        else if(key & J_A){st_cinematic_toggle_motion();save_preferences();draw();}
        else if(key & J_SELECT){st_audio_set_music(!st_audio_music_enabled());save_preferences();draw();}
        return;
    }
    if(page==PAGE_RESTART){
        if(key & J_B){page=restart_origin;draw();}
        else if(key & (J_A|J_START))start_new();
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
            request_new();return;
        }
        draw();return;
    }
    if(page==PAGE_ENDING || page==PAGE_RANKINGS){
        if(page==PAGE_ENDING && (key & J_START)){
            request_new();
            return;
        }
        if(key & (J_A|J_B|J_START)){
            page=page==PAGE_ENDING && (key & J_A) ? PAGE_RANKINGS : PAGE_TITLE;
            draw();
        }
        return;
    }
    if(page==PAGE_CAREER || page==PAGE_RETIRE || page==PAGE_HABITAT){
        if(key & J_B)page=page==PAGE_CAREER ? PAGE_HUB : PAGE_CAREER;
        else if(page==PAGE_CAREER && (key & J_RIGHT))page=PAGE_HABITAT;
        else if(key & J_A){
            if(page==PAGE_CAREER)page=PAGE_RETIRE;
            else if(page==PAGE_HABITAT ? st_career_buy_habitat(&game,&scores) :
                    st_career_finish(&game,&scores,ST_CAREER_RETIRED)){
                st_sram_save_profile(&game,&scores);
                saved_game_status=ST_SAVE_RESULT;
                page=PAGE_ENDING;
            }
        }
        draw();
        return;
    }
    if(page==PAGE_ENCOUNTER){
        uint8_t actions[4],count,act;
        if(key & J_START){
            st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
            draw();return;
        }
        count=encounter_options(actions);
        if(enc_choice>=count)enc_choice=0u;
        if(key & J_UP)enc_choice=enc_choice ? enc_choice-1u : count-1u;
        if(key & J_DOWN)enc_choice=(uint8_t)((enc_choice+1u)%count);
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        act=actions[enc_choice];
        if((act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL) && (key & (J_LEFT|J_RIGHT)))
            (void)encounter_good(act,(key & J_RIGHT)!=0u,1u);
        if((key & (J_A|J_B)) || ((key & J_SELECT) && game.encounter.kind!=ST_ENC_DISTRESS)){
            if(key & J_B)act=game.encounter.session.phase==ST_ENC_WON || game.encounter.kind==ST_ENC_DISTRESS ?
                            ST_ENC_ACTION_IGNORE : ST_ENC_ACTION_FLEE;
            else if(key & J_SELECT)act=ST_ENC_ACTION_ATTACK;
            if(act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL){
                enc_feedback=st_game_encounter_trade(&game,act,enc_good);
            }else{
                enc_feedback=st_game_encounter_action(&game,act);
                if(enc_feedback!=ST_ENC_OUTCOME_INVALID)enc_choice=0u;
            }
            if(enc_feedback!=ST_ENC_OUTCOME_INVALID){
                if(act==ST_ENC_ACTION_ATTACK || act==ST_ENC_ACTION_FLEE)st_audio_play(ST_AUDIO_COMBAT);
                if(game.game_over){
                    (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
                    st_sram_save_profile(&game,&scores);
                    saved_game_status=ST_SAVE_RESULT;
                    page=PAGE_ENDING;
                }else{
                    st_sram_save(&game);
                    saved_game_status=ST_SAVE_ACTIVE;
                    page=game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB;
                }
            }else st_audio_play(ST_AUDIO_CANCEL);
        }
        draw();return;
    }
    if(key & J_START){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
        page=PAGE_HUB;draw();return;
    }
    if(page==PAGE_HUB){
        if(key & (J_UP|J_DOWN|J_A))enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        if(key & J_UP)menu_item=menu_item?menu_item-1:HUB_ITEMS-1u;
        if(key & J_DOWN)menu_item=(uint8_t)((menu_item+1u)%HUB_ITEMS);
        if(key & J_A){
            page=menu_pages[menu_item];
            if(page==PAGE_MAP){map_return=PAGE_HUB;target=game.current;choose_target(1);}
            if(page==PAGE_BANK)bank_feedback=0u;
        }else if(key & J_SELECT)page=PAGE_PORT_REPORT;
    }else if(page==PAGE_PORT_REPORT){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_A){service_selection=0u;page=PAGE_SERVICES;}
    }else if(page==PAGE_SERVICES){
        if(key & J_B)page=PAGE_PORT_REPORT;
        else if(key & J_UP)service_selection=service_selection ? service_selection-1u : ST_SERVICE_COUNT-1u;
        else if(key & J_DOWN)service_selection=(uint8_t)((service_selection+1u)%ST_SERVICE_COUNT);
        else if(key & J_A){
            if(service_selection==ST_SERVICE_CONTRACTS){
                contract_selection=0u;contract_feedback=ST_TRADE_NONE;page=PAGE_CONTRACTS;
            }else if(service_selection==ST_SERVICE_NEWS){news_edition=0u;page=PAGE_NEWS;}
            else if(service_selection==ST_SERVICE_CARGO)open_cargo_recycle(PAGE_SERVICES);
            else if(service_selection==ST_SERVICE_BEACON){beacon_feedback=ST_TRADE_NONE;page=PAGE_BEACON;}
        }
    }else if(page==PAGE_CONTRACTS){
        if(key & J_B)page=PAGE_SERVICES;
        else if(key & (J_UP|J_DOWN)){
            if(key & J_UP)contract_selection=contract_selection ? contract_selection-1u : ST_CAMPAIGN_CONTRACTS-1u;
            else contract_selection=(uint8_t)((contract_selection+1u)%ST_CAMPAIGN_CONTRACTS);
            contract_feedback=ST_TRADE_NONE;
        }else if(key & J_SELECT){
            uint8_t destination=st_campaign_world(&game,contract_selection);
            if(destination<ST_SYSTEMS && destination!=game.current){
                target=destination;map_return=PAGE_CONTRACTS;page=PAGE_MAP;
            }
        }else if(key & J_A){
            uint8_t contact=ST_ENC_NONE;
            if((contract_selection==ST_CAMPAIGN_COURIER || contract_selection==ST_CAMPAIGN_CORSAIR) &&
               game.campaign.phases[contract_selection]==ST_CAMPAIGN_ACTIVE &&
               st_campaign_world(&game,contract_selection)==game.current)
                contact=st_campaign_orbital_contact(&game);
            if(contact!=ST_ENC_NONE && st_game_encounter_special(&game,contact)){
                enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
                drawn_encounter_round=0u;
                page=PAGE_ENCOUNTER;
                contract_feedback=ST_TRADE_OK;
            }else contract_feedback=st_campaign_advance(&game,contract_selection);
            if(contract_feedback==ST_TRADE_OK){
                st_sram_save(&game);
                saved_game_status=ST_SAVE_ACTIVE;
            }
        }
    }else if(page==PAGE_NEWS){
        if(key & J_B)page=PAGE_SERVICES;
        else if(key & J_LEFT)news_edition=news_edition ? news_edition-1u : ST_NEWS_PAGE_COUNT-1u;
        else if(key & J_RIGHT)news_edition=(uint8_t)((news_edition+1u)%ST_NEWS_PAGE_COUNT);
    }else if(page==PAGE_BANK){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_RIGHT){coverage_feedback=ST_TRADE_NONE;page=PAGE_COVERAGE;}
        else if(key & (J_A|J_SELECT)){
            uint32_t amount=0;
            if(key & J_A)amount=st_game_borrow(&game,500u);
            else amount=st_game_repay(&game,500u);
            bank_feedback=amount ? (key & J_A ? 1u : 2u) : 3u;
            if(amount){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;}
        }
    }else if(page==PAGE_COVERAGE){
        if(key & J_B)page=PAGE_BANK;
        else if(key & J_A){
            if(game.services.escape_pod)coverage_feedback=st_recovery_toggle_insurance(&game);
            else coverage_feedback=st_recovery_buy_pod(&game);
            if(coverage_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;}
        }
    }else if(page==PAGE_MARKET){
        if(key & J_UP)good=good?good-1:ST_GOODS-1;
        if(key & J_DOWN)good=(uint8_t)((good+1u)%ST_GOODS);
        if(key & (J_LEFT|J_RIGHT|J_SELECT))tab_sell^=1u;
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_A){
           if(max_trade_quantity()>0){quantity=1;page=PAGE_TRADE;}
        }
    }else if(page==PAGE_TRADE){
        limit=max_trade_quantity();
        if(key & J_B)page=PAGE_MARKET;
        else if(key & J_A){
           if(limit && quantity>0){
              if(tab_sell)st_game_sell(&game,good,quantity);
              else st_game_buy(&game,good,quantity);
              st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
           }
           page=PAGE_MARKET;
        }else adjust_quantity(key,limit);
    }else if(page==PAGE_CARGO_RECYCLE){
        if(key & J_B)page=cargo_return_page;
        else if(key & J_A){
            if(max_recycle_quantity()){quantity=1u;page=PAGE_RECYCLE_QUANTITY;}
        }else if(key & J_UP)cargo_good=cargo_good ? cargo_good-1u : ST_GOODS-1u;
        else if(key & J_DOWN)cargo_good=(uint8_t)((cargo_good+1u)%ST_GOODS);
    }else if(page==PAGE_RECYCLE_QUANTITY){
        if(key & J_B)page=PAGE_CARGO_RECYCLE;
        else if(key & J_A){
            if(st_game_recycle_cargo(&game,cargo_good,quantity)==ST_TRADE_OK){
                st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
            }
            page=PAGE_CARGO_RECYCLE;
        }else adjust_quantity(key,max_recycle_quantity());
    }else if(page==PAGE_MAP){
        if(key & J_B)page=map_return;
        else if(key & J_UP)choose_target(0);
        else if(key & J_DOWN)choose_target(1);
        else if((key & J_A) && st_map_is_reachable(&game,target)){
            warp_error=ST_TRADE_OK;page=PAGE_WARP;
        }
    }else if(page==PAGE_WARP){
        if(key & J_B)page=PAGE_MAP;
        else if(key & J_A){
            uint8_t rc=st_game_travel(&game,target);
            if(rc==ST_TRADE_OK)finish_warp();
            else if(rc==ST_TRAVEL_DEBT_LIMIT || rc==ST_TRAVEL_NO_FUNDS){warp_error=rc;page=PAGE_WARP;}
            else page=PAGE_MAP; /* failed travel leaves all state intact */
        }
    }else if(page==PAGE_BEACON){
        uint8_t destination=st_game_beacon_destination(&game);
        if(key & J_B){beacon_feedback=ST_TRADE_NONE;page=PAGE_SERVICES;}
        else if((key & J_SELECT) || ((key & J_A) && destination>=ST_SYSTEMS)){
            if(st_game_track_port(&game)){
                beacon_feedback=ST_TRADE_NONE;
                st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
            }
        }else if((key & J_A) && destination!=game.current){
            beacon_feedback=st_game_beacon_jump(&game);
            if(beacon_feedback==ST_TRADE_OK)finish_warp();
        }
    }else if(page==PAGE_SHIP){
        if(key & J_UP)ship_menu=ship_menu?ship_menu-1u:ship_item_count()-1u;
        if(key & J_DOWN)ship_menu=(uint8_t)((ship_menu+1u)%ship_item_count());
        if(key & J_B){page=PAGE_HUB;ship_feedback=255;}
        else if(key & J_A){
            ship_feedback=255;
            if(ship_menu==0u)ship_feedback=st_game_refuel(&game,st_game_fuel_tanks(&game));
            else if(ship_menu==1u)ship_feedback=st_game_repair(&game,65535u);
            else if(ship_menu==2u){chosen_ship=2u;page=PAGE_SHIP_LIST;}
            else if(ship_menu==3u){gear_category=0u;gear_item=0u;page=PAGE_GEAR_LIST;}
            else if(ship_menu==4u){gear_category=0u;gear_slot=0u;page=PAGE_GEAR_SELL;}
            else{
                for(crew_role=0u;crew_role<ST_CREW_ROLES;crew_role++)
                    if(st_crew_has_role(&game,crew_role))break;
                if(crew_role==ST_CREW_ROLES){
                    for(crew_role=0u;crew_role<ST_CREW_ROLES;crew_role++)
                        if(st_crew_candidate_at_port(&game,crew_role))break;
                }
                if(crew_role<ST_CREW_ROLES)page=PAGE_CREW;
            }
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;}
        }
    }else if(page==PAGE_CREW){
        if(key & (J_UP|J_DOWN))ship_feedback=255;
        if(key & J_UP)crew_role=crew_role ? (uint8_t)(crew_role-1u) : ST_CREW_ROLES-1u;
        if(key & J_DOWN)crew_role=(uint8_t)((crew_role+1u)%ST_CREW_ROLES);
        if(key & J_B){page=PAGE_SHIP;ship_feedback=255;}
        else if(key & J_A){
            if(st_crew_has_role(&game,crew_role))ship_feedback=st_crew_dismiss(&game,crew_role);
            else if(st_crew_candidate_at_port(&game,crew_role))ship_feedback=st_crew_hire(&game,crew_role);
            if(ship_feedback==ST_TRADE_OK){
                st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
            }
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
                st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;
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
        else if((key & J_A) && !gear_already_installed())page=PAGE_GEAR_CONFIRM;
    }else if(page==PAGE_GEAR_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_LIST;
        else if(key & J_A){
            ship_feedback=st_game_buy_equipment(&game,gear_category,gear_item);
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;}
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
            if(ship_feedback==ST_TRADE_OK){st_sram_save(&game);saved_game_status=ST_SAVE_ACTIVE;}
            page=PAGE_GEAR_SELL;
        }
    }
    draw();
}
void st_main_loop(void) ST_MAIN_BANKED {
    uint8_t flags=st_sram_load_preferences();
    DISPLAY_ON;
    st_audio_init();
    if(flags&ST_PREF_MUTE)st_audio_set_enabled(0u);
    if(flags&ST_PREF_NO_MUSIC)st_audio_set_music(0u);
    if(flags&ST_PREF_REDUCED_MOTION)st_cinematic_toggle_motion();
    saved_game_status=st_sram_save_status();
    st_sram_load_scores(&scores);
    draw();
    st_audio_play(ST_AUDIO_TITLE);
    while(1){
        uint8_t keys,hit;
        wait_vbl_done();
        st_audio_tick();
        ++ticks;
        keys=joypad();hit=(uint8_t)(keys & (uint8_t)~last_keys);
        last_keys=keys;
        if(arrival_frames){
            --arrival_frames;
            if(!arrival_frames || (hit & (J_A|J_B))){
                arrival_frames=0;
                draw();
            }
        }else if(hit)press(hit);
        st_cinematic_tick();
    }
}
