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
    ST_AUDIO_CUE_COUNT
};

void st_audio_init(void) ST_AUDIO_BANKED;
uint8_t st_audio_enabled(void) ST_AUDIO_BANKED;
void st_audio_toggle(void) ST_AUDIO_BANKED;
void st_audio_play(uint8_t cue) ST_AUDIO_BANKED;
void st_audio_tick(void) ST_AUDIO_BANKED;

#endif
