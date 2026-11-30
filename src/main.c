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
#include "career_ui.h"
#include "crew.h"
#include "main_game.h"
#include "audio.h"
#include "cinematic.h"
#include "hangar.h"
#include "shipyard_ui.h"
#include "sram_gb.h"
#include "galaxy_render.h"
#include "trade_render.h"
#include "trade_dialog_ui.h"
#include "trade_screen.h"
#include "map_projection.h"
#include "port_ui.h"
#include "campaign_ui.h"
#include "cargo_quests.h"
#include "experiment.h"
#include "encounter_ui.h"
#include "news_ui.h"
#include "mercenary_ui.h"
#include "ui_input.h"
#include "bank_ui.h"
#include "service_ui.h"

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP, PAGE_SHIP_LIST, PAGE_SHIP_CONFIRM, PAGE_GEAR_LIST, PAGE_GEAR_CONFIRM, PAGE_GEAR_SELL, PAGE_GEAR_SELL_CONFIRM, PAGE_SETUP, PAGE_ENCOUNTER, PAGE_ENDING, PAGE_BANK, PAGE_CAREER, PAGE_RETIRE, PAGE_RANKINGS, PAGE_RESTART, PAGE_COVERAGE };
enum { PAGE_PORT_REPORT = 30, PAGE_FLIGHT_HELP, PAGE_CREW, PAGE_SPECIAL, PAGE_QUEST_LOG, PAGE_NEWS, PAGE_ROSTER, PAGE_AVERAGE, PAGE_FLIGHT_OPTIONS, PAGE_NAME, PAGE_STATS, PAGE_SLOT_SELECT, PAGE_EQUIPMENT_OVERVIEW, PAGE_BANK_AMOUNT, PAGE_SERVICE };
static STGame game;
static STHighScores scores;
static uint8_t page=PAGE_TITLE,menu_item=0,good=0,target=0,tab_sell=0,quantity=1;
static STUIInput ui_input;
static uint8_t jump_mode,average_difference;
static uint8_t dumping; /* 0 market, 1 dump, 2 jettison, 3 plunder, 4 orbit buy, 5 orbit sell */
static uint32_t ticks=1UL;
static uint8_t setup_difficulty=2u,setup_selection=0u;
static uint8_t setup_skills[4]={5u,5u,5u,5u};
static char setup_name[ST_SCORE_MAX_NAME+1u]="COMMANDER";
static uint8_t setup_points_remaining(void){
    uint8_t i,sum=0;
    for(i=0;i<4;i++)sum=(uint8_t)(sum+setup_skills[i]);
    return (uint8_t)(20u-sum);
}
static uint8_t saved_game_status=ST_SAVE_EMPTY;
/* Dirty-only port autosave: approximately five seconds of idle VBlanks. */
#define ST_PORT_SAVE_IDLE_FRAMES 300u
static uint16_t pending_save;
static uint8_t resume_failed;
static uint8_t slot_cursor;
static uint8_t restart_origin;
static uint8_t arrival_frames;
static uint16_t drawn_encounter_round;
static uint8_t enc_feedback=ST_ENC_OUTCOME_ADVANCED;
static uint8_t enc_choice=0u,enc_good=0u,enc_confirm=0u;
/* Only active in the current contact, never serialized. */
static uint8_t enc_auto,enc_last_action,enc_one,help_return;
static uint8_t bank_feedback=0u,warp_error=ST_TRADE_OK;
static STBankAmount bank_edit;
static uint8_t coverage_feedback=ST_TRADE_NONE;
static uint8_t ship_menu=0,chosen_ship=2,gear_category=0,gear_item=0,gear_slot=0,ship_feedback=255;
static uint8_t ship_keep;
static uint8_t service_choice,service_return,service_done;
static uint8_t sell_category;
static uint8_t crew_role;
static const char *const skill_names[4]={"PILOT","FIGHTER","TRADER","ENGINEER"};
static uint8_t campaign_feedback=255u,quest_return,quest_page,quest_pages;
static uint8_t news_index,news_feedback,flight_option;
static uint8_t roster_selected,roster_confirm,roster_feedback;
static const char *const menu_names[]={"MARKET","GALAXY MAP","SHIPYARD","SERVICE SHIP","BANK","CAREER"};
static const uint8_t menu_pages[]={PAGE_MARKET,PAGE_MAP,PAGE_SHIP,PAGE_SERVICE,PAGE_BANK,PAGE_CAREER};
static const uint8_t menu_rows[]={7u,9u,11u,12u,13u,15u};
#define HUB_ITEMS ((uint8_t)(sizeof(menu_pages)/sizeof(menu_pages[0])))
static const char *const ship_actions[]={"FILL FUEL","REPAIR HULL","BUY SHIP","BUY EQUIPMENT","SELL EQUIPMENT","CREW"};
#define SHIP_ITEMS ((uint8_t)(sizeof(ship_actions)/sizeof(ship_actions[0])))
static uint8_t ship_item_count(void){
    return game.services.crew_roles ? SHIP_ITEMS : SHIP_ITEMS-1u;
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
static const char *gear_name(uint8_t category,uint8_t index){
    if(category==ST_EQUIP_WEAPON)return st_weapons[index].name;
    if(category==ST_EQUIP_SHIELD)return st_shields[index].name;
    return st_gadgets[index].name;
}
static uint32_t gear_cost(uint8_t index){
    uint32_t price;
    if(gear_category==ST_EQUIP_WEAPON)price=st_weapons[index].price;
    else if(gear_category==ST_EQUIP_SHIELD)price=st_shields[index].price;
    else price=st_gadgets[index].price;
    return (price*(uint32_t)(100u-game.trader_skill))/100u;
}
static uint8_t sell_slot_count(void){
    const STShipType *ship=&st_shiptypes[game.ship_type];
    return sell_category==ST_EQUIP_WEAPON?ship->weapon_slots:sell_category==ST_EQUIP_SHIELD?ship->shield_slots:ship->gadget_slots;
}
static int8_t gear_owned(uint8_t slot){
    if(sell_category==ST_EQUIP_WEAPON)return game.weapon[slot];
    if(sell_category==ST_EQUIP_SHIELD)return game.shield[slot];
    return game.gadget[slot];
}
static uint8_t gear_already_installed(void){
    return gear_category==ST_EQUIP_GADGET && gear_item!=ST_GADGET_EXTRA_BAYS &&
           st_game_has_gadget(&game,gear_item);
}
static void feedback_line(uint8_t status){
    gotoxy(0,15);
    if(status==ST_TRADE_OK)printf("DONE");
    else if(status==ST_TRADE_NO_FUNDS)printf("NOT ENOUGH CREDITS");
    else if(status==ST_TRADE_NO_SPACE)printf("CARGO TOO FULL");
    else if(status==ST_TRADE_NO_SLOT)printf("NO EQUIPMENT SLOTS");
    else if(status==ST_TRADE_DEBT)printf("REPAY DEBT FIRST");
    else if(status==ST_TRADE_UNAVAILABLE)printf("NOT SOLD HERE");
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

static uint8_t max_trade_quantity(void){
    uint16_t n;
    if(!dumping)return st_trade_screen_max_quantity(&game,good,tab_sell);
    n=dumping==1u ? st_game_dump_limit(&game,good) : dumping==3u ? st_game_encounter_plunder_limit(&game,enc_good) :
        dumping>=4u ? st_game_encounter_trade_limit(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,enc_good) : game.cargo[enc_good];
    return (uint8_t)(n>75u?75u:n);
}
static uint16_t trade_price(void){
    uint8_t selected=dumping>=2u?enc_good:good;
    return dumping==1u ? 5u*(game.difficulty+1u) :
           dumping>=4u ? st_game_encounter_quote(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,selected) :
           dumping>=2u ? 0u : tab_sell?game.sell_price[selected]:game.buy_price[selected];
}
static void header(void){
    gotoxy(0,0);printf("STARPORT TRADER");
    gotoxy(0,1);printf("%s",st_system_names[game.current]);
}
static uint8_t route_target(uint8_t from,uint8_t to){
    (void)from;
    return jump_mode ? to<ST_SYSTEMS && to!=game.current : st_map_is_reachable(&game,to);
}
static void choose_target(uint8_t direction){
    uint8_t n=0,idx=target;
    while(n++ < ST_SYSTEMS) {
        if(direction)idx=(uint8_t)((idx+1u)%ST_SYSTEMS);
        else idx=(idx==0)?ST_SYSTEMS-1:idx-1;
        if(route_target(game.current,idx)){target=idx;return;}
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
    else if(page==PAGE_MAP || page==PAGE_PORT_REPORT || page==PAGE_CREW || page==PAGE_SERVICE ||
            (page>=PAGE_SHIP && page<=PAGE_GEAR_SELL_CONFIRM) || page==PAGE_EQUIPMENT_OVERVIEW)
        set_bkg_palette(0,1,palette_navigator);
    else set_bkg_palette(0,1,palette_classic);
}

static void draw(void){
    uint8_t i;
    if(arrival_frames || page==PAGE_TITLE || page==PAGE_SETUP || page==PAGE_ENDING ||
       page==PAGE_FLIGHT_HELP || page==PAGE_RANKINGS || page==PAGE_RESTART || page==PAGE_SLOT_SELECT)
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
            gotoxy(1,13);printf("%s",resume_failed?"SAVE UNREADABLE":saved_game_status==ST_SAVE_RESULT ? "A: LAST RESULT" : "A: CONTINUE");
        }else{gotoxy(1,13);printf("NEW? RIGHT: GUIDE");}
        gotoxy(1,14);printf("SELECT: COMMANDER");
        gotoxy(1,15);printf("DOWN: RANKINGS");
        gotoxy(1,16);printf("B: SOUND %s",st_audio_enabled() ? "ON" : "OFF");
        gotoxy(1,17);printf("UP:SLOTS %u R:HELP",(unsigned)(st_sram_selected_slot()+1u));
        st_cinematic_title();
        return;
    }
    if(page==PAGE_FLIGHT_HELP){st_draw_flight_help(&game);return;}
    if(page==PAGE_SETUP){st_draw_setup(setup_skills,setup_difficulty,setup_selection,setup_points_remaining(),setup_name);return;}
    if(page==PAGE_NAME){st_draw_name_editor();return;}
    if(page==PAGE_SLOT_SELECT){st_draw_save_slots(slot_cursor);return;}
    if(page==PAGE_RANKINGS){st_sram_load_all_scores(&scores);st_draw_rankings(&scores);return;}
    if(page==PAGE_RESTART){
        gotoxy(0,2);printf("START A NEW CAREER");
        gotoxy(0,6);printf("Replace the saved");
        gotoxy(0,7);printf("career in slot %u?",(unsigned)(st_sram_selected_slot()+1u));
        gotoxy(0,10);printf("Rankings are kept.");
        gotoxy(0,15);printf("A: START NEW CAREER");
        gotoxy(0,17);printf("B: CANCEL");
        return;
    }
    header();
    if(page==PAGE_SERVICE){st_draw_service(&game,service_choice,service_done);return;}
    if(page==PAGE_PORT_REPORT){st_draw_port_report(&game);return;}
    if(page==PAGE_FLIGHT_OPTIONS){st_draw_flight_options(&game,flight_option);return;}
    if(page==PAGE_SPECIAL){st_draw_campaign_event(&game,campaign_feedback);return;}
    if(page==PAGE_QUEST_LOG){quest_pages=st_draw_campaign_log(&game,quest_page);return;}
    if(page==PAGE_NEWS){st_draw_news(&game,news_index,news_feedback);return;}
    if(page==PAGE_ROSTER){st_draw_mercenary_roster(&game,roster_selected,roster_confirm,roster_feedback);return;}
    if(page==PAGE_ENCOUNTER){
        st_draw_encounter(&game,enc_feedback,&enc_choice,&enc_good,&drawn_encounter_round,enc_confirm,enc_last_action);
        if(enc_auto){st_draw_auto_controls(&game,enc_auto);st_auto_begin(&game);}
        return;
    }
    if(page==PAGE_ENDING){
        gotoxy(0,4);
        if(game.game_over==ST_CAREER_CHARTERED)printf("%s",game.campaign.moon_bought ? "MOON CLAIMED" : "SETTLEMENT FOUNDED");
        else if(game.game_over==ST_CAREER_RETIRED)printf("CAREER COMPLETE");
        else printf("SHIP DESTROYED");
        gotoxy(0,6);printf("Day %u",(unsigned)game.days);
        gotoxy(0,8);printf("Score: ");st_draw_score_percent(st_career_points(&game));
        if(game.game_over==ST_CAREER_CHARTERED){
            gotoxy(0,10);printf("Credits: ");print_credits(game.credits);
        }
        gotoxy(0,12);printf("%s",game.commander_name);
        gotoxy(0,15);printf("A: RANKINGS");
        gotoxy(0,16);printf("START: NEW GAME");
        gotoxy(0,17);printf("B: TITLE");
        return;
    }
    if(page==PAGE_CAREER || page==PAGE_RETIRE){st_draw_career(&game,page==PAGE_RETIRE);return;}
    if(page==PAGE_STATS){st_draw_commander_stats(&game);return;}
    if(page==PAGE_BANK){
        st_draw_bank(&game,bank_feedback);
    }else if(page==PAGE_BANK_AMOUNT){
        st_draw_bank_amount(&game,&bank_edit);
    }else if(page==PAGE_COVERAGE){
        gotoxy(0,3);printf("SHIP COVERAGE");
        gotoxy(0,5);printf("Escape pod: %s",game.services.escape_pod ? "READY" : "NONE");
        gotoxy(0,6);printf("Policy: %s",game.services.insurance ? "ACTIVE" : "OFF");
        gotoxy(0,8);
        if(game.services.escape_pod){
            if(game.services.insurance){
                printf("Premium: ");print_credits(st_recovery_premium(&game));printf(" cr");
                gotoxy(0,9);printf("Charged per warp");
                gotoxy(0,10);printf("Cover: ship value");
            }else{
                printf("Flea costs 500 cr");
                gotoxy(0,9);printf("Policy pays value");
            }
            gotoxy(0,11);printf("New Flea; cargo lost");
        }else{
            printf("Pod cost: ");print_credits(ST_ESCAPE_POD_COST);printf(" cr");
            gotoxy(0,10);printf("Policy requires pod");
        }
        gotoxy(0,12);printf("Cash: ");print_credits(game.credits);
        if(coverage_feedback==ST_TRADE_NO_FUNDS){gotoxy(0,13);printf("NOT ENOUGH CREDITS");}
        else if(coverage_feedback==ST_TRADE_UNAVAILABLE){gotoxy(0,13);printf("NOT SOLD HERE");}
        gotoxy(0,14);printf("Fees paid ");print_credits(game.services.fees_paid);
        gotoxy(0,15);
        if(!game.services.escape_pod)printf("A: INSTALL POD");
        else printf("A: %s POLICY",game.services.insurance ? "CANCEL" : "ENABLE");
        gotoxy(0,17);printf("B: BANK");
    }else if(page==PAGE_HUB){
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)game.days,(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,5);printf("%s %u/%u bays",game.ship_type==ST_SHIP_GRASSHOPPER?"Grasshop.":st_shiptypes[game.ship_type].name,(unsigned)st_game_hold(&game),(unsigned)st_game_cargo_bays(&game));
        st_draw_encounter_notice(enc_feedback,6u);
        for(i=0;i<HUB_ITEMS;i++){
           gotoxy(0,menu_rows[i]);
           printf("%c %s",i==menu_item?'>':' ',menu_names[i]);
        }
        gotoxy(0,8);printf("L: MARKET  R: MAP");
        gotoxy(0,16);printf("A: OPEN B:TITLE");
        gotoxy(0,17);printf("START:SAVE SEL:INFO");
    }else if(page==PAGE_MARKET){
        gotoxy(0,2);printf("%s  Cr:",tab_sell?"SELL":"BUY");print_credits(game.credits);
        st_draw_market_prices(&game,good,tab_sell);
        gotoxy(0,15);printf("%s",tab_sell ? "L/R Tabs SEL: Dump" : "LEFT/RIGHT Buy/Sell");
        gotoxy(0,17);printf("B: Back");
    }else if(page==PAGE_TRADE){
        st_draw_trade_dialog(&game,dumping>=2u?enc_good:good,dumping,tab_sell,quantity,max_trade_quantity(),trade_price());
    }else if(page==PAGE_MAP){
        st_draw_galaxy_map_mode(&game,target,jump_mode);
    }else if(page==PAGE_WARP){
        st_draw_warp_confirm(&game,target,jump_mode,warp_error);
    }else if(page==PAGE_AVERAGE){
        st_draw_average_prices(&game,target,average_difference);
    }else if(page==PAGE_SHIP){
        const STShipType *ship=&st_shiptypes[game.ship_type];
        uint8_t item_total=ship_item_count();
        if(ship_menu>=item_total)ship_menu=0u;
        gotoxy(0,2);printf("%s SHIPYARD",ship->name);
        gotoxy(0,3);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,4);printf("Cargo %u/%u",(unsigned)st_game_hold(&game),(unsigned)st_game_cargo_bays(&game));
        gotoxy(0,5);printf("Fuel  %u/%u",(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        gotoxy(0,6);printf("Hull %u/%u",(unsigned)game.hull,(unsigned)st_game_hull_max(&game));
        st_draw_ship_gauges(&game);
        for(i=0;i<item_total;i++){
            gotoxy(0,(uint8_t)(8u+i));
            printf("%c%s",ship_menu==i?'>':' ',ship_actions[i]);
        }
        st_draw_ship_service_hint(&game,ship_menu);
        feedback_line(ship_feedback);
        gotoxy(0,16);printf("R: SERVICE SEL: GEAR");
        gotoxy(0,17);printf("A SELECT  B BACK");
    }else if(page==PAGE_EQUIPMENT_OVERVIEW){
        st_draw_installed_gear(&game);
    }else if(page==PAGE_CREW){
        gotoxy(0,3);printf("CREW CONTRACTS");
        gotoxy(0,5);printf("Berths: %u/%u",(unsigned)st_crew_occupied_berths(&game),
                          (unsigned)st_crew_capacity(game.ship_type));
        gotoxy(0,6);printf("Wages: %u cr/warp",(unsigned)st_crew_wages(&game));
        for(i=0;i<ST_CREW_ROLES;i++){
            gotoxy(0,(uint8_t)(8u+i));printf("%c%s",i==crew_role?'>':' ',skill_names[i]);
            gotoxy(11,(uint8_t)(8u+i));
            if(st_crew_has_role(&game,i))printf("ABOARD");
        }
        gotoxy(0,13);printf("Current skill: %u",(unsigned)st_game_effective_skill(&game,crew_role));
        feedback_line(ship_feedback);
        gotoxy(0,17);printf("%s",st_crew_has_role(&game,crew_role) ? "A DISMISS  B BACK" : "B BACK");
    }else if(page==PAGE_SHIP_LIST || page==PAGE_SHIP_CONFIRM){
        st_draw_ship_offer(&game,chosen_ship,page==PAGE_SHIP_CONFIRM,ship_keep);
    }else if(page==PAGE_GEAR_LIST || page==PAGE_GEAR_CONFIRM){
        uint8_t installed=gear_already_installed();
        uint8_t status=st_game_equipment_buy_status(&game,gear_category,gear_item);
        gotoxy(0,3);printf("EQUIPMENT BUY");
        gotoxy(0,4);printf("%s %u/%u",gear_categories[gear_category],
            (unsigned)(gear_item+1u),(unsigned)item_count());
        gotoxy(0,6);printf("%s",gear_name(gear_category,gear_item));
        if(gear_category==ST_EQUIP_GADGET){gotoxy(0,7);printf("%s",gadget_effects[gear_item]);}
        gotoxy(0,8);printf("Cost: ");print_credits(gear_cost(gear_item));
        gotoxy(0,9);printf("Credits: ");print_credits(game.credits);
        gotoxy(0,11);printf("Tech level: %u",(unsigned)game.galaxy.systems[game.current].market.tech);
        gotoxy(0,12);printf("Needs tech: %u",(unsigned)(gear_category==ST_EQUIP_WEAPON?st_weapons[gear_item].min_tech:gear_category==ST_EQUIP_SHIELD?st_shields[gear_item].min_tech:st_gadgets[gear_item].min_tech));
        if(ship_feedback==ST_TRADE_OK){gotoxy(0,14);printf("DONE");}
        if(installed){gotoxy(0,15);printf("ALREADY INSTALLED");}
        else if(status!=ST_TRADE_OK)feedback_line(status);
        gotoxy(0,16);
        if(page==PAGE_GEAR_CONFIRM)printf("A: CONFIRM BUY");
        else printf("LR: TYPE UP/DN: ITEM");
        gotoxy(0,17);printf("%s",status==ST_TRADE_OK ? "A: OK   B: BACK" : "B: BACK");
    }else if(page==PAGE_GEAR_SELL || page==PAGE_GEAR_SELL_CONFIRM){
        int8_t owned=gear_owned(gear_slot);
        gotoxy(0,3);printf("EQUIPMENT SELL");
        gotoxy(0,4);printf("%s SLOT %u",gear_categories[sell_category],(unsigned)(gear_slot+1u));
        gotoxy(0,6);
        if(gear_slot>=sell_slot_count())printf("(not available)");
        else if(owned<0)printf("(empty slot)");
        else printf("%s",gear_name(sell_category,(uint8_t)owned));
        gotoxy(0,8);printf("Cr: ");print_credits(game.credits);
        feedback_line(ship_feedback);
        gotoxy(0,16);
        if(page==PAGE_GEAR_SELL_CONFIRM)printf("A: CONFIRM SELL");
        else printf("LR: TYPE UP/DN: SLOT");
        gotoxy(0,17);printf("%s",gear_slot<sell_slot_count() && owned>=0?"A: OK   B: BACK":"B: BACK");
    }
}
/* Native speed switch, following the documented KEY1/STOP protocol.
 * Preserve KEY1 bit 7 when arming: real hardware ignores writes to the
 * read-only bit; PyBoy 2.9.0 erroneously stores it before toggling it.
 * As in GBDK cpu_fast/slow, mask interrupts and deselect joypad lines.
 * Only call from foreground loading paths, never an interrupt.
 */
static void loading_speed(uint8_t fast){
#ifndef ST_FORCE_NORMAL_SPEED
    uint8_t mask;
    if(_cpu!=CGB_TYPE || ((KEY1_REG&0x80u)!=0u)==(fast!=0u))return;
    wait_vbl_done();
    mask=IE_REG;
    IE_REG=0u;
    IF_REG=0u;
    P1_REG=0x30u;
    KEY1_REG=(KEY1_REG&0x80u)|1u;
    __asm__("stop");
    IE_REG=mask;
#else
    (void)fast;
#endif
}
/* Every explicit checkpoint also flushes the pending port changes.
 * Do not alter the CRC writer, record sequence or family-bank selection. */
static void save_active(void){
    st_sram_save(&game);
    saved_game_status=ST_SAVE_ACTIVE;
    pending_save=0u;
}
static void save_result(void){
    st_sram_save_profile(&game,&scores);
    saved_game_status=ST_SAVE_RESULT;
    pending_save=0u;
}
static void mark_dirty(void){
    pending_save=ST_PORT_SAVE_IDLE_FRAMES;
}
static void idle_autosave(uint8_t keys){
    if(!pending_save)return;
    /* Do not save while a key is held or the voyage is unresolved.
     * Read-only port screens are safe: proposed menu values aren't game state. */
    if(keys || arrival_frames || game.encounter.active || game.encounter.arrival_pending ||
       game.game_over || page==PAGE_TITLE || page==PAGE_SLOT_SELECT){
        pending_save=ST_PORT_SAVE_IDLE_FRAMES;
        return;
    }
    if(--pending_save==0u)save_active();
}
static void start_new(void){
    uint16_t preferences=ST_PREF_DEFAULT;
    uint8_t leave_empty=0u,combat_options=0u;
    pending_save=0u;
    st_cinematic_clear();
    cls();
    gotoxy(0,5);printf("Creating galaxy...");
    loading_speed(1u);
    if(saved_game_status){
        uint8_t restored=st_sram_load(&game);
        if(restored){
            preferences=game.preferences;leave_empty=game.leave_empty;combat_options=game.combat_options;
            if(restored==ST_RESTORE_RECOVERED)st_sram_load_scores(&scores);
        }
    }
    if(st_game_new_commander(&game,ticks ^ 0xBEEF1234UL,setup_difficulty,
          setup_skills[0],setup_skills[1],setup_skills[2],setup_skills[3])){
        game.preferences=preferences;game.leave_empty=leave_empty;game.combat_options=combat_options;resume_failed=0u;
        (void)st_career_copy_name(game.commander_name,setup_name);
        good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
        gear_category=gear_item=sell_category=gear_slot=0u;
        enc_auto=0u;
        enc_confirm=0u;enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        jump_mode=0u;target=game.current;
        page=PAGE_HUB;
        save_active();
    }else{
        page=PAGE_TITLE;
    }
    /* New-career initialization includes its first durable save. Always
     * restore normal speed before returning to interactive gameplay. */
    loading_speed(0u);
    draw();
}
static void request_new(void){
    if(!saved_game_status){start_new();return;}
    restart_origin=page;
    page=PAGE_RESTART;
    draw();
}
static void move_cursor(uint8_t old_row,uint8_t new_row){
    if(old_row==new_row)return;
    gotoxy(0,old_row);putchar(' ');
    gotoxy(0,new_row);putchar('>');
}
/* Ordinary encounter progress stays in the live WRAM game. Checkpoint
 * the voyage when it finishes (including arrest/rescue), or at a durable
 * career ending. Automatic turns are privately prepared in WRAM and
 * accepted only at their reveal boundary. */
static void accept_encounter_action(uint8_t act){
    if(enc_feedback!=ST_ENC_OUTCOME_INVALID){enc_choice=0u;enc_last_action=act;}
    if(enc_feedback!=ST_ENC_OUTCOME_INVALID){
        if(act==ST_ENC_ACTION_ATTACK || act==ST_ENC_ACTION_FLEE)st_audio_play(ST_AUDIO_COMBAT);
        if(game.game_over){
            (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
            save_result();
            page=PAGE_ENDING;
        }else{
            if(!game.encounter.active)save_active();
            page=game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB;
        }
    }else st_audio_play(ST_AUDIO_CANCEL);
    enc_auto=0u;
    if(enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING && page==PAGE_ENCOUNTER &&
       st_auto_after_round(&game,act,enc_one)){
        enc_auto=act;
    }
}
static void resolve_encounter_action(uint8_t act){
    st_auto_note_before(&game);
    enc_feedback=st_game_encounter_action(&game,act);
    accept_encounter_action(act);
}
static void press(uint8_t key){
    uint8_t limit;
    if(page==PAGE_TITLE && (key & J_B)){
        st_audio_toggle();
        st_save_cartridge_options();
        draw();return;
    }
    if(key & J_B)st_audio_play(ST_AUDIO_CANCEL);
    else if(key & (J_A|J_START|J_SELECT))st_audio_play(ST_AUDIO_CONFIRM);
    else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_audio_play(ST_AUDIO_MOVE);
    /* Pure cursor moves cannot change game state. Do not clear/redraw
     * static screens or checksum every bank just to move an arrow. */
    if(key==J_UP || key==J_DOWN){
        uint8_t old;
        if(page==PAGE_HUB && enc_feedback==ST_ENC_OUTCOME_ADVANCED){
            old=menu_item;
            menu_item=key==J_UP?(menu_item?menu_item-1u:HUB_ITEMS-1u):(uint8_t)((menu_item+1u)%HUB_ITEMS);
            move_cursor(menu_rows[old],menu_rows[menu_item]);
            return;
        }
        if(page==PAGE_MARKET){
            old=good;
            good=key==J_UP?(good?good-1u:ST_GOODS-1u):(uint8_t)((good+1u)%ST_GOODS);
            st_move_market_cursor(&game,old,good,tab_sell);
            return;
        }
        if(page==PAGE_SHIP){
            old=ship_menu;
            ship_menu=key==J_UP?(ship_menu?ship_menu-1u:ship_item_count()-1u):
                (uint8_t)((ship_menu+1u)%ship_item_count());
            move_cursor((uint8_t)(8u+old),(uint8_t)(8u+ship_menu));
            st_draw_ship_service_hint(&game,ship_menu);
            if(ship_feedback!=255u){
                ship_feedback=255u;fill_bkg_rect(0,15,20,1,0u);
            }
            return;
        }
        if(page==PAGE_FLIGHT_OPTIONS){
            old=flight_option;
            flight_option=key==J_UP?(flight_option?flight_option-1u:ST_PREF_COUNT):
                (uint8_t)((flight_option+1u)%(ST_PREF_COUNT+1u));
            st_move_flight_option(&game,old,flight_option);
            return;
        }
        if(page==PAGE_SLOT_SELECT){
            old=slot_cursor;
            slot_cursor=key==J_UP?(slot_cursor?slot_cursor-1u:ST_SAVE_CAREERS-1u):(uint8_t)((slot_cursor+1u)%ST_SAVE_CAREERS);
            move_cursor((uint8_t)(3u+3u*old),(uint8_t)(3u+3u*slot_cursor));
            return;
        }
    }
    if(page==PAGE_TITLE){
        if(key & J_START)request_new();
        else if(key & J_SELECT){page=PAGE_SETUP;draw();}
        else if(key & J_UP){slot_cursor=st_sram_selected_slot();page=PAGE_SLOT_SELECT;draw();}
        else if(key & J_DOWN){page=PAGE_RANKINGS;draw();}
        else if(key & J_RIGHT){help_return=PAGE_TITLE;st_flight_help_begin(0u);page=PAGE_FLIGHT_HELP;draw();}
        else if((key & J_A) && saved_game_status && !resume_failed){
            uint8_t restored;
            loading_speed(1u);
            restored=st_sram_load(&game);
            if(!restored){loading_speed(0u);resume_failed=1u;draw();return;}
            if(restored==ST_RESTORE_RECOVERED){
                /* Scores were loaded before semantic recovery. Refresh
                 * before a pending defeat can commit its final result. */
                st_sram_load_scores(&scores);
                saved_game_status=game.game_over ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
            }
            pending_save=0u;
            if(game.game_over==ST_CAREER_PENDING_DEFEAT &&
                st_career_finish(&game,&scores,ST_CAREER_DEFEAT)){
                save_result();
            }
            page=game.game_over ? PAGE_ENDING :
                (game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB);
            good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
            gear_category=gear_item=sell_category=gear_slot=0u;
            enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
            jump_mode=0u;
            if(!game.game_over)target=game.current;
            loading_speed(0u);
            draw();
        }
        return;
    }
    if(page==PAGE_SLOT_SELECT){
        if(key & J_B){page=PAGE_TITLE;draw();return;}
        if(key & J_UP)slot_cursor=slot_cursor?slot_cursor-1u:ST_SAVE_CAREERS-1u;
        else if(key & J_DOWN)slot_cursor=(uint8_t)((slot_cursor+1u)%ST_SAVE_CAREERS);
        else if(key & J_A){
            if(slot_cursor!=st_sram_selected_slot()){
                (void)st_sram_select_slot(slot_cursor);
                pending_save=0u;
                saved_game_status=st_sram_save_status();resume_failed=0u;
                st_sram_load_scores(&scores);
                /* Do not inherit another player's unsaved commander setup. */
                setup_selection=0u;setup_difficulty=2u;
                memset(setup_skills,5,sizeof(setup_skills));
                strcpy(setup_name,"COMMANDER");
            }
            page=PAGE_TITLE;
        }
        draw();return;
    }
    if(page==PAGE_FLIGHT_HELP){
        uint8_t result=st_flight_help_key(&game,key);
        if(result==1u)page=help_return;
        else if(result==2u)mark_dirty();
        draw();return;
    }
    if(page==PAGE_RESTART){
        if(key & J_B){page=restart_origin;draw();}
        else if(key & (J_A|J_START))start_new();
        return;
    }
    if(page==PAGE_NAME){
        if(st_name_editor_key(setup_name,key))page=PAGE_SETUP;
        draw();return;
    }
    if(page==PAGE_SETUP){
        if(key & J_SELECT){st_name_editor_begin(setup_name);page=PAGE_NAME;draw();return;}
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
            if(page==PAGE_RANKINGS)st_sram_load_scores(&scores);
            page=page==PAGE_ENDING && (key & J_A) ? PAGE_RANKINGS : PAGE_TITLE;
            draw();
        }
        return;
    }
    if(page==PAGE_STATS){if(key & J_B){page=PAGE_CAREER;draw();}return;}
    if(page==PAGE_CAREER || page==PAGE_RETIRE){
        if(page==PAGE_CAREER && (key & J_RIGHT)){page=PAGE_STATS;draw();return;}
        if(key & J_B)page=page==PAGE_CAREER ? PAGE_HUB : PAGE_CAREER;
        else if(page==PAGE_CAREER && (key & J_SELECT)){quest_return=page;quest_page=0u;page=PAGE_QUEST_LOG;}
        else if(key & J_A){
            if(page==PAGE_CAREER)page=PAGE_RETIRE;
            else if(st_career_finish(&game,&scores,ST_CAREER_RETIRED)){
                save_result();
                page=PAGE_ENDING;
            }
        }
        draw();
        return;
    }
    if(page==PAGE_ENCOUNTER){
        uint8_t actions[4],count,act,i;
        if(key & J_START){
            save_active();
            draw();return;
        }
        if(enc_confirm && (key & J_B)){enc_confirm=0u;draw();return;}
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))enc_confirm=0u;
        count=st_game_encounter_options(&game,actions,&enc_good);
        if(enc_choice>=count)enc_choice=0u;
        if(key & J_UP)enc_choice=enc_choice ? enc_choice-1u : count-1u;
        if(key & J_DOWN)enc_choice=(uint8_t)((enc_choice+1u)%count);
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        act=actions[enc_choice];
        if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && (key & (J_LEFT|J_RIGHT)))
            (void)st_game_encounter_select_good(&game,act,(key & J_RIGHT)!=0u,1u,&enc_good);
        if(key & (J_A|J_B|J_SELECT)){
            /* A on the selected action is one round. Shortcut SELECT/B
             * starts opted-in repetition; confirmation preserves intent. */
            if(!enc_confirm)enc_one=(uint8_t)!!((key&J_A) && !(key&(J_B|J_SELECT)));
            if(enc_confirm){
                if(!(key & J_A)){draw();return;}
                act=enc_confirm-1u;
            }else{
                if(key & J_B){
                    act=st_game_encounter_back_action(actions,count);
                    if(act==ST_ENC_ACTION_NO_SHORTCUT){draw();return;}
                }else if(key & J_SELECT)act=ST_ENC_ACTION_ATTACK;
                if(st_game_encounter_needs_confirmation(&game,act)){
                    enc_confirm=act+1u;
                    for(i=0u;i<count;i++)if(actions[i]==act){enc_choice=i;break;}
                    draw();return;
                }
            }
            enc_confirm=0u;
            if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && st_game_encounter_select_good(&game,act,1u,0u,&enc_good)){
                dumping=act==ST_ENC_ACTION_PLUNDER?3u:2u;quantity=1u;page=PAGE_TRADE;
                draw();return;
            }
            if(act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL){
                dumping=act==ST_ENC_ACTION_BUY?4u:5u;quantity=max_trade_quantity()?1u:0u;page=PAGE_TRADE;
                draw();return;
            }
            resolve_encounter_action(act);
        }
        draw();return;
    }
    if(key & J_START){save_active();
        page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;dumping=0u;draw();return;
    }
    if(page==PAGE_HUB){
        if(key & J_B){
            save_active();
            page=PAGE_TITLE;draw();return;
        }
        if(key & (J_UP|J_DOWN|J_A))enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        if(key & J_UP)menu_item=menu_item?menu_item-1:HUB_ITEMS-1u;
        if(key & J_DOWN)menu_item=(uint8_t)((menu_item+1u)%HUB_ITEMS);
        if(key & (J_A|J_LEFT|J_RIGHT)){
            if(key & J_LEFT)menu_item=0u;
            else if(key & J_RIGHT)menu_item=1u;
            page=menu_pages[menu_item];
            if(page==PAGE_MAP){
                jump_mode=0u;
                /* Keep a valid same-port selection, but recheck current fuel,
                 * ship and normal warp rules before allowing confirmation. */
                if(!route_target(game.current,target)){target=game.current;choose_target(1);}
            }
            if(page==PAGE_BANK)bank_feedback=0u;
            if(page==PAGE_SERVICE){service_choice=2u;service_return=PAGE_HUB;service_done=0u;}
        }else if(key & J_SELECT)page=PAGE_PORT_REPORT;
    }else if(page==PAGE_PORT_REPORT){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_RIGHT){quest_return=page;quest_page=0u;page=PAGE_QUEST_LOG;}
        else if(key & J_UP){flight_option=0u;page=PAGE_FLIGHT_OPTIONS;}
        else if(key & J_SELECT){
            news_index=0u;news_feedback=ST_TRADE_NONE;page=PAGE_NEWS;
            if((game.preferences&ST_PREF_NEWS_AUTO) && !game.news_paid){
                news_feedback=st_news_buy(&game);
                if(news_feedback==ST_TRADE_OK)mark_dirty();
            }
        }
        else if(key & J_LEFT){roster_selected=roster_confirm=0u;roster_feedback=ST_TRADE_NONE;page=PAGE_ROSTER;}
        else if((key & J_A) && st_campaign_event(&game)!=ST_EVENT_NONE){
            campaign_feedback=255u;page=PAGE_SPECIAL;
        }
    }else if(page==PAGE_FLIGHT_OPTIONS){
        if(key & J_SELECT){
            help_return=PAGE_FLIGHT_OPTIONS;st_flight_help_begin(1u);page=PAGE_FLIGHT_HELP;
        }else if(key & J_B)page=PAGE_PORT_REPORT;
        else if(key & J_UP)flight_option=flight_option?flight_option-1u:ST_PREF_COUNT;
        else if(key & J_DOWN)flight_option=(uint8_t)((flight_option+1u)%(ST_PREF_COUNT+1u));
        else if(flight_option==ST_PREF_COUNT){
            uint8_t previous=game.leave_empty;
            if((key & J_LEFT) && game.leave_empty)--game.leave_empty;
            else if((key & J_RIGHT) && game.leave_empty<ST_LEAVE_EMPTY_MAX)++game.leave_empty;
            else if(key & J_A)game.leave_empty=0u;
            if(game.leave_empty!=previous){mark_dirty();st_update_flight_option(&game,flight_option);}
            return;
        }else if(flight_option==ST_PREF_COUNT-1u && (key & (J_LEFT|J_RIGHT))){
            st_game_cycle_auto_speed(&game,(key & J_RIGHT)!=0u);
            mark_dirty();st_update_flight_option(&game,flight_option);return;
        }else if(key & J_A){
            game.preferences^=(uint16_t)(1u<<flight_option);mark_dirty();
            st_update_flight_option(&game,flight_option);return;
        }
    }else if(page==PAGE_ROSTER){
        if(roster_confirm){
            if(key & J_B)roster_confirm=0u;
            else if(key & J_A){
                roster_feedback=st_mercenary_dismiss(&game,(uint8_t)(roster_selected-1u));
                roster_confirm=0u;
                if(roster_feedback==ST_TRADE_OK){save_active();}
            }
        }else if(key & J_B)page=PAGE_PORT_REPORT;
        else if(key & J_UP){roster_selected=roster_selected?roster_selected-1u:2u;roster_feedback=ST_TRADE_NONE;}
        else if(key & J_DOWN){roster_selected=(uint8_t)((roster_selected+1u)%3u);roster_feedback=ST_TRADE_NONE;}
        else if(key & J_A){
            if(roster_selected){
                if(game.mercenaries.aboard[roster_selected-1u])roster_confirm=1u;
            }else{
                roster_feedback=st_mercenary_hire(&game,st_mercenary_offer(&game));
                if(roster_feedback==ST_TRADE_OK){save_active();}
            }
        }
    }else if(page==PAGE_NEWS){
        if(key & J_B)page=PAGE_PORT_REPORT;
        else if(!game.news_paid && (key & J_A)){
            news_feedback=st_news_buy(&game);
            if(news_feedback==ST_TRADE_OK)mark_dirty();
        }else if(game.news_paid){
            STNewsStory story;
            if((key & J_UP) && news_index)--news_index;
            else if((key & J_DOWN) && st_news_story(&game,(uint8_t)(news_index+1u),&story))++news_index;
        }
    }else if(page==PAGE_QUEST_LOG){
        if(key & J_B)page=quest_return;
        else if((key & J_UP) && quest_page)quest_page--;
        else if((key & J_DOWN) && quest_page+1u<quest_pages)quest_page++;
    }else if(page==PAGE_SPECIAL){
        if(key & J_B)page=PAGE_PORT_REPORT;
        else if((key & J_A) && campaign_feedback!=ST_TRADE_OK){
            if(st_campaign_event(&game)==ST_EVENT_MOON_CLAIM &&
               st_career_finish(&game,&scores,ST_CAREER_CHARTERED)){
                save_result();page=PAGE_ENDING;
            }else{
                campaign_feedback=st_campaign_accept(&game);
                if(campaign_feedback==ST_TRADE_OK){
                    save_active();
                }
            }
        }
    }else if(page==PAGE_BANK){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_RIGHT){coverage_feedback=ST_TRADE_NONE;page=PAGE_COVERAGE;}
        else if(key & (J_UP|J_DOWN)){
            if(st_bank_edit_open(&game,&bank_edit,(uint8_t)((key & J_DOWN)!=0u)))page=PAGE_BANK_AMOUNT;
            else bank_feedback=3u;
        }
        else if(key & (J_A|J_SELECT)){
            uint32_t amount=0;
            if(key & J_A)amount=st_game_borrow(&game,500u);
            else amount=st_game_repay(&game,500u);
            bank_feedback=amount ? (key & J_A ? 1u : 2u) : 3u;
            if(amount)mark_dirty();
        }
    }else if(page==PAGE_BANK_AMOUNT){
        if(key & J_B)page=PAGE_BANK;
        else if(key & J_A){
            bank_feedback=st_bank_edit_commit(&game,&bank_edit);
            if(bank_feedback)mark_dirty();
            page=PAGE_BANK;
        }else {st_bank_edit_key(&bank_edit,key);return;}
    }else if(page==PAGE_COVERAGE){
        if(key & J_B)page=PAGE_BANK;
        else if(key & J_A){
            if(game.services.escape_pod)coverage_feedback=st_recovery_toggle_insurance(&game);
            else coverage_feedback=st_recovery_buy_pod(&game);
            if(coverage_feedback==ST_TRADE_OK){save_active();}
        }
    }else if(page==PAGE_MARKET){
        if(key & J_UP)good=good?good-1:ST_GOODS-1;
        if(key & J_DOWN)good=(uint8_t)((good+1u)%ST_GOODS);
        if(key & (J_LEFT|J_RIGHT))tab_sell^=1u;
        if(key & J_B)page=PAGE_HUB;
        else if((key & J_SELECT) && tab_sell){
            if(st_game_dump_limit(&game,good)){dumping=1u;quantity=1u;page=PAGE_TRADE;}
        }else if(key & J_SELECT)tab_sell=1u;
        else if(key & J_A){
           dumping=0u;
           if(max_trade_quantity()>0){quantity=1;page=PAGE_TRADE;}
        }
    }else if(page==PAGE_TRADE){
        uint8_t previous=quantity;
        limit=max_trade_quantity();
        quantity=st_ui_quantity(quantity,limit,0);
        if(key & (J_B|J_A)){
           if(dumping>=4u){
               if((key & J_A) && !(key & J_B) && limit && quantity)
                   enc_feedback=st_game_encounter_trade_amount(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,enc_good,quantity);
               else enc_feedback=st_game_encounter_action(&game,ST_ENC_ACTION_IGNORE);
               dumping=0u;enc_choice=0u;
               if(game.game_over){
                   (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
                   save_result();page=PAGE_ENDING;
               }else{
                   if(enc_feedback!=ST_ENC_OUTCOME_INVALID && !game.encounter.active)save_active();
                   page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
               }
               draw();return;
           }
           if((key & J_A) && !(key & J_B) && limit && quantity>0){
              uint8_t rc;
              if(dumping>=2u){
                  enc_feedback=dumping==2u?st_game_encounter_jettison(&game,enc_good,quantity):
                      st_game_encounter_plunder(&game,enc_good,quantity);
                  if(enc_feedback!=ST_ENC_OUTCOME_INVALID && !game.encounter.active)save_active();
              }else{
                  if(dumping==1u)rc=st_game_dump(&game,good,quantity);
                  else if(tab_sell)rc=st_game_sell(&game,good,quantity);
                  else rc=st_game_buy(&game,good,quantity);
                  if(rc==ST_TRADE_OK)mark_dirty();
              }
           }
           page=dumping>=2u?PAGE_ENCOUNTER:PAGE_MARKET;dumping=0u;
        }else if(key & J_SELECT)quantity=st_ui_quantity_toggle_max(quantity,limit);
        else{
            if(key & J_UP)quantity=st_ui_quantity(quantity,limit,1);
            if(key & J_DOWN)quantity=st_ui_quantity(quantity,limit,-1);
            if(key & J_RIGHT)quantity=st_ui_quantity(quantity,limit,5);
            if(key & J_LEFT)quantity=st_ui_quantity(quantity,limit,-5);
        }
        if(page==PAGE_TRADE){
            if(previous!=quantity)st_draw_trade_values(&game,dumping>=2u?enc_good:good,(uint8_t)(dumping==5u || (!dumping && tab_sell)),quantity,limit,1u,trade_price());
            return;
        }
    }else if(page==PAGE_MAP){
        uint8_t previous_target=target,previous_mode=jump_mode;
        if(key & J_B){page=PAGE_HUB;jump_mode=0u;}
        else if((key & J_SELECT) && game.experiment_status==ST_EX_READY){
            jump_mode^=1u;
            if(!route_target(game.current,target)){target=game.current;choose_target(1);}
        }
        else if(key & J_UP)choose_target(0);
        else if(key & J_DOWN)choose_target(1);
        else if(jump_mode && (key & (J_LEFT|J_RIGHT))){
            uint8_t count=10u;
            while(count--)choose_target((key & J_RIGHT)!=0u);
        }
        else if((key & J_A) && route_target(game.current,target)){
            warp_error=ST_TRADE_OK;page=PAGE_WARP;
        }
        if(page==PAGE_MAP && jump_mode==previous_mode){
            if(target!=previous_target)st_move_galaxy_target(&game,target,jump_mode);
            return;
        }
    }else if(page==PAGE_AVERAGE){
        if(key & J_B)page=PAGE_WARP;
        else if(key & (J_A|J_LEFT|J_RIGHT)){average_difference^=1u;game.preferences^=ST_PREF_PRICE_DIFF;mark_dirty();}
    }else if(page==PAGE_WARP){
        if(key & J_B)page=PAGE_MAP;
        else if(key & J_SELECT){average_difference=(uint8_t)((game.preferences&ST_PREF_PRICE_DIFF)!=0u);page=PAGE_AVERAGE;}
        else if(key & J_A){
            uint8_t rc=warp_error==ST_TRAVEL_WILD_UNARMED ? st_game_travel_dismiss_wild(&game,target,jump_mode) :
                jump_mode ? st_game_singularity(&game,target) : st_game_travel(&game,target);
            if(rc==ST_TRADE_OK){
                if(game.game_over){
                    (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
                    save_result();
                    page=PAGE_ENDING;draw();return;
                }
                jump_mode=0u;
                page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
                enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
                target=game.current;
                /* Save the generated voyage/contact before player input. */
                save_active();
                drawn_encounter_round=0;
                st_audio_play(ST_AUDIO_WARP);
                arrival_frames=st_cinematic_reduced_motion() ? 0u : ST_CINEMATIC_DURATION;
            }
            else if(rc==ST_TRAVEL_DEBT_LIMIT || rc==ST_TRAVEL_NO_FUNDS || rc==ST_TRAVEL_WILD_UNARMED){warp_error=rc;page=PAGE_WARP;}
            else page=PAGE_MAP; /* failed travel leaves all state intact */
        }
    }else if(page==PAGE_SHIP){
        if(key & J_UP)ship_menu=ship_menu?ship_menu-1u:ship_item_count()-1u;
        if(key & J_DOWN)ship_menu=(uint8_t)((ship_menu+1u)%ship_item_count());
        if(key & J_B){page=PAGE_HUB;ship_feedback=255;}
        else if(key & J_RIGHT){service_choice=2u;service_return=PAGE_SHIP;service_done=0u;page=PAGE_SERVICE;}
        else if(key & J_SELECT)page=PAGE_EQUIPMENT_OVERVIEW;
        else if(key & J_A){
            ship_feedback=255;
            if(ship_menu==0u)ship_feedback=st_game_refuel(&game,st_game_fuel_tanks(&game));
            else if(ship_menu==1u)ship_feedback=st_game_repair(&game,65535u);
            else if(ship_menu==2u){chosen_ship=game.ship_type<ST_BUYABLE_SHIPS?game.ship_type:ST_SHIP_GNAT;page=PAGE_SHIP_LIST;}
            else if(ship_menu==3u)page=PAGE_GEAR_LIST;
            else if(ship_menu==4u){sell_category=0u;gear_slot=0u;page=PAGE_GEAR_SELL;}
            else{
                for(crew_role=0u;crew_role<ST_CREW_ROLES;crew_role++)
                    if(st_crew_has_role(&game,crew_role))break;
                if(crew_role<ST_CREW_ROLES)page=PAGE_CREW;
            }
            if(ship_feedback==ST_TRADE_OK)mark_dirty();
        }
    }else if(page==PAGE_SERVICE){
        if(key & J_B)page=service_return;
        else if(key & J_UP){service_choice=service_choice?service_choice-1u:2u;service_done=0u;}
        else if(key & J_DOWN){service_choice=(uint8_t)((service_choice+1u)%3u);service_done=0u;}
        else if(key & J_A){
            if(st_game_service_apply(&game,service_choice+1u)){mark_dirty();service_done=1u;}
        }
    }else if(page==PAGE_EQUIPMENT_OVERVIEW){
        if(key & J_B)page=PAGE_SHIP;
    }else if(page==PAGE_CREW){
        if(key & (J_UP|J_DOWN))ship_feedback=255;
        if(key & J_UP)crew_role=crew_role ? (uint8_t)(crew_role-1u) : ST_CREW_ROLES-1u;
        if(key & J_DOWN)crew_role=(uint8_t)((crew_role+1u)%ST_CREW_ROLES);
        if(key & J_B){page=PAGE_SHIP;ship_feedback=255;}
        else if(key & J_A){
            ship_feedback=st_crew_dismiss(&game,crew_role);
            if(ship_feedback==ST_TRADE_OK){
                save_active();
                if(!game.services.crew_roles){ship_menu=0u;page=PAGE_SHIP;}
            }
        }
    }else if(page==PAGE_SHIP_LIST){
        if(key & J_UP)chosen_ship=chosen_ship?chosen_ship-1u:ST_BUYABLE_SHIPS-1u;
        if(key & J_DOWN)chosen_ship=(uint8_t)((chosen_ship+1u)%ST_BUYABLE_SHIPS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_A && chosen_ship!=game.ship_type){
            ship_keep=st_game_ship_transfer_mask(&game,chosen_ship);page=PAGE_SHIP_CONFIRM;
        }
    }else if(page==PAGE_SHIP_CONFIRM){
        if(key & J_B)page=PAGE_SHIP_LIST;
        else if(key & (J_LEFT|J_RIGHT)){
            uint8_t available=st_game_ship_transfer_mask(&game,chosen_ship);
            do{ship_keep=(uint8_t)((ship_keep+(key & J_RIGHT ? 1u : 7u))&7u);}while(ship_keep&~available);
        }else if(key & J_A){
            ship_feedback=st_game_purchase_ship_selected(&game,chosen_ship,ship_keep);
            if(ship_feedback==ST_TRADE_OK){
                save_active();
                /* Map entry revalidates the remembered destination. */
                page=PAGE_SHIP;
            }else page=PAGE_SHIP_LIST;
        }
    }else if(page==PAGE_GEAR_LIST){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))ship_feedback=255u;
        if(key & J_LEFT)gear_category=gear_category?gear_category-1u:2u,gear_item=0u;
        if(key & J_RIGHT)gear_category=(uint8_t)((gear_category+1u)%3u),gear_item=0u;
        if(key & J_UP)gear_item=gear_item?gear_item-1u:(uint8_t)(item_count()-1u);
        if(key & J_DOWN)gear_item=(uint8_t)((gear_item+1u)%item_count());
        if(key & J_B)page=PAGE_SHIP;
        else if((key & J_A) && st_game_equipment_buy_status(&game,gear_category,gear_item)==ST_TRADE_OK)page=PAGE_GEAR_CONFIRM;
    }else if(page==PAGE_GEAR_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_LIST;
        else if(key & J_A){
            ship_feedback=st_game_buy_equipment(&game,gear_category,gear_item);
            if(ship_feedback==ST_TRADE_OK){save_active();}
            page=PAGE_GEAR_LIST;
        }
    }else if(page==PAGE_GEAR_SELL){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))ship_feedback=255u;
        if(key & J_LEFT)sell_category=sell_category?sell_category-1u:2u,gear_slot=0u;
        if(key & J_RIGHT)sell_category=(uint8_t)((sell_category+1u)%3u),gear_slot=0u;
        if(key & J_UP)gear_slot=gear_slot?gear_slot-1u:ST_SLOTS-1u;
        if(key & J_DOWN)gear_slot=(uint8_t)((gear_slot+1u)%ST_SLOTS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_A && gear_slot<sell_slot_count() && gear_owned(gear_slot)>=0)page=PAGE_GEAR_SELL_CONFIRM;
    }else if(page==PAGE_GEAR_SELL_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_SELL;
        else if(key & J_A){
            ship_feedback=st_game_sell_equipment(&game,sell_category,gear_slot);
            if(ship_feedback==ST_TRADE_OK){save_active();}
            page=PAGE_GEAR_SELL;
        }
    }
    draw();
}
/* Explicit allowlist: no repeated tab toggles, combat shortcuts, or
 * confirmation-screen actions. Modal roster dismissal disables navigation. */
