/* Banked commander screens. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 9
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "career_ui.h"
#include "sram_gb.h"
#include "ui_colors.h"
#include "ending_art.h"

static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};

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


/* Screen-local family colors: identity, not standing or performance.
 * The selected arrow remains the control cue; cursor movement needs no
 * palette updates or second SRAM scan. Paper text has high contrast. */
#define CAREER_PAPER RGB(31,30,25)
static const palette_color_t family_ink[5][4]={
    {RGB(3,8,16),RGB(10,17,25),RGB(21,27,31),CAREER_PAPER},
    {RGB(3,12,12),RGB(9,21,20),RGB(19,29,26),CAREER_PAPER},
    {RGB(12,6,17),RGB(21,12,25),RGB(28,22,31),CAREER_PAPER},
    {RGB(15,8,4),RGB(23,16,10),RGB(29,24,16),CAREER_PAPER},
    {RGB(5,7,11),RGB(13,16,21),RGB(23,26,28),CAREER_PAPER}
};
/* Native 8x8 instrument segments; tiles 236/237 are page-local, outside
 * the console font (other pages, including news, reload their own art). */
#define SKILL_SEGMENT_TILE 236u
static const uint8_t skill_segments[32]={
    0,0,0,0,0,0x7e,0,0x42,0,0x42,0,0x7e,0,0,0,0,
    0,0,0,0,0x7e,0x7e,0x7e,0x42,0x42,0x7e,0x7e,0x7e,0,0,0,0
};
static const palette_color_t skill_ink[4]={
    CAREER_PAPER,RGB(15,29,26),RGB(4,16,17),RGB(2,7,12)
};
static void skill_gauge(uint8_t row,uint8_t value){
    if(value>10u)value=10u;
    if(value)fill_bkg_rect(1u,row,value,1u,SKILL_SEGMENT_TILE+1u);
    if(value<10u)fill_bkg_rect((uint8_t)(1u+value),row,(uint8_t)(10u-value),1u,SKILL_SEGMENT_TILE);
    fill_bkg_rect_attributes(1u,row,10u,1u,6u);
    VBK_REG=VBK_TILES;
}

void st_draw_save_slots(uint8_t selected) __banked{
    uint8_t i,status,row;
    uint16_t days;
    char name[ST_SCORE_MAX_NAME+1u];
    st_ui_colors_claim();
    set_bkg_palette(1u,5u,family_ink[0]);
    gotoxy(0,1);printf("SELECT CAREER SLOT");
    st_ui_color_row(1u,5u);
    for(i=0u;i<ST_SAVE_CAREERS;i++){
        row=(uint8_t)(3u+i*3u); /* Four three-row entries fit above the footer. */
        status=st_sram_slot_summary(i,name,&days);
        gotoxy(0,row);printf("%c SLOT %u: %s",i==selected?'>':' ',(unsigned)(i+1u),
            status==ST_SAVE_EMPTY?"EMPTY":status==ST_SAVE_RESULT?"RESULT":"ACTIVE");
        st_ui_color_row(row,(uint8_t)(i+1u));
        if(status!=ST_SAVE_EMPTY){
            gotoxy(0,row+1u);printf("%s",name);
            gotoxy(0,row+2u);printf("Day %u",(unsigned)days);
        }
    }
    gotoxy(0,17);printf("A: SELECT  B: BACK");
}
/* Palm ViewHighScores and EndOfGame display points / 50 as percent.
 * Keep raw scoring and ranking order untouched, including negative worth. */
