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
#include "ui_font.h"
#include "console_art.h"
#include <string.h>
static const palette_color_t ink[]={RGB(1,4,9),RGB(5,10,16),RGB(13,22,26),RGB(31,30,25)};
static void line(uint8_t row,const char *text){uint8_t tiles[20]={0},i;for(i=0u;i<20u && text[i];i++)tiles[i]=(uint8_t)(text[i]-' ');VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);}
void st_ach_draw_ng_rankings(void) ST_ACH_BANKED {
    static const char *const results[]={"SHIP LOST","RETIRED","MOON VICTORY"};
    static const char *const levels[]={"Beginner","Easy","Normal","Hard","Impossible"};
    static const char *const modifiers[]={"","Warzone","Embargo","","Police","","","","Network"};
    /* Same outcome bands as Classic: neutral retirement, gold Moon,
     * red loss. Names and exact data remain thin, never cursor-weighted. */
    static const palette_color_t retired[4]={RGB(3,9,15),RGB(7,13,19),RGB(14,23,27),RGB(23,31,31)};
    static const palette_color_t victory[4]={RGB(10,7,9),RGB(15,9,4),RGB(24,17,5),RGB(31,27,13)};
    static const palette_color_t lost[4]={RGB(9,4,9),RGB(16,6,8),RGB(25,12,13),RGB(31,21,21)};
    STNGScores scores;uint8_t i,row;char context[21];
    (void)st_sram_load_ng_scores(&scores);
    st_ui_colors_clear(0u);st_ui_clear_screen();set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    set_bkg_palette(ST_UI_INFO,1u,retired);set_bkg_palette(ST_UI_CAUTION,1u,victory);set_bkg_palette(ST_UI_DANGER,1u,lost);
    line(0u,"    NG+ RANKINGS");st_ui_color_row(0u,ST_UI_HEADING);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_load_uppercase();st_ui_emphasize_text(4u,0u,"NG+ RANKINGS");
#endif
    sprintf(context,"  Selected player %u",(unsigned)(st_sram_selected_slot()+1u));line(1u,context);
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
        const STNGScore *e=&scores.entries[i];row=(uint8_t)(2u+5u*i);
        gotoxy(1u,row);printf("%u. %s",(unsigned)(i+1u),e->score.name[0]?results[e->score.ending]:"EMPTY");
        st_ui_color_row(row,e->score.ending==ST_SCORE_MOON?ST_UI_CAUTION:
            e->score.name[0] && e->score.ending==ST_SCORE_KILLED?ST_UI_DANGER:ST_UI_INFO);
        if(!e->score.name[0]){st_console_rule(row+2u,0u);continue;}
        gotoxy((20u-(uint8_t)strlen(e->score.name))/2u,row+1u);printf("%s",e->score.name);
        gotoxy(1u,row+2u);printf("Score: ");st_draw_score_percent(st_career_entry_points(&e->score));
        gotoxy(0u,row+3u);printf("%s / %u pts",e->mode==2u?"Hard+":e->mode==3u?"Impossible+":levels[e->score.difficulty],(unsigned)e->budget);
        gotoxy(0u,row+4u);
        if(e->scenario && e->scenario<=8u)printf("%s / Day %u",modifiers[e->scenario],(unsigned)e->score.days);
        else printf("Day %u",(unsigned)e->score.days);
    }
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);
}
#endif