static uint8_t repeat_mask(void){
    if(arrival_frames)return 0u;
    if(page==PAGE_TRADE || page==PAGE_BANK_AMOUNT || page==PAGE_NAME || page==PAGE_GEAR_LIST || page==PAGE_GEAR_SELL ||
       page==PAGE_SETUP || (page==PAGE_FLIGHT_OPTIONS && flight_option==ST_PREF_COUNT) ||
       (page==PAGE_MAP && jump_mode))
        return J_UP|J_DOWN|J_LEFT|J_RIGHT;
    if(page==PAGE_HUB || page==PAGE_MARKET || page==PAGE_MAP ||
       page==PAGE_SERVICE || page==PAGE_SHIP || page==PAGE_SHIP_LIST || page==PAGE_SLOT_SELECT ||
       page==PAGE_CREW || page==PAGE_FLIGHT_OPTIONS || page==PAGE_QUEST_LOG ||
       (page==PAGE_ROSTER && !roster_confirm) || (page==PAGE_NEWS && game.news_paid))
        return J_UP|J_DOWN;
    return 0u;
}
void st_main_loop(void) ST_MAIN_BANKED {
    DISPLAY_ON;
    st_audio_init();
    st_sram_restore_selected_slot();
    st_restore_cartridge_options();
    saved_game_status=st_sram_save_status();
    st_sram_load_scores(&scores);
    draw();
    st_audio_play(ST_AUDIO_TITLE);
    while(1){
        uint8_t keys,hit;
        wait_vbl_done();
        st_audio_tick();
        ++ticks;
        keys=joypad();
        hit=st_ui_input(&ui_input,keys,repeat_mask());
        if(arrival_frames){
            --arrival_frames;
            if(!arrival_frames || (hit & (J_A|J_B))){
                arrival_frames=0;
                draw();
            }
        }else if(page==PAGE_ENCOUNTER && enc_auto){
            uint8_t decision=st_auto_poll(&game,enc_auto,keys,hit,&enc_feedback);
            if(decision==ST_AUTO_STOP){
                enc_auto=0u;draw();
                ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }else if(decision==ST_AUTO_REVEAL){
                accept_encounter_action(enc_auto);
                if(enc_auto){
                    drawn_encounter_round=game.encounter.session.rounds;
                    st_cinematic_round(enc_last_action);
                    st_auto_begin(&game);
                }else draw();
                st_ui_disarm(&ui_input);
            }
        }else if(hit){
            uint8_t previous_page=page;
            press(hit);
            if(page!=previous_page || arrival_frames)st_ui_disarm(&ui_input);
        }
        /* The live buffer is private while automation is pending. */
        if(!enc_auto)idle_autosave(keys);
        st_cinematic_tick();
    }
}
