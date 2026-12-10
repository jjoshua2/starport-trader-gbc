/* Original Starport Trader audio. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_AUDIO_H
#define STARPORT_AUDIO_H

#include <stdint.h>

#define ST_AUDIO_BANKED __banked

enum {
    ST_AUDIO_TITLE,
    ST_AUDIO_MOVE,
    ST_AUDIO_CONFIRM,
    ST_AUDIO_CANCEL,
    ST_AUDIO_WARP,
    ST_AUDIO_COMBAT,
    ST_AUDIO_ACHIEVEMENT,
    ST_AUDIO_CUE_COUNT
};

enum {
    ST_MUSIC_NONE,
    ST_MUSIC_DOCK,
    ST_MUSIC_ENCOUNTER,
    ST_MUSIC_TITLE,
    ST_MUSIC_NAVIGATION,
    ST_MUSIC_QUEST,
    ST_MUSIC_VICTORY,
    ST_MUSIC_RETIREMENT,
    ST_MUSIC_DEFEAT,
    ST_MUSIC_SCENE_COUNT
};

void st_audio_init(void) ST_AUDIO_BANKED;
uint8_t st_audio_enabled(void) ST_AUDIO_BANKED;
void st_audio_set_enabled(uint8_t enabled) ST_AUDIO_BANKED;
void st_audio_toggle(void) ST_AUDIO_BANKED;
uint8_t st_audio_music_enabled(void) ST_AUDIO_BANKED;
void st_audio_set_music(uint8_t enabled) ST_AUDIO_BANKED;
void st_audio_set_scene(uint8_t scene) ST_AUDIO_BANKED;
void st_audio_play(uint8_t cue) ST_AUDIO_BANKED;
void st_audio_tick(void) ST_AUDIO_BANKED;

#endif