void st_draw_score_percent(int32_t points) __banked{
    uint32_t magnitude=points<0?0UL-(uint32_t)points:(uint32_t)points;
    if(points<0)putchar('-');
    print_credits(magnitude/50UL);
    printf(".%u%%",(unsigned)((magnitude%50UL)/5UL));
}
void st_draw_rankings(const STHighScores *scores) __banked{
    static const char *const results[]={"SHIP LOST","RETIRED","MOON VICTORY"};
    uint8_t i;
    st_ui_colors_begin(0u);
    gotoxy(0,1);printf("CAREER RANKINGS");
    st_ui_color_row(1u,ST_UI_HEADING);
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores->entries[i];
        uint8_t row=(uint8_t)(2u+i*5u); /* Three five-row entries, footer at 17. */
        gotoxy(0,row);printf("%u. ",(unsigned)(i+1u));
        if(entry->name[0]){
            printf("%s",results[entry->ending]);
            st_ui_color_row(row,entry->ending==ST_SCORE_MOON?ST_UI_CAUTION:
                entry->ending==ST_SCORE_KILLED?ST_UI_DANGER:ST_UI_INFO);
            gotoxy(0,(uint8_t)(row+1u));printf("%s",entry->name);
            gotoxy(0,(uint8_t)(row+2u));printf("Score: ");st_draw_score_percent(st_career_entry_points(entry));
            gotoxy(0,(uint8_t)(row+3u));printf("Worth: ");print_balance(entry->worth);
            if(entry->worth<0)st_ui_color_row((uint8_t)(row+3u),ST_UI_DANGER);
            gotoxy(0,(uint8_t)(row+4u));printf("Day %u %s",(unsigned)entry->days,level_names[entry->difficulty]);
        }else printf("EMPTY");
    }
    gotoxy(0,17);printf("A/B: TITLE");
}


void st_draw_setup(const uint8_t setup_skills[4],uint8_t setup_difficulty,uint8_t setup_selection,uint8_t remaining,const char *name) __banked {
        uint8_t i;
        st_ui_colors_begin(0u);
        set_bkg_palette(6u,1u,skill_ink);
        set_bkg_data(SKILL_SEGMENT_TILE,2u,skill_segments);
        gotoxy(0,0);printf("NEW COMMANDER");
        st_ui_color_row(0u,ST_UI_HEADING);
        gotoxy(0,1);printf("%s",name[0]?name:"AUTO NAME");
        gotoxy(0,2);printf("Allocate 20 points");
        gotoxy(0,3);printf("Left: %u",(unsigned)remaining);
        st_ui_color_row(3u,remaining?ST_UI_CAUTION:ST_UI_GOOD);
        for(i=0;i<5;i++){
            gotoxy(0,(uint8_t)(5u+i*2u));
            printf("%c%s: ",i==setup_selection?'>':' ',skill_names[i]);
            if(i<4u){
                printf("%u",(unsigned)setup_skills[i]);
                skill_gauge((uint8_t)(6u+i*2u),setup_skills[i]);
            }else printf("%s",level_names[setup_difficulty]);
            if(i==setup_selection)st_ui_color_row((uint8_t)(5u+i*2u),ST_UI_HEADING);
        }
        gotoxy(0,15);printf("SELECT: PICK NAME");
        gotoxy(0,16);printf("LR CHANGE  UD SELECT");
        gotoxy(0,17);printf("A/START OK  B BACK");
}

void st_draw_career(const STGame *game,uint8_t retire) __banked {
        gotoxy(0,3);printf("%s",retire ? "CONFIRM RETIREMENT" : "COMMANDER CAREER");
        gotoxy(0,4);printf("%s",game->commander_name);
        gotoxy(0,5);printf("Day %u %s",(unsigned)game->days,level_names[game->difficulty]);
        gotoxy(0,7);printf("Credits: ");print_credits(game->credits);
        gotoxy(0,8);printf("Debt: ");print_credits(game->debt);
        gotoxy(0,9);printf("Worth: ");print_balance(st_career_worth(game));
        gotoxy(0,10);printf("Police: ");print_balance(game->police_score);
        gotoxy(0,11);printf("Reputation: %u",(unsigned)game->reputation);
        if(retire){gotoxy(0,13);printf("End this career?");}
        else {gotoxy(0,13);printf("RIGHT: STATS");}
        gotoxy(0,15);printf("%s",retire ? "A: END CAREER" : "A: RETIRE");
        if(!retire){gotoxy(0,16);printf("SEL: QUEST LOG");}
        gotoxy(0,17);printf("B: BACK");
}

