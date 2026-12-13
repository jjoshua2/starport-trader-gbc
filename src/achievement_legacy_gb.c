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
#include "ui_controls.h"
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
static void contract(const STGame *g,const STLegacyAssignment *q){
    uint8_t courier=st_legacy_delivery(q),action=ST_CTL_NONE;
    uint8_t home=g->current==q->origin,phase=q->phase;
    char clock[]="Jumps left: 3";
    if(phase==ST_LEGACY_DONE || phase==ST_LEGACY_EXPIRED){
        line(7u,phase==ST_LEGACY_DONE?"Last job finished!":"Deadline missed");
        st_ui_color_row(7u,phase==ST_LEGACY_DONE?ST_UI_GOOD:ST_UI_DANGER);
        line(9u,courier?"Manifest delivery":"Route survey");
        line(10u,st_system_names[q->target]);
        line(13u,phase==ST_LEGACY_DONE?"Reward received":"No payment due");
    }else{
        line(6u,courier?"Deliver manifest to":"Survey route to");
        line(7u,st_system_names[q->target]);st_ui_color_row(7u,ST_UI_INFO);
        line(9u,courier?"Return receipt to":"File report at");
        line(10u,st_system_names[q->origin]);st_ui_color_row(10u,ST_UI_INFO);
        clock[12]=(char)('0'+ST_LEGACY_JUMPS-q->jumps);
        line(12u,phase==ST_LEGACY_OFFER?"Limit: 3 jumps":clock);
        st_ui_color_row(12u,q->jumps>=2u?ST_UI_CAUTION:ST_UI_INFO);
        line(13u,"Reward: 600 cr");
        if(phase==ST_LEGACY_OFFER){
            uint8_t distance=st_travel_distance(&g->galaxy.systems[q->origin],&g->galaxy.systems[q->target]);
            if(!home)line(15u,"Return to accept");
            else if(st_ach_live_legacy_blocked(g))line(15u,"Finish quest first");
            else if(distance>g->fuel)line(15u,"Refuel to accept");
            else{
                action=ST_CTL_ACCEPT;
                line(15u,distance>g->fuel/2u?"Refuel for return":"Optional contract");
            }
        }else if(phase==ST_LEGACY_ACCEPTED){
            if(courier && g->current==q->target){line(15u,"Hand over manifest");action=ST_CTL_CONFIRM;}
            else line(15u,courier?"Awaiting delivery":"Survey in progress");
        }else if(home){
            line(15u,"File for payment");action=ST_CTL_CONFIRM;
        }else line(15u,courier?"Receipt ready":"Report ready");
    }
    st_ui_action_footer(action,ST_CTL_BACK,7u);
}
void st_ach_draw_legacy(const STGame *g) ST_ACH_BANKED {
    uint8_t paid=st_ach_live_legacy_paid(),action=ST_CTL_NONE;
    STLegacyAssignment q;char title[21];uint8_t phase=st_ach_live_legacy_view(g,&q);
    st_ui_colors_clear(0u);st_ui_clear_screen();set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    heading(0u,"LEGACY DISPATCH");
    if(!phase){line(5u,"No dispatch here.");st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,7u);return;}
    line(2u,q.ending==ST_CAREER_DEFEAT?"REMEMBERING":"HONORING");
    line(3u,q.name);st_ui_color_row(3u,ST_UI_CAUTION);
    st_ach_ui_fact_title(q.fact,title);line(4u,title);
    if(paid){contract(g,&q);return;}
    line(6u,"Survey office seeks");line(7u,"a follow-up report.");
    line(9u,"Survey destination:");line(10u,st_system_names[q.target]);st_ui_color_row(10u,ST_UI_INFO);
    line(11u,"Return report to:");line(12u,st_system_names[q.origin]);st_ui_color_row(12u,ST_UI_INFO);
    if(phase==ST_LEGACY_OFFER || phase==ST_LEGACY_ACCEPTED){
        if(g->current==q.origin && st_travel_distance(&g->galaxy.systems[q.origin],
                &g->galaxy.systems[q.target])>g->fuel/2u){
            line(13u,"Refuel for return");st_ui_color_row(13u,ST_UI_CAUTION);
        }
        if(phase==ST_LEGACY_OFFER){
            line(14u,"Classic: no payout");
            if(g->current==q.origin){line(16u,"Accept survey");action=ST_CTL_ACCEPT;}
            else line(16u,"Return to accept");
        }else{
            line(14u,"SURVEY IN PROGRESS");line(16u,"Visit destination");
        }
    }else if(phase==ST_LEGACY_REPORT){
        line(14u,"REPORT READY");st_ui_color_row(14u,ST_UI_GOOD);
        if(g->current==q.origin){line(16u,"File report");action=ST_CTL_CONFIRM;}
        else line(16u,"Return to origin");
    }else{
        line(14u,"ASSIGNMENT COMPLETE");line(16u,"Report filed");
        st_ui_color_row(14u,ST_UI_GOOD);
    }
    st_ui_action_footer(action,ST_CTL_BACK,7u);
}
#endif
