/* Native dispatch page, reached from the paid newspaper and quest log. */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 90
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "achievement_live.h"
#include "achievement_legacy.h"
#include "career.h"
#include "ui_colors.h"
#include "ui_font.h"
static const palette_color_t ink[]={RGB(1,4,9),RGB(5,14,21),RGB(13,23,29),RGB(29,31,30)};
/* Direct bounded rows avoid console wrapping at column 20. */
static void line(uint8_t row,const char *s){
    uint8_t i,tiles[20]={0};
    for(i=0u;i<20u && s[i];i++)tiles[i]=(uint8_t)(s[i]-' ');
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);
}
static void heading(uint8_t row,const char *s){
    line(row,s);st_ui_color_row(row,ST_UI_HEADING);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_heading_caps(0u,row,(uint8_t)strlen(s),ST_UI_HEADING);
#endif
}
void st_ach_draw_legacy(const STGame *g) ST_ACH_BANKED {
    uint8_t paid=st_ach_live_legacy_paid();
    STLegacyAssignment q;char title[21];uint8_t phase=st_ach_live_legacy_view(g,&q);
    st_ui_colors_clear(0u);st_ui_clear_screen();set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    heading(0u,"LEGACY DISPATCH");
    if(!phase){line(5u,"No dispatch here.");line(17u,"B: BACK");return;}
    line(2u,q.ending==ST_CAREER_DEFEAT?"REMEMBERING":"HONORING");
    line(3u,q.name);st_ui_color_row(3u,ST_UI_CAUTION);
    st_ach_ui_fact_title(q.fact,title);line(4u,title);
    line(6u,"Survey office seeks");line(7u,"a follow-up report.");
    line(9u,"Survey destination:");line(10u,st_system_names[q.target]);st_ui_color_row(10u,ST_UI_INFO);
    line(11u,"Return report to:");line(12u,st_system_names[q.origin]);st_ui_color_row(12u,ST_UI_INFO);
    if(phase==ST_LEGACY_OFFER || phase==ST_LEGACY_ACCEPTED){
        if(g->current==q.origin && st_travel_distance(&g->galaxy.systems[q.origin],
                &g->galaxy.systems[q.target])>g->fuel/2u){
            line(13u,"Refuel for return");st_ui_color_row(13u,ST_UI_CAUTION);
        }
        if(phase==ST_LEGACY_OFFER){
            line(14u,paid?"Reward: 600 cr":"Classic: no payout");
            line(16u,g->current==q.origin?"A: ACCEPT SURVEY":"Return to accept");
        }else{
            line(14u,"SURVEY IN PROGRESS");line(16u,"Visit destination");
        }
    }else if(phase==ST_LEGACY_REPORT){
        line(14u,"REPORT READY");st_ui_color_row(14u,ST_UI_GOOD);
        if(g->current==q.origin)line(16u,paid?"A: CLAIM 600 CR":"A: FILE REPORT");
        else line(16u,"Return to origin");
    }else{
        line(14u,"ASSIGNMENT COMPLETE");line(16u,paid?"Reward received":"Report filed");
        st_ui_color_row(14u,ST_UI_GOOD);
    }
    line(17u,"B: BACK");
}
#endif