static const char *record_label(int16_t score){
    static const int16_t limits[]={-70,-30,-10,-5,0,5,10,25,75};
    static const char *const names[]={"Psycho","Villain","Criminal","Crook","Dubious","Clean","Lawful","Trusted","Liked","Hero"};
    uint8_t i=0u;
    while(i<9u && score>=limits[i])i++;
    return names[i];
}
static const char *reputation_label(uint16_t score){
    static const uint16_t limits[]={10,20,40,80,150,300,600,1500};
    static const char *const names[]={"Harmless","Mostly harmless","Poor","Average","Above average","Competent","Dangerous","Deadly","Elite"};
    uint8_t i=0u;
    while(i<8u && score>=limits[i])i++;
    return names[i];
}
void st_draw_commander_stats(const STGame *g) __banked {
    uint8_t i;
    const uint8_t skills[4]={g->commander_pilot,g->commander_fighter,g->commander_trader,g->commander_engineer};
    gotoxy(0,3);printf("COMMANDER STATS");
    gotoxy(0,4);printf("%s",g->commander_name);
    gotoxy(0,6);printf("SKILL     BASE/SHIP");
    for(i=0u;i<4u;i++){
        gotoxy(0,7u+i);printf("%s",skill_names[i]);
        gotoxy(10,7u+i);printf("%u / %u",(unsigned)skills[i],(unsigned)st_game_effective_skill(g,i));
    }
    gotoxy(0,12);printf("Kills: ");print_credits(g->kills);
    gotoxy(0,13);printf("Record: %s",record_label(g->police_score));
    gotoxy(0,14);printf("Rep: %s",reputation_label(g->reputation));
    gotoxy(0,17);printf("B: BACK");
}

/* Nine physical slots and current hull/fuel fit without paging or artwork.
 * Short shield names reserve room for live/max strength at the 20-column edge. */
void st_draw_installed_gear(const STGame *g) __banked{
    const STShipType *ship=&st_shiptypes[g->ship_type];
    static const char *const shield_short[]={"Energy","Reflective","Lightning"};
    uint8_t i;
    gotoxy(0,2);printf("INSTALLED EQUIPMENT");
    gotoxy(0,3);printf("LASERS");
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,4u+i);printf("%u %s",(unsigned)(i+1u),
            i>=ship->weapon_slots?"(not available)":g->weapon[i]<0?"(empty)":st_weapons[(uint8_t)g->weapon[i]].name);
    }
    gotoxy(0,7);printf("SHIELDS");
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,8u+i);printf("%u ",(unsigned)(i+1u));
        if(i>=ship->shield_slots)printf("(not available)");
        else if(g->shield[i]<0)printf("(empty)");
        else{
            uint8_t item=(uint8_t)g->shield[i];
            printf("%s %u/%u",shield_short[item],(unsigned)g->shield_strength[i],(unsigned)st_shields[item].power);
        }
    }
    gotoxy(0,11);printf("GADGETS");
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,12u+i);printf("%u %s",(unsigned)(i+1u),
            i>=ship->gadget_slots?"(not available)":g->gadget[i]<0?"(empty)":st_gadgets[(uint8_t)g->gadget[i]].name);
    }
    gotoxy(0,15);printf("Hull %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    gotoxy(0,16);printf("Fuel %u/%u",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,17);printf("B: BACK");
}

/* Result rendering belongs with career statistics, not the controller bank. */
void st_draw_career_ending(const STGame *g) __banked {
    st_draw_ending_art(g->game_over==ST_CAREER_CHARTERED?ST_ENDING_ART_MOON:
        g->game_over==ST_CAREER_RETIRED?ST_ENDING_ART_RETIRE:ST_ENDING_ART_DEFEAT);
    gotoxy(0,8);
    if(g->game_over==ST_CAREER_CHARTERED)printf("%s",g->campaign.moon_bought ? "MOON CLAIMED" : "SETTLEMENT FOUNDED");
    else if(g->game_over==ST_CAREER_RETIRED)printf("CAREER COMPLETE");
    else printf("SHIP DESTROYED");
    gotoxy(0,9);printf("Day %u",(unsigned)g->days);
    gotoxy(0,10);printf("Score: ");st_draw_score_percent(st_career_points(g));
    gotoxy(0,11);printf("Worth: ");print_balance(st_career_worth(g));
    if(g->game_over==ST_CAREER_CHARTERED){
        gotoxy(0,13);printf("Credits: ");print_credits(g->credits);
    }
    gotoxy(0,12);printf("%s",g->commander_name);
    gotoxy(0,14);printf("Level: %s",level_names[g->difficulty]);
    gotoxy(0,15);printf("A: RANKINGS");
    gotoxy(0,16);printf("START: NEW GAME");
    gotoxy(0,17);printf("B: TITLE");
}
