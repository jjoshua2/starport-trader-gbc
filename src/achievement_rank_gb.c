/* Separate NG+ ranking page for the selected family profile. GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 76
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "achievement_live.h"
#include "sram_gb.h"
#include "career_ui.h"
#include "career.h"
#include "ui_colors.h"
#include "ui_controls.h"
static const palette_color_t ink[]={RGB(1,4,9),RGB(5,14,21),RGB(13,23,29),RGB(29,31,30)};
static void line(uint8_t row,const char *text){uint8_t tiles[20]={0},i;for(i=0u;i<20u && text[i];i++)tiles[i]=(uint8_t)(text[i]-' ');VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);}
void st_ach_draw_ng_rankings(void) ST_ACH_BANKED {
    static const char *const results[]={"SHIP LOST","RETIRED","MOON VICTORY"};
    static const char *const levels[]={"Beginner","Easy","Normal","Hard","Impossible"};
    static const char *const modifiers[]={"","Warzone","Embargo","","Police","","","","Network"};
    STNGScores scores;uint8_t i,row;
    (void)st_sram_load_ng_scores(&scores);
    st_ui_colors_clear(0u);st_ui_clear_screen();set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    line(0u,"NG+ RANKINGS");st_ui_color_row(0u,ST_UI_HEADING);line(1u,"Selected player");
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
        const STNGScore *e=&scores.entries[i];row=(uint8_t)(2u+5u*i);
        gotoxy(0u,row);printf("%u. %s",(unsigned)(i+1u),e->score.name[0]?results[e->score.ending]:"EMPTY");
        if(!e->score.name[0])continue;
        st_ui_color_row(row,e->score.ending==ST_SCORE_MOON?ST_UI_CAUTION:ST_UI_INFO);
        line(row+1u,e->score.name);
        gotoxy(0u,row+2u);printf("Score: ");st_draw_score_percent(st_career_entry_points(&e->score));
        gotoxy(0u,row+3u);printf("%s / %u pts",e->mode==2u?"Hard+":e->mode==3u?"Impossible+":levels[e->score.difficulty],(unsigned)e->budget);
        gotoxy(0u,row+4u);
        if(e->scenario && e->scenario<=8u)printf("%s / Day %u",modifiers[e->scenario],(unsigned)e->score.days);
        else printf("Day %u",(unsigned)e->score.days);
    }
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
}
#endif
