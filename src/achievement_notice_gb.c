/* Nonmodal unlock banner for the landed terminal and career results.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 87
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "achievement_live.h"
#include "career.h"
#include "ending_art.h"
#ifdef ST_MOON_FINALE_PREVIEW
#include "moon_finale.h"
#endif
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
/* Result art lives in VRAM bank 1. Keep the action footer's B cap (96)
 * and its palette (5) intact. Use the result text ink and spare BG0 tiles. */
#define RESULT_TROPHY 123u
/* Read the original map from its ROM bank. Live VRAM reads during
 * scanout can return invalid cells, especially at double speed. */
static void restore_result(const STGame *g){
    if(g->game_over==ST_CAREER_RETIRED)st_homecoming_header();
    else if(g->game_over==ST_CAREER_DEFEAT)st_fallout_header();
#ifdef ST_MOON_FINALE_PREVIEW
    else if(g->campaign.moon_bought)st_moon_summary_header();
#endif
    else st_charter_header();
}
static void show(uint8_t ending){
    uint8_t trophy=ending?RESULT_TROPHY:ACH_TROPHY;
    uint8_t palette=ending?0u:5u;
    uint8_t row,tiles[20],attrs[20],pattern[16];
    VBK_REG=VBK_TILES;
    st_ach_skin_tile(ACH_TROPHY,0u,pattern);set_bkg_data(trophy,1u,pattern);
    st_ach_skin_tile(ACH_NEW,0u,pattern);set_bkg_data(ACH_NEW,1u,pattern);
    if(!ending)set_bkg_palette(5u,1u,gold);
    for(row=0u;row<3u;row++){
        uint8_t source=row==2u && notice.toast.count==1u?3u:row;
        st_ach_skin_toast(&notice.toast,&view,source,tiles,attrs);
        memset(attrs,palette,sizeof(attrs));
        if(!row){
            /* The summary does not guarantee a resident emphasis font. */
#ifdef ST_UI_FONT_PREVIEW
            if(ending)
#endif
            {
                uint8_t i;
                for(i=0u;i<20u;i++)
                    if(tiles[i]>=128u && tiles[i]<154u)tiles[i]=tiles[i]-128u+'A'-' ';
            }
            tiles[0]=trophy;
            tiles[19]=ACH_NEW;
        }
        VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);
        VBK_REG=VBK_ATTRIBUTES;set_bkg_tiles(0u,row,20u,1u,attrs);VBK_REG=VBK_TILES;
    }
}
static uint8_t tick(const STGame *g,uint8_t safe,uint8_t ending){
    uint8_t result;
    result=st_ach_live_notice_step(&notice,&view,safe);
    if(result==ST_ACH_NOTICE_SHOW){
        reduced=st_cinematic_reduced_motion();
        show(ending);
        /* Interrupted copies of the same batch need not replay the cue. */
        if(sounded.count!=notice.toast.count || sounded.slot!=notice.toast.slot ||
           memcmp(sounded.ids,notice.toast.ids,notice.toast.count)!=0){
            st_audio_play(ST_AUDIO_ACHIEVEMENT);sounded=notice.toast;
        }
    }else if(result==ST_ACH_NOTICE_RESTORE || result==ST_ACH_NOTICE_ACK){
        if(ending)restore_result(g);
        else st_restore_hub_header(g);
        if(result==ST_ACH_NOTICE_ACK)sounded.count=0u;
    }else if(notice.toast.count && !reduced){
        /* A single quiet twinkle; no palette flashing or full-page redraw. */
        if(notice.toast.frames==30u || notice.toast.frames==90u)set_bkg_tile_xy(19u,0u,0u);
        else if(notice.toast.frames==60u || notice.toast.frames==120u)set_bkg_tile_xy(19u,0u,ACH_NEW);
    }
    return result==ST_ACH_NOTICE_ACK;
}
uint8_t st_ach_live_notice_gb(const STGame *g,uint8_t safe) ST_ACH_BANKED {
    safe=(uint8_t)(safe && g->hull && !g->game_over && !g->encounter.active &&
        !g->encounter.arrival_pending && g->current<ST_SYSTEMS && ST_HUB_FULL_SCENE(g->galaxy.systems[g->current].market.tech));
    return tick(g,safe,0u);
}
void st_ach_result_notice_gb(const STGame *g,uint8_t keys) ST_ACH_BANKED {
    static uint8_t dirty;
    if(tick(g,!keys,1u))dirty=1u;
    /* Batch completed notices into one CRC transaction on exit. No writes
     * while viewing. An interrupted batch stays new, even after a reboot.
     * A null score table preserves the player's own stored rankings. */
    if(dirty && (keys&(J_A|J_B|J_START))){
        st_ach_live_save(g,0);
        dirty=0u;
    }
}
#endif
