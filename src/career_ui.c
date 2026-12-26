/* Banked commander screens. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 9
#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "career_ui.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#include "main_screen.h"
#endif
#include "ui_text_row.h"
#include "ui_font.h"
#include "sram_gb.h"
#include "ui_colors.h"
#include "ending_art.h"
#include "condition_gauge.h"
#ifdef ST_MOON_FINALE_PREVIEW
#include "moon_finale.h"
#endif

static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};

/* Render any uint32_t, including 0 and 4294967295, without the
 * LR35902's expensive 32-bit division/modulo or string reversal.
 * The fixed decimal places bound each loop to nine subtractions. */
static void print_credits(uint32_t value) {
    static const uint32_t places[]={1000000000UL,100000000UL,10000000UL,
        1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,started=0u;
    for(i=0u;i<10u;i++){
        uint32_t place=places[i];
        char digit='0';
        while(value>=place){value-=place;++digit;}
        if(digit!='0'||started||i==9u){putchar(digit);started=1u;}
    }
}

#ifdef ST_MOON_FINALE_PREVIEW
void st_draw_credit_amount(uint32_t value) __banked {
    print_credits(value);
}
#endif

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

void st_draw_save_slots(uint8_t selected) __banked{
    uint8_t i,status,row;
    uint16_t days;
    char name[ST_SCORE_MAX_NAME+1u];
    st_ui_colors_claim();
    set_bkg_palette(1u,5u,family_ink[0]);
    st_console_heading(1u,ST_HEAD_SLOTS);
    st_console_rule(16u,0u);
    st_ui_color_row(1u,5u);
#if defined(ST_ACHIEVEMENT_REVIEW) && defined(ST_TITLE_ART_PREVIEW)
    if(!st_main_title_menu){gotoxy(0u,15u);printf("Up/Down  A: Play");}
#endif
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
    st_ui_action_footer(ST_CTL_SELECT,ST_CTL_BACK,6u);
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
    /* Each result opens a five-line record. Keep the result color
     * independent from the sign of the commander's net worth. */
    static const palette_color_t retired[4]={RGB(3,9,15),RGB(7,13,19),RGB(14,23,27),RGB(23,31,31)};
    static const palette_color_t victory[4]={RGB(10,7,9),RGB(15,9,4),RGB(24,17,5),RGB(31,27,13)};
    static const palette_color_t lost[4]={RGB(9,4,9),RGB(16,6,8),RGB(25,12,13),RGB(31,21,21)};
    uint8_t i;
    st_ui_colors_begin(1u);
    set_bkg_palette(ST_UI_INFO,1u,retired);
    set_bkg_palette(ST_UI_CAUTION,1u,victory);
    set_bkg_palette(ST_UI_DANGER,1u,lost);
#ifdef ST_ACHIEVEMENT_REVIEW
    gotoxy(1u,0u);printf("SEL: ACHIEVEMENTS");
#else
    st_console_rule(0u,0u);
#endif
    st_console_heading(1u,ST_HEAD_RANK);
    st_ui_color_row(1u,ST_UI_HEADING);
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores->entries[i];
        uint8_t row=(uint8_t)(2u+i*5u); /* Three five-row entries, footer at 17. */
        gotoxy(1,row);printf("%u. ",(unsigned)(i+1u));
        if(entry->name[0]){
            printf("%s",results[entry->ending]);
            st_ui_color_row(row,entry->ending==ST_SCORE_MOON?ST_UI_CAUTION:
                entry->ending==ST_SCORE_KILLED?ST_UI_DANGER:ST_UI_INFO);
            gotoxy((20u-(uint8_t)strlen(entry->name))/2u,row+1u);printf("%s",entry->name);
            gotoxy(1,(uint8_t)(row+2u));printf("Score: ");st_draw_score_percent(st_career_entry_points(entry));
            gotoxy(1,(uint8_t)(row+3u));printf("Worth: ");print_balance(entry->worth);
            if(entry->worth<0)st_ui_color_row((uint8_t)(row+3u),ST_UI_DANGER);
            gotoxy(0,(uint8_t)(row+4u));printf("Day %u %s",(unsigned)entry->days,level_names[entry->difficulty]);
        }else{
            printf("EMPTY");
            st_ui_color_row(row,ST_UI_INFO);
            st_console_rule(row+2u,0u);
        }
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
    gotoxy(0u,17u);printf("Right: NG+");
#else
    st_ui_action_footer(ST_CTL_DONE,ST_CTL_TITLE,7u);
#endif
}


/* Original neutral flight insignia, 80x24 native pixels. Not an earned
 * rank or a profile reward. Page-local VRAM bank 1 tiles 0..29; all three
 * dossier screens share the same crest and dark warm-text instrument ink. */
static const uint8_t dossier_crest[480]={
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0x00,0x00,0x00,0x00,0x10,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x80,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xfc,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x03,0x00,0x03,0x00,0x06,0x01,
    0x01,0x00,0x1f,0x00,0x7e,0x01,0xe1,0x1f,0xc1,0x3f,0x83,0x73,0x03,0xe3,0x07,0xc7,
    0x00,0x00,0xf0,0x00,0xfc,0x00,0x0e,0xf0,0x07,0xf8,0x83,0x9c,0x81,0x8e,0xc0,0xc7,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x80,0x00,0xc0,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3f,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x01,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xfc,0x00,0x00,0x00,0x00,0x08,
    0x3f,0x1f,0x1f,0x00,0x0f,0x00,0x03,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0xff,0xff,0xff,0x00,0xff,0x00,0xc0,0x3f,0xff,0x00,0xff,0x00,0x0f,0x00,0x00,0x00,
    0xff,0xff,0xff,0x00,0xff,0x00,0x00,0xff,0xff,0x00,0xff,0x00,0x80,0x7f,0x7f,0x00,
    0x06,0x01,0xc6,0x01,0xf6,0x01,0x3d,0xc3,0xfe,0x01,0xfe,0x01,0x06,0xf9,0xfe,0x01,
    0x0f,0x8f,0x3c,0xbf,0xf8,0xff,0xf8,0xff,0x78,0xff,0x0c,0x8f,0x04,0x87,0x02,0xc3,
    0xc0,0xc3,0x70,0xf3,0x3c,0xff,0x0f,0xff,0x3c,0xff,0x60,0xe3,0xc0,0xc3,0x80,0x87,
    0xc0,0x00,0xc3,0x00,0xcf,0x00,0x7c,0x83,0xff,0x00,0xff,0x00,0xe0,0x1f,0xff,0x00,
    0xff,0xff,0xff,0x00,0xff,0x00,0x00,0xff,0xff,0x00,0xff,0x00,0x01,0xfe,0xfe,0x00,
    0xff,0xff,0xff,0x00,0xff,0x00,0x03,0xfc,0xff,0x00,0xff,0x00,0xf0,0x00,0x00,0x00,
    0xfc,0xf8,0xf8,0x00,0xf0,0x00,0xc0,0x00,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x10,0x00,0x00,0x3f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x80,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x0f,0x00,0x03,0x00,0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0xff,0x00,0xf3,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x02,0xe3,0x83,0x73,0xc3,0x3f,0xe1,0x1f,0x7f,0x01,0x1f,0x00,0x01,0x00,0x00,0x00,
    0x81,0x8e,0x83,0x9c,0x87,0xf8,0x0e,0xf0,0xfc,0x00,0xf0,0x00,0x00,0x00,0x00,0x00,
    0xff,0x00,0x8f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0xf0,0x00,0xc0,0x00,0x3f,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x01,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x08,0x00,0x00,0xfc,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};
static const uint8_t dossier_map[30]={
    0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,
    20,21,22,23,24,25,26,27,28,29
};
static const palette_color_t dossier_text[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t dossier_ink[4]={
    RGB(1,4,9),RGB(7,14,20),RGB(15,24,27),RGB(30,31,25)
};
static void dossier_begin(uint8_t retire){
    set_bkg_palette(0u,1u,dossier_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,dossier_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,30u,dossier_crest);
    VBK_REG=VBK_TILES;
    /* Replace the generic port header completely, including both margins. */
    fill_bkg_rect(0u,0u,20u,3u,0u);
    set_bkg_tiles(5u,0u,10u,3u,dossier_map);
    fill_bkg_rect_attributes(5u,0u,10u,3u,0x0eu);
    VBK_REG=VBK_TILES;
    st_ui_color_row(3u,retire?ST_UI_CAUTION:ST_UI_HEADING);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(17u,ST_UI_INFO);
}
void st_draw_career(const STGame *game,uint8_t retire) __banked {
        int32_t worth=st_career_worth(game);
        dossier_begin(retire);
        st_console_heading(3u,retire?ST_HEAD_RETIRE:ST_HEAD_CAREER);
        gotoxy((20u-(uint8_t)strlen(game->commander_name))/2u,4);printf("%s",game->commander_name);
        gotoxy(0,5);printf("Day %u %s",(unsigned)game->days,level_names[game->difficulty]);
        gotoxy(0,6);printf("At: %s",st_system_names[game->current]);
        gotoxy(0,7);printf("Credits: ");print_credits(game->credits);
        gotoxy(0,8);printf("Debt: ");print_credits(game->debt);
        gotoxy(0,9);printf("Worth: ");print_balance(worth);
        st_ui_color_row(9u,worth<0?ST_UI_DANGER:ST_UI_INFO);
        if(game->debt)st_ui_color_row(8u,ST_UI_CAUTION);
        if(game->police_score< -5)st_ui_color_row(10u,ST_UI_CAUTION);
        gotoxy(0,10);printf("Police: ");print_balance(game->police_score);
        gotoxy(0,11);printf("Reputation: %u",(unsigned)game->reputation);
        st_console_rule(12u,ST_UI_INFO);
        if(retire){
            gotoxy(2,14);printf("End this career?");
            gotoxy(1,15);printf("Cannot be undone.");
            st_ui_color_row(14u,ST_UI_CAUTION);
            st_ui_color_row(15u,ST_UI_DANGER);
            st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,7u);
        }else{
#ifdef ST_ACHIEVEMENT_REVIEW
            gotoxy(1,13);printf("Left: Achievements");
            st_ui_color_row(13u,ST_UI_INFO);
#endif
            gotoxy(1,14);printf("Right:  Stats");
            gotoxy(1,15);printf("Select: Quest log");
            st_ui_color_row(14u,ST_UI_INFO);
            st_ui_color_row(15u,ST_UI_INFO);
            st_ui_action_footer(ST_CTL_RETIRE,ST_CTL_BACK,7u);
        }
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
    dossier_begin(0u);
    st_console_heading(3u,ST_HEAD_STATS);
    gotoxy((20u-(uint8_t)strlen(g->commander_name))/2u,4);printf("%s",g->commander_name);
    gotoxy(0,5);printf("At: %s",st_system_names[g->current]);
    gotoxy(0,6);printf("SKILL     BASE/SHIP");
    st_ui_color_row(6u,ST_UI_HEADING);
    for(i=0u;i<4u;i++){
        uint8_t effective=st_game_effective_skill(g,i);
        gotoxy(0,7u+i);printf("%s",skill_names[i]);
        gotoxy(10,7u+i);printf("%u / %u",(unsigned)skills[i],(unsigned)effective);
        /* Exact base/effective numbers stay authoritative; use an accent
         * only for a real crew/difficulty/equipment skill difference. */
        if(effective!=skills[i]){
            fill_bkg_rect_attributes(10u,7u+i,10u,1u,effective>skills[i]?ST_UI_GOOD:ST_UI_CAUTION);
            VBK_REG=VBK_TILES;
        }
    }
    st_console_rule(11u,ST_UI_INFO);
    gotoxy(0,12);printf("Kills: ");print_credits(g->kills);
    gotoxy(0,13);printf("Record: %s",record_label(g->police_score));
    if(g->police_score< -5)st_ui_color_row(13u,ST_UI_CAUTION);
    gotoxy(0,14);printf("Rep: %s",reputation_label(g->reputation));
    gotoxy(0,16);printf("Right: Lifetime");st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
}

/* Nine physical slots and current hull/fuel fit without paging.
 * Group counts describe fitted equipment, not inferred upgrade advice.
 * Charge colors follow the same quarter/half thresholds as combat.
 * Unavailable slots have their own subdued ink; actual empty slots
 * remain readable at normal contrast. Exact numbers are authoritative. */
static const palette_color_t unavailable_ink[4]={
    RGB(1,4,9),RGB(7,11,15),RGB(12,17,21),RGB(17,21,24)
};
/* Page-local BG0 patterns, disjoint from console and keycaps.
 * Header diagrams expose all three physical positions, including
 * unsupported ones, without displacing full-width equipment names. */
#define GEAR_SLOT_EMPTY 221u
#define GEAR_SLOT_USED 222u
#define GEAR_SLOT_NA 223u
#define GEAR_RULE 224u
#define GEAR_GAUGE 225u
static const uint8_t gear_chrome[4u*16u]={
    0,0,0,0,126,126,66,66,66,66,66,66,126,126,0,0,
    0,0,0,0,126,126,126,126,126,126,126,126,126,126,0,0,
    0,0,0,0,0,0,36,36,24,24,36,36,0,0,0,0,
    0,0,0,0,0,0,0,255,0,0,0,0,0,0,0,0
};
static uint8_t gear_condition(uint16_t value,uint16_t maximum){
    uint8_t band=st_gauge_band(value,maximum);
    return band==ST_GAUGE_RED?ST_UI_DANGER:
        band==ST_GAUGE_YELLOW?ST_UI_CAUTION:
        band==ST_GAUGE_GREEN?ST_UI_GOOD:ST_UI_INFO;
}
static void gear_heading(uint8_t row,const char *label,const int8_t *items,uint8_t slots){
    uint8_t i,used=0u,icons[ST_SLOTS];
    for(i=0u;i<ST_SLOTS;i++){
        if(i>=slots)icons[i]=GEAR_SLOT_NA;
        else if(items[i]<0)icons[i]=GEAR_SLOT_EMPTY;
        else{icons[i]=GEAR_SLOT_USED;++used;}
    }
    gotoxy(0u,row);printf("%s",label);
    set_bkg_tiles(12u,row,ST_SLOTS,1u,icons);
    gotoxy(17u,row);printf("%u/%u",(unsigned)used,(unsigned)slots);
    st_ui_color_row(row,ST_UI_HEADING);
}
static void gear_unavailable(uint8_t row){
    fill_bkg_rect_attributes(0u,row,20u,1u,6u);
    VBK_REG=VBK_TILES;
}
void st_draw_installed_gear(const STGame *g) __banked{
    const STShipType *ship=&st_shiptypes[g->ship_type];
    static const char *const shield_short[]={"Energy","Reflective","Lightning"};
    uint8_t i;
    set_bkg_palette(0u,1u,dossier_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,unavailable_ink);
    VBK_REG=VBK_TILES;
    set_bkg_data(GEAR_SLOT_EMPTY,4u,gear_chrome);
    set_bkg_data(GEAR_GAUGE,9u,st_gauge_patterns);
    gotoxy(0,0);printf("INSTALLED EQUIPMENT");
    st_ui_color_row(0u,ST_UI_HEADING);
    /* The controller already drew the exact world on row 1. Only
     * append the hull name if there is at least one whole-cell gap. */
    {
        const char *hull=ship->name;
        uint8_t n=(uint8_t)strlen(hull),w=(uint8_t)strlen(st_system_names[g->current]);
        if(n+w>=20u && g->ship_type==ST_SHIP_GRASSHOPPER){hull="Grasshop.";n=9u;}
        if(n+w<20u){gotoxy(20u-n,1u);printf("%s",hull);}
    }
    fill_bkg_rect(0u,2u,20u,1u,GEAR_RULE);
    st_ui_color_row(2u,ST_UI_INFO);
    gear_heading(3u,"LASERS",g->weapon,ship->weapon_slots);
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,4u+i);printf("%u %s",(unsigned)(i+1u),
            i>=ship->weapon_slots?"(not available)":g->weapon[i]<0?"(empty)":st_weapons[(uint8_t)g->weapon[i]].name);
        if(i>=ship->weapon_slots)gear_unavailable(4u+i);
        else if(g->weapon[i]>=0)st_ui_color_row(4u+i,ST_UI_INFO);
    }
    gear_heading(7u,"SHIELDS",g->shield,ship->shield_slots);
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,8u+i);printf("%u ",(unsigned)(i+1u));
        if(i>=ship->shield_slots){printf("(not available)");gear_unavailable(8u+i);}
        else if(g->shield[i]<0)printf("(empty)");
        else{
            uint8_t item=(uint8_t)g->shield[i];
            printf("%s %u/%u",shield_short[item],(unsigned)g->shield_strength[i],(unsigned)st_shields[item].power);
            st_ui_color_row(8u+i,gear_condition(g->shield_strength[i],st_shields[item].power));
        }
    }
    gear_heading(11u,"GADGETS",g->gadget,ship->gadget_slots);
    for(i=0u;i<ST_SLOTS;i++){
        gotoxy(0,12u+i);printf("%u %s",(unsigned)(i+1u),
            i>=ship->gadget_slots?"(not available)":g->gadget[i]<0?"(empty)":st_gadgets[(uint8_t)g->gadget[i]].name);
        if(i>=ship->gadget_slots)gear_unavailable(12u+i);
        else if(g->gadget[i]>=0)st_ui_color_row(12u+i,ST_UI_INFO);
    }
    {
        uint16_t max=st_game_hull_max(g);
        gotoxy(0,15);printf("Hull %u/%u",(unsigned)g->hull,(unsigned)max);
        st_gauge_map(15u,15u,GEAR_GAUGE,g->hull,max);
        st_ui_color_row(15u,gear_condition(g->hull,max));
        max=st_game_fuel_tanks(g);
        gotoxy(0,16);printf("Fuel %u/%u",(unsigned)g->fuel,(unsigned)max);
        st_gauge_map(15u,16u,GEAR_GAUGE,g->fuel,max);
        st_ui_color_row(16u,gear_condition(g->fuel,max));
    }
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
}

