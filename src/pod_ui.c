/* Landing offer and rescue presentation. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 78
#include <gb/gb.h>
#include <gb/cgb.h>
#include "pod_ui.h"
#include "pod_tiles.h"
#include "recovery.h"
#include "achievement_live.h"
#include "cinematic.h"
#include "audio.h"
#include "ui_colors.h"
#include "ui_text_row.h"
#include "ui_controls.h"

#define POD_THRESHOLD 20000UL
#define SPACE RGB(1,3,8)
static const palette_color_t inks[]={
    SPACE,RGB(5,11,20),RGB(7,21,26),RGB(19,31,31),
    SPACE,RGB(7,10,16),RGB(16,22,27),RGB(31,31,28),
    SPACE,RGB(15,5,7),RGB(31,13,5),RGB(31,28,14),
    SPACE,RGB(1,10,18),RGB(1,25,29),RGB(22,31,31),
    RGB(3,9,16),0,0,RGB(31,31,31),
    SPACE,0,0,RGB(11,30,23),
    SPACE,0,0,RGB(31,24,10),
    SPACE,0,0,RGB(27,29,31)
};
enum { OFFER, REVIEW, INSTALLED, SNOOZED, MUTE, MUTED, EJECT };
static uint8_t panel,timer,still;

uint8_t st_pod_landing(uint8_t rescue) ST_MAIN_BANKED {
    uint8_t wait=st_main_game.career_extension[ST_POD_TIP_BYTE];
    if(!rescue && (wait==ST_POD_MUTED || (wait && wait<=ST_POD_SNOOZE) ||
       st_main_game.credits<POD_THRESHOLD || st_recovery_pod_status(&st_main_game)!=ST_TRADE_OK ||
       st_game_spendable(&st_main_game)<POD_THRESHOLD))return PAGE_HUB;
    still=st_cinematic_reduced_motion();
    if(rescue && still)return PAGE_HUB;
    panel=rescue?EJECT:OFFER;
    return PAGE_POD;
}
static void line(uint8_t y,const char *text,uint8_t ink){
    uint8_t row[20]={0};
    st_text_append(row,0u,text);
    fill_bkg_rect_attributes(0u,y,20u,1u,ink);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,y,20u,1u,row);
}
static void cash(uint32_t value){
    uint8_t row[20]={0};
    uint8_t end=st_text_append(row,1u,panel==REVIEW?"Left  ":"Cash  ");
    end=st_text_u32(row,end,value);
    st_text_append(row,end," cr");
    fill_bkg_rect_attributes(0u,11u,20u,1u,7u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,11u,20u,1u,row);
}
static void footer(const char *a,const char *b){
    uint8_t row[20]={0};
    row[1]=ST_CTL_A_TILE;
    st_text_append(row,3u,a);
    if(b){row[12]=ST_CTL_B_TILE;st_text_append(row,14u,b);}
    fill_bkg_rect_attributes(0u,16u,20u,1u,4u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,16u,20u,1u,row);
}
static void details(void){
    fill_bkg_rect(0u,9u,20u,9u,0u);
    fill_bkg_rect_attributes(0u,9u,20u,9u,0u);
    VBK_REG=VBK_TILES;
    switch(panel){
    case OFFER:
        line(10u," Survive one wreck.",5u);
        line(11u," Transfers to your",7u);
        line(12u," next ship.",7u);
        line(14u," SELECT  Mute alert",0u);
        footer("Review","Later");break;
    case REVIEW:
        line(10u," Install for 2000?",6u);
        cash(st_main_game.credits-ST_ESCAPE_POD_COST);
        line(13u," Rescue costs 500 cr",0u);
        line(14u," +3 days. Cargo lost",0u);
        footer("Install","Back");break;
    case INSTALLED:
        line(10u," POD INSTALLED",5u);
        cash(st_main_game.credits);
        line(13u," Auto rescue armed.",0u);
        line(14u," One use per pod.",0u);
        footer("Continue",0);break;
    case SNOOZED:
        line(10u," REMINDER PAUSED",6u);
        line(12u," Ask again after",7u);
        line(13u," 10 more flights.",7u);
        footer("Continue",0);break;
    case MUTE:
        line(10u," Mute pod reminders",6u);
        line(11u," for this career?",6u);
        line(13u," You can still buy",0u);
        line(14u," one at the Bank.",0u);
        footer("Mute","Back");break;
    default:
        line(10u," REMINDERS OFF",6u);
        line(12u," For this career",7u);
        line(13u," only.",7u);
        footer("Continue",0);
    }
}
void st_draw_pod(void) ST_MAIN_BANKED {
    timer=0u;
    st_ui_clear_screen();
    st_ui_colors_claim();
    set_bkg_palette(0u,8u,inks);
    if(panel==EJECT){
        line(0u,"     POD EJECTED",4u);
        line(17u," A/B Skip",0u);
        st_eject_begin();
        return;
    }
    st_ui_load_caps();
    line(0u," ESCAPE POD  2000 cr",4u);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,sizeof(pod_tiles)/16u,pod_tiles);
    set_bkg_tiles(0u,1u,20u,8u,pod_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,1u,20u,8u,pod_map);
    details();
}
static void animate(void){
    uint8_t i,j;
    const uint8_t *map=pod_map+((timer>>3u)&3u)*160u;
    for(i=0u;i<sizeof(pod_changes);++i){
        j=pod_changes[i];
        set_bkg_tile_xy(j%20u,1u+j/20u,map[j]);
    }
}
static uint8_t close_panel(void){
    uint8_t i;
    if(panel==EJECT){
        HIDE_SPRITES;
        for(i=0;i<40u;i++)hide_sprite(i);
    }
    /* Clear picture IDs before the hub can reinterpret them as text. */
    fill_bkg_rect(0u,0u,20u,18u,0u);
    st_main_page=PAGE_HUB;
    return ST_POD_DRAW;
}
uint8_t st_pod_poll(uint8_t hit) ST_MAIN_BANKED {
    ++timer;
    if(panel==EJECT){
        if((hit&(J_A|J_B)) || timer>=142u)return close_panel();
        st_eject_tick(timer);
        if(timer==88u){
            line(14u,"   CAPTAIN SAFE",5u);
            line(15u," Flea ready  +3 days",7u);
        }
        return ST_POD_IDLE;
    }
    if(!still && !(timer&7u))animate();
    if(panel==INSTALLED || panel==SNOOZED || panel==MUTED){
        if(hit==J_A || hit==J_B || timer>=120u)return close_panel();
        return ST_POD_IDLE;
    }
    if(panel==OFFER){
        if(hit==J_A)panel=REVIEW;
        else if(hit==J_SELECT)panel=MUTE;
        else if(hit==J_B){
            st_main_game.career_extension[ST_POD_TIP_BYTE]=ST_POD_SNOOZE;
            panel=SNOOZED;
            return ST_POD_SAVE;
        }else return ST_POD_IDLE;
    }else if(hit==J_B)panel=OFFER;
    else if(hit==J_A){
        if(panel==MUTE){
            st_main_game.career_extension[ST_POD_TIP_BYTE]=ST_POD_MUTED;
            panel=MUTED;
        }else{
            uint8_t ok=st_ach_live_pod(&st_main_game)==ST_TRADE_OK;
            st_audio_result(ST_AUDIO_POD,ok);
            if(!ok)return close_panel();
            panel=INSTALLED;
        }
        return ST_POD_SAVE;
    }else return ST_POD_IDLE;
    st_audio_play(hit==J_B?ST_AUDIO_CANCEL:ST_AUDIO_CONFIRM);
    details();
    return ST_POD_IDLE;
}
