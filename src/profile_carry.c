/* Read only the selected player's last valid checkpoint. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 31
#endif
#include <gb/gb.h>
#include <string.h>
#include "main_screen.h"
#include "sram_gb.h"
#include "profile_carry.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif

void st_profile_capture(STProfileCarry *p) ST_GAME_BANKED {
    uint8_t restored;
    memset(p,0,sizeof(*p));
    p->preferences=ST_PREF_DEFAULT;
    if(!st_main_saved_game_status)return;
#ifdef ST_ACHIEVEMENT_REVIEW
    restored=st_ach_live_load(&st_main_game);
#else
    restored=st_sram_load(&st_main_game);
#endif
    if(!restored)return;
    if(restored==ST_RESTORE_RECOVERED)st_sram_load_scores(&st_main_scores);
#ifdef ST_ACHIEVEMENT_REVIEW
    p->frontier=st_main_game.frontier.record;
#endif
    p->preferences=st_main_game.preferences;
    p->leave_empty=st_main_game.leave_empty;
    p->combat_options=st_main_game.combat_options;
    p->service_tips=st_main_game.career_extension[ST_SERVICE_TIP_BYTE];
    memcpy(p->lifetime,st_main_game.lifetime,sizeof(p->lifetime));
}
void st_profile_apply(const STProfileCarry *p) ST_GAME_BANKED {
#ifdef ST_ACHIEVEMENT_REVIEW
    st_main_game.frontier.record=p->frontier;
#endif
    st_main_game.preferences=p->preferences;
    st_main_game.leave_empty=p->leave_empty;
    st_main_game.combat_options=p->combat_options;
    st_main_game.career_extension[ST_SERVICE_TIP_BYTE]=p->service_tips;
    memcpy(st_main_game.lifetime,p->lifetime,sizeof(p->lifetime));
}