/* A failed terminal checkpoint owns a neutral page, never an ending
 * panorama, score badge or award. The controller keeps the same pending
 * result until a retry commits it or the player confirms discarding it. */
static void result_warning_line(uint8_t row,const char *text){
    uint8_t line[20]={0};
    st_text_append(line,1u,text);
    set_bkg_tiles(0u,row,20u,1u,line);
}
void st_draw_unsaved_result(uint8_t discard,uint8_t has_checkpoint) __banked {
    const char *title=discard?"DISCARD RESULT?":"RESULT NOT SAVED";
    dossier_begin(1u);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_load_uppercase();
    st_ui_emphasize_text(2u,3u,title);
#else
    gotoxy(2u,3u);printf("%s",title);
#endif
    if(discard){
        st_ui_color_row(3u,ST_UI_DANGER);
        result_warning_line(5u,"This ending will");
        result_warning_line(6u,"be lost.");
        result_warning_line(8u,has_checkpoint?"Continue loads the":"No checkpoint");
        result_warning_line(9u,has_checkpoint?"last save.":"can be restored.");
        result_warning_line(11u,"Back keeps the");
        result_warning_line(12u,"ending for Retry.");
        result_warning_line(15u,"Discard to Title.");
    }else{
        result_warning_line(5u,"This ending is not");
        result_warning_line(6u,"saved.");
        result_warning_line(8u,"Retry saves this");
        result_warning_line(9u,"same ending.");
        result_warning_line(11u,has_checkpoint?"After leaving,":"No checkpoint");
        result_warning_line(12u,has_checkpoint?"Continue loads the":"can be restored.");
        if(has_checkpoint)result_warning_line(13u,"last save.");
        result_warning_line(15u,"Leave asks first.");
    }
    st_ui_color_row(15u,ST_UI_INFO);
    st_ui_action_footer(discard?ST_CTL_DISCARD:ST_CTL_RETRY,discard?ST_CTL_BACK:ST_CTL_LEAVE,7u);
}

