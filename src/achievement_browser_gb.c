/* Actual game menu adapter; input is private to the modal browser and
 * the caller redraws its original page on return. GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 84
#include <gb/gb.h>
#include "achievement_live.h"
#include "achievement_ui_gb.h"
#include "ui_input.h"
#include "audio.h"
#include "cinematic.h"
void st_ach_live_browse(const STGame *g) ST_ACH_BANKED {
    STAchUI ui;STAchView view;STUIInput input={0};
    st_cinematic_clear();
    st_audio_play(ST_AUDIO_CONFIRM);
    st_ach_live_view(&view,g);st_ach_ui_open(&ui);
    st_ach_gb_begin(&ui,&view);input.last_keys=joypad();
    for(;;){
        uint8_t hit,result;
        wait_vbl_done();st_audio_tick();
        hit=st_ui_input(&input,joypad(),J_UP|J_DOWN|J_LEFT|J_RIGHT);
        if(!hit)continue;
        result=st_ach_ui_key(&ui,&view,hit);
        if(result==ST_ACH_UI_EXIT){st_audio_play(ST_AUDIO_CANCEL);return;}
        if(result==ST_ACH_UI_REDRAW){
            st_audio_play(hit&J_B?ST_AUDIO_CANCEL:hit&(J_A|J_SELECT)?ST_AUDIO_CONFIRM:ST_AUDIO_MOVE);
            st_ach_gb_draw(&ui,&view);
        }
    }
}
#endif
