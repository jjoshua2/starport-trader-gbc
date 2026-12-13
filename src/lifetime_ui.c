/* Selected-player lifetime record. GPL-2.0-or-later */
#pragma bank 31
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "career_ui.h"
#include "lifetime.h"
#include "sram_gb.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "ui_text_row.h"
#include "console_art.h"

static const palette_color_t paper[]={RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)};
static void total(uint8_t y,const char *label,uint32_t n,uint8_t negative){
    uint8_t row[20]={0},digits[20],len,i;
    st_text_append(row,0u,label);
    len=st_text_u32(digits,0u,n);
    if(negative)row[18u-len]='-'-' ';
    for(i=0u;i<len;i++)row[19u-len+i]=digits[i];
    set_bkg_tiles(0u,y,20u,1u,row);
    if(negative)st_ui_color_row(y,ST_UI_DANGER);
}
void st_draw_lifetime(const STGame *g) __banked {
    static const char *const levels[]={"Beginner","Easy","Normal","Hard","Impossible"};
    STProfileProgress progress;
    uint32_t profit=st_lifetime_read(g,ST_MARGIN);
    uint8_t i,negative=(profit>>31)!=0u;
    uint8_t ok=st_sram_load_progress(&progress);
    set_bkg_palette(0u,1u,paper);
    st_ui_colors_begin(1u);
    gotoxy(0,0);printf("LIFETIME     SLOT %u",(unsigned)(st_sram_selected_slot()+1u));
    st_ui_color_row(0u,ST_UI_HEADING);
    st_console_rule(1u,ST_UI_INFO);
    total(2u,"Voyages: ",st_lifetime_read(g,ST_VOYAGES),0u);
    total(3u,"Ships bought: ",st_lifetime_read(g,ST_SHIPS_BOUGHT),0u);
    total(4u,"Profit: ",negative?0UL-profit:profit,negative);
    gotoxy(0,5);printf("Sales less cost (cr)");
    st_ui_color_row(5u,ST_UI_INFO);
    st_console_rule(6u,ST_UI_INFO);
    gotoxy(0,7);printf("MOON VICTORIES");
    st_ui_color_row(7u,ST_UI_HEADING);
    if(ok){
        for(i=0u;i<ST_DIFFICULTIES;i++){
            uint8_t wins=progress.wins_by_level[i];
            total(8u+i,levels[i],wins,0u);
            if(wins==255u)set_bkg_tile_xy(19u,8u+i,'+'-' ');
            if(wins)st_ui_color_row(8u+i,ST_UI_GOOD);
        }
        st_console_rule(13u,ST_UI_INFO);
        total(14u,"All wins: ",progress.moon_victories,0u);
        total(15u,"Careers: ",progress.completed,0u);
    }else{gotoxy(0,9);printf("No saved results");}
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
}
