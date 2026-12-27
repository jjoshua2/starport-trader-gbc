/* Quest Log controls and its temporary Navigator visit.
 * Space Trader 1.2.2 Copyright (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 31
#endif
#include <gb/gb.h>
#include "main_screen.h"
#include "campaign_ui.h"
#include "map_projection.h"
#include "galaxy_render.h"
#include "local_chart_prepare.h"
#include "audio.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "ui_text_row.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif

static void discovery_line(uint8_t x,uint8_t y,const char *text){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_append(row,x,text);
    set_bkg_tiles(0u,y,ST_TEXT_COLUMNS,1u,row);
}
/* The packed card/art bank is full. Keep this new contextual guidance
 * beside its controls, using the log's established font/palette ownership. */
void st_draw_quest_discovery(const STGame *g,uint8_t tracking) ST_GAME_BANKED {
#ifndef ST_ACHIEVEMENT_REVIEW
    (void)g;
#endif
    discovery_line(3u,7u,"No open quests");
    discovery_line(1u,9u,"Check port reports");
    discovery_line(1u,10u,"and read the news.");
    discovery_line(0u,12u,"Explore new worlds.");
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_ach_live_legacy_available(g,0u))
        discovery_line(0u,16u,tracking?"L:Legacy SEL: Track":"Left: Legacy");
    else
#endif
    if(tracking)discovery_line(0u,16u,"Select: Track");
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,6u);
}

/* Keep this infrequent controller branch outside the fixed bank. Cursor
 * movement and tracking still use the log's small resident updates. */
void st_main_quest_key(uint8_t key) ST_MAIN_BANKED {
    uint8_t previous=st_main_quest_cursor;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(key==J_LEFT && st_ach_live_legacy_available(&st_main_game,0u)){
        st_main_legacy_return=PAGE_QUEST_LOG;st_main_page=PAGE_LEGACY;
        st_main_draw();return;
    }
#endif
    if(key & J_B)st_main_page=st_main_quest_return;
    else if(key & J_SELECT){
        if(st_main_tracked_world>=ST_SYSTEMS && !st_map_quest_targets(&st_main_game,0))return;
        st_main_track_cursor=0u;st_main_page=PAGE_TRACK;
    }
    else if((key & J_UP) && st_main_quest_cursor)st_main_quest_cursor--;
    else if((key & J_DOWN) && st_main_quest_cursor+1u<st_main_quest_count)st_main_quest_cursor++;
    else if((key & J_A) && st_main_quest_id){
        /* Different objectives can name the same world. Only A on the
         * saved objective clears tracking; another card replaces it. */
        st_main_game.career_extension[ST_QUEST_PIN_BYTE]=
            st_main_game.career_extension[ST_QUEST_PIN_BYTE]==st_main_quest_id?ST_QUEST_PIN_NONE:st_main_quest_id;
        st_main_tracked_world=st_map_pinned_world(&st_main_game);
#ifdef ST_ACHIEVEMENT_REVIEW
        st_main_target=st_main_game.current;
#endif
        st_audio_play(st_main_tracked_world==ST_SYSTEMS?ST_AUDIO_UNTRACK:ST_AUDIO_TRACK);
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        st_local_precache_validate(&st_main_game,st_main_tracked_world);
#endif
    }else if(key==J_RIGHT){
        uint8_t world=st_campaign_log_map_target(&st_main_game,st_main_quest_cursor);
        if(world==ST_SYSTEMS)return;
        st_main_target=world;st_main_quest_map_return=1u;
        st_main_jump_mode=st_main_map_local=0u;st_map_view_reset();
        st_main_page=PAGE_MAP;
    }else return;
    if(st_main_page==PAGE_QUEST_LOG)
        st_main_quest_id=st_update_campaign_log(&st_main_game,previous,st_main_quest_cursor);
    else st_main_draw();
}
