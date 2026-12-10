/* Nonmodal full-terminal unlock banner. Only the three status rows and
 * palette 5 are borrowed; the scenery, menu signs and controls stay live.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 72
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "achievement_live.h"
#include "achievement_skin.h"
#include "hub_landscape.h"
#include "service_ui.h"
#include "cinematic.h"
#include "audio.h"
static STAchNotice notice;
static STAchView view;
static uint8_t reduced;
static STAchToast sounded;
/* Bank-0 96 and 122 are outside the terminal's ASCII, emphasis (128..180)
 * and gauge (204..213) ranges. Bank-1 scene data is never touched. */
static const palette_color_t gold[]={RGB(9,6,2),RGB(18,12,4),RGB(26,20,7),RGB(31,29,17)};
static void show(void){
    uint8_t row,tiles[20],attrs[20],pattern[16];
    VBK_REG=VBK_TILES;
    st_ach_skin_tile(ACH_TROPHY,0u,pattern);set_bkg_data(ACH_TROPHY,1u,pattern);
    st_ach_skin_tile(ACH_NEW,0u,pattern);set_bkg_data(ACH_NEW,1u,pattern);
    set_bkg_palette(5u,1u,gold);
    memset(attrs,5u,sizeof(attrs));
    for(row=0u;row<3u;row++){
        uint8_t source=row==2u && notice.toast.count==1u?3u:row;
        st_ach_skin_toast(&notice.toast,&view,source,tiles,attrs);
        /* Skin supplies its own palette role; use the one borrowed role. */
        memset(attrs,5u,sizeof(attrs));
#ifndef ST_UI_FONT_PREVIEW
        /* A diagnostic build without emphasis still has the ASCII font. */
        {uint8_t i,t;for(i=0u;i<20u;i++){t=tiles[i];if(t>=128u && t<154u)tiles[i]=t-128u+'A'-' ';else if(t>=154u && t<180u)tiles[i]=t-154u+'a'-' ';else if(t==180u)tiles[i]=':'-' ';}}
#endif
        if(!row)tiles[19]=ACH_NEW;
        VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);
        VBK_REG=VBK_ATTRIBUTES;set_bkg_tiles(0u,row,20u,1u,attrs);VBK_REG=VBK_TILES;
    }
}
uint8_t st_ach_live_notice_gb(const STGame *g,uint8_t safe) ST_ACH_BANKED {
    uint8_t result;
    safe=(uint8_t)(safe && g->hull && !g->game_over && !g->encounter.active &&
        !g->encounter.arrival_pending && g->current<ST_SYSTEMS && ST_HUB_FULL_SCENE(g->galaxy.systems[g->current].market.tech));
    result=st_ach_live_notice_step(&notice,&view,safe);
    if(result==ST_ACH_NOTICE_SHOW){
        reduced=st_cinematic_reduced_motion();show();
        /* Interrupted copies of the same batch need not replay the cue. */
        if(sounded.count!=notice.toast.count || sounded.slot!=notice.toast.slot ||
           memcmp(sounded.ids,notice.toast.ids,notice.toast.count)!=0){
            st_audio_play(ST_AUDIO_ACHIEVEMENT);sounded=notice.toast;
        }
    }else if(result==ST_ACH_NOTICE_RESTORE || result==ST_ACH_NOTICE_ACK){
        /* Caller is still on the landed hub and has not dispatched input. */
        st_restore_hub_header(g);
        if(result==ST_ACH_NOTICE_ACK)sounded.count=0u;
    }else if(notice.toast.count && !reduced){
        /* A single quiet twinkle; no palette flashing or full-page redraw. */
        if(notice.toast.frames==30u || notice.toast.frames==90u)set_bkg_tile_xy(19u,0u,0u);
        else if(notice.toast.frames==60u || notice.toast.frames==120u)set_bkg_tile_xy(19u,0u,ACH_NEW);
    }
    return result==ST_ACH_NOTICE_ACK;
}
#endif