/* Result rendering belongs with career statistics, not the controller bank. */
void st_draw_career_ending(const STGame *g) __banked {
    /* Score and balance share one ship appraisal. */
    int32_t worth=st_career_worth(g);
#ifdef ST_MOON_FINALE_PREVIEW
    if(g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought)st_moon_finale_summary();
    else
#endif
    st_draw_ending_art(g->game_over==ST_CAREER_CHARTERED?ST_ENDING_ART_MOON:
        g->game_over==ST_CAREER_RETIRED?ST_ENDING_ART_RETIRE:ST_ENDING_ART_DEFEAT);
    gotoxy(0,8);
    if(g->game_over==ST_CAREER_CHARTERED)printf("%s",g->campaign.moon_bought ? "MOON CLAIMED" : "SETTLEMENT FOUNDED");
    else st_console_heading(8u,g->game_over==ST_CAREER_RETIRED?ST_HEAD_COMPLETE:ST_HEAD_DESTROYED);
    /* Publish only the used spans. The console already cleared the rest. */
    uint8_t line[20],n;
    n=st_text_u16(line,st_text_append(line,0u,"Day "),g->days);
#ifdef ST_ACHIEVEMENT_REVIEW
    {
        uint8_t phase=st_ach_live_legacy_result();
        if(g->game_over==ST_CAREER_DEFEAT && !g->services.escape_pod &&
           phase!=ST_LEGACY_DONE && phase!=ST_LEGACY_EXPIRED)
            n=st_text_append(line,n,"  No pod");
        if(phase==ST_LEGACY_DONE || phase==ST_LEGACY_EXPIRED)
            n=st_text_append(line,n,phase==ST_LEGACY_DONE?"  Job done":"  Job lost");
    }
#endif
    set_bkg_tiles(0u,9u,n,1u,line);
    n=st_text_append(line,0u,"Score: ");
    set_bkg_tiles(0u,10u,n,1u,line);
    gotoxy(n,10u);
    st_draw_score_percent(st_career_points_for_worth(g,worth));
    n=st_text_append(line,0u,"Worth: ");
    if(worth<0)line[n++]='-'-' ';
    n=st_text_u32(line,n,worth<0?0UL-(uint32_t)worth:(uint32_t)worth);
    set_bkg_tiles(0u,11u,n,1u,line);
    n=st_text_append(line,0u,g->commander_name);
    if(n)set_bkg_tiles(0u,12u,n,1u,line);
    if(g->game_over==ST_CAREER_CHARTERED)
        n=st_text_u32(line,st_text_append(line,0u,"Credits: "),g->credits);
    else n=st_text_append(line,0u,st_system_names[g->current]);
    set_bkg_tiles(0u,13u,n,1u,line);
    n=st_text_append(line,st_text_append(line,0u,"Level: "),level_names[g->difficulty]);
    set_bkg_tiles(0u,14u,n,1u,line);
    st_console_result_rule();
#ifdef ST_ACHIEVEMENT_REVIEW
    if(g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought)
        n=st_text_append(line,0u,"Start: New Game+");
    else
#endif
        n=st_text_append(line,0u,"Start: New game");
    set_bkg_tiles(2u,16u,n,1u,line);
    st_ui_action_footer(ST_CTL_RANKINGS,ST_CTL_TITLE,5u);
}
