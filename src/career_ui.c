/* Banked commander screens. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 9
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "career_ui.h"
#include "sram_gb.h"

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


void st_draw_save_slots(uint8_t selected) __banked{
    uint8_t i,status,row;
    uint16_t days;
    char name[ST_SCORE_MAX_NAME+1u];
    gotoxy(0,1);printf("SELECT CAREER SLOT");
    for(i=0u;i<ST_SAVE_CAREERS;i++){
        row=(uint8_t)(3u+i*3u); /* Four three-row entries fit above the footer. */
        status=st_sram_slot_summary(i,name,&days);
        gotoxy(0,row);printf("%c SLOT %u: %s",i==selected?'>':' ',(unsigned)(i+1u),
            status==ST_SAVE_EMPTY?"EMPTY":status==ST_SAVE_RESULT?"RESULT":"ACTIVE");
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
    gotoxy(0,1);printf("CAREER RANKINGS");
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores->entries[i];
        uint8_t row=(uint8_t)(2u+i*5u); /* Three five-row entries, footer at 17. */
        gotoxy(0,row);printf("%u. ",(unsigned)(i+1u));
        if(entry->name[0]){
            printf("%s",results[entry->ending]);
            gotoxy(0,(uint8_t)(row+1u));printf("%s",entry->name);
            gotoxy(0,(uint8_t)(row+2u));printf("Score: ");st_draw_score_percent(st_career_entry_points(entry));
            gotoxy(0,(uint8_t)(row+3u));printf("Worth: ");print_balance(entry->worth);
            gotoxy(0,(uint8_t)(row+4u));printf("Day %u %s",(unsigned)entry->days,level_names[entry->difficulty]);
        }else printf("EMPTY");
    }
    gotoxy(0,17);printf("A/B: TITLE");
}


void st_draw_setup(const uint8_t setup_skills[4],uint8_t setup_difficulty,uint8_t setup_selection,uint8_t remaining,const char *name) __banked {
        uint8_t i;
        gotoxy(0,0);printf("NEW COMMANDER");
        gotoxy(0,1);printf("%s",name);
        gotoxy(0,2);printf("Allocate 20 points");
        gotoxy(0,3);printf("Left: %u",(unsigned)remaining);
        for(i=0;i<5;i++){
            gotoxy(0,(uint8_t)(5u+i*2u));
            printf("%c%s: ",i==setup_selection?'>':' ',skill_names[i]);
            if(i<4u)printf("%u",(unsigned)setup_skills[i]);
            else printf("%s",level_names[setup_difficulty]);
        }
        gotoxy(0,15);printf("SELECT: EDIT NAME");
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

static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-'";
static char draft[ST_SCORE_MAX_NAME+1u];
static uint8_t cursor;
void st_name_editor_begin(const char *name) __banked {
    uint8_t i=0u;
    memset(draft,' ',ST_SCORE_MAX_NAME);
    while(i<ST_SCORE_MAX_NAME && name[i]){draft[i]=name[i];i++;}
    draft[ST_SCORE_MAX_NAME]=0;
    cursor=0u;
}
uint8_t st_name_editor_key(char *name,uint8_t key) __banked {
    uint8_t i;
    if(key & J_B)return 1u;
    if(key & J_A)return st_career_copy_name(name,draft);
    if(key & J_LEFT)cursor=cursor?cursor-1u:ST_SCORE_MAX_NAME-1u;
    else if(key & J_RIGHT)cursor=(uint8_t)((cursor+1u)%ST_SCORE_MAX_NAME);
    else if(key & (J_UP|J_DOWN)){
        for(i=0u;alphabet[i] && alphabet[i]!=draft[cursor];i++){}
        if(!alphabet[i])i=0u;
        if(key & J_UP)i=(uint8_t)((i+1u)%(sizeof(alphabet)-1u));
        else i=i?i-1u:sizeof(alphabet)-2u;
        draft[cursor]=alphabet[i];
    }
    return 0u;
}
void st_draw_name_editor(void) __banked {
    gotoxy(0,0);printf("COMMANDER NAME");
    gotoxy(0,3);printf("Choose up to 20");
    gotoxy(0,4);printf("characters.");
    gotoxy(0,7);printf("%s",draft);
    gotoxy(cursor,8);putchar('^');
    gotoxy(0,11);printf("L/R: MOVE");
    gotoxy(0,12);printf("U/D: CHANGE LETTER");
    gotoxy(0,15);printf("A: ACCEPT NAME");
    gotoxy(0,17);printf("B: CANCEL");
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
