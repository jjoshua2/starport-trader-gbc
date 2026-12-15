/* Read-only level guide and preflight rules. GPL-2.0-or-later. */
#pragma bank 93
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "career_ui.h"
#include "main_screen.h"
#include "frontier_ui.h"
#include "achievement_live.h"
#include "scenario_rules.h"
#include "ui_colors.h"

void st_brief_classic(uint8_t id) __banked;
void st_brief_challenge(uint8_t id) __banked;

/* The order within each group matches scripts/build_briefings.py.
 * Six text rows fit below the illustration, with one cell of inset. */
typedef struct {
    const char *title;
    const char *line[6];
} Brief;

static const Brief guide[]={
    {"BEGINNER",{"Flee safely every","time. A hit costs","at most 25% of","your full hull.","","Skills get +1."}},
    {"EASY",{"Fleeing can fail.","One hit can take","up to a third of","your full hull.","","Skills get +1."}},
    {"NORMAL",{"Level adds no","bonus or lottery.","One hit can take","half your hull.","","Escape is harder."}},
    {"HARD",{"A single hit can","destroy your ship.","Crews are tougher.","","Fewer robots and","Alien Crystals."}},
    {"IMPOSSIBLE",{"Foes fill all gear","and crew slots.","Escapes are tough.","","Skills drop by 1","to a minimum of 1."}},
    {"WARZONE",{"Pirate hot spots","draw more raiders.","","They fly tougher","ships and carry","better gear."}},
    {"TRADE EMBARGO",{"West ports sell no","robots. East ports","sell no machines.","","You can still sell","both goods there."}},
    {"POLICE STATE",{"Fewer pirates.","More patrols where","police operate.","","Expect more cargo","inspections."}},
    {"WORMHOLE NETWORK",{"All six wormholes","work both ways.","","The usual toll and","encounters remain.",""}},
    {"IMPOSSIBLE+",{"Tougher police.","Stronger pirates,","more in hot spots.","West ports sell no","robots. East ports","sell no machines."}}
};

static const char *const ranks[]={"BEGINNER / NG+ RANKS","EASY / NG+ RANKS","NORMAL / NG+ RANKS",
                                  "HARD / NG+ RANKS","IMPOSSIBLE NG+ RANKS"};
static const char *const refill[]={"Restock in 3 trips","Restock in 4 trips","Restock in 5 trips",
                                   "Restock in 6 trips","Restock in 7 trips"};
static const uint8_t rail[]={0,0,0,0,255,0,0,0,0,0,0,0,0,0,0,0,
                            0,0,0,0,255,60,24,60,0,24,0,0,0,0,0,0};

/* All labels use the ordinary body glyphs in VRAM bank 0. */
static void label(uint8_t y,const char *s,uint8_t center,uint8_t ink){
    uint8_t row[20]={0},x=center?(20u-strlen(s))/2u:1u;
    while(*s && x<20u)row[x++]=(uint8_t)(*s++-' ');
    set_bkg_tiles(0u,y,20u,1u,row);
    fill_bkg_rect_attributes(0u,y,20u,1u,ink);
    VBK_REG=VBK_TILES;
}

void st_draw_challenge_brief(void) __banked {
    uint8_t classic=st_main_page==PAGE_LEVEL_GUIDE;
    uint8_t choice=st_main_setup_choice,rule=st_main_setup_scenario;
    uint8_t level=classic?st_main_guide_level:st_ach_setup_level(choice,st_main_setup_difficulty);
    uint8_t id,i;
    const char *tag;
    const Brief *card;
    if(classic){
        id=level;
        st_brief_classic(level);
        tag=level>st_main_setup_max_difficulty?"WIN A MOON TO UNLOCK":st_desk.plus?"NG+ BASE DIFFICULTY":"CLASSIC";
    }else{
        id=choice==ST_SETUP_IMP_PLUS?9u:rule==ST_RULE_WARZONE?5u:
            rule==ST_RULE_EMBARGO?6u:rule==ST_RULE_POLICE?7u:8u;
        st_brief_challenge(id-5u);
        /* A preview must never claim the discovery before career creation. */
        if(choice==ST_SETUP_HARD_PLUS)
            tag=(st_main_setup_choices&(rule<<3))?"HARD+ / REPLAY":"HARD+ / NEW SCENARIO";
        else tag="CHALLENGE BRIEF";
    }
    card=&guide[id];
    st_ui_colors_claim();
    label(0u,card->title,1u,2u);
    label(7u,tag,1u,3u);
    /* The panorama owns 0..119 in VRAM bank 1. Keep its divider there too. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(120u,2u,rail);
    VBK_REG=VBK_TILES;
    for(i=8u;i<=16u;i+=8u){
        fill_bkg_rect(0u,i,20u,1u,120u);
        fill_bkg_rect(9u,i,2u,1u,121u);
        fill_bkg_rect_attributes(0u,i,20u,1u,10u);
        VBK_REG=VBK_TILES;
    }
    for(i=0u;i<6u;i++)label(9u+i,card->line[i],0u,0u);
    label(15u,classic?refill[level]:ranks[level],1u,2u);
    st_draw_setup_action_footer(classic?ST_SETUP_FOOTER_GUIDE:ST_SETUP_FOOTER_UNUSED);
}
