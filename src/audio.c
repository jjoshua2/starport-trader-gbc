#pragma bank 2

/* Original Starport Trader audio. SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "audio.h"

typedef struct {
    uint16_t period;
    uint8_t frames;
    uint8_t envelope;
} STNote;

/* Square-wave periods and VBlank durations. A zero period is a rest. */
static const STNote title[] = {
    {1547u,7u,0x62u}, {0u,2u,0u}, {1714u,7u,0x62u}, {0u,2u,0u},
    {1650u,8u,0x62u}, {1798u,16u,0x64u}, {0u,0u,0u}
};
static const STNote move[] = {{1881u,3u,0x31u}, {0u,0u,0u}};
static const STNote confirm[] = {
    {1798u,3u,0x51u}, {1849u,5u,0x52u}, {0u,0u,0u}
};
static const STNote cancel[] = {
    {1714u,3u,0x41u}, {1547u,5u,0x42u}, {0u,0u,0u}
};
static const STNote warp[] = {
    {1452u,4u,0x62u}, {1602u,4u,0x62u}, {1750u,4u,0x62u}, {1923u,13u,0x64u}, {0u,0u,0u}
};
static const STNote combat[] = {
    {1650u,3u,0x82u}, {1452u,4u,0x72u}, {1379u,7u,0x62u}, {0u,0u,0u}
};
static const STNote *const cues[ST_AUDIO_CUE_COUNT] = {
    title, move, confirm, cancel, warp, combat
};

static const STNote *note;
static uint8_t frames_left;
static uint8_t sound_on;

static void start_note(void) {
    frames_left = note->frames;
    if (note->period == 0u) {
        NR22_REG = 0u;
        return;
    }
    NR22_REG = note->envelope;
    NR23_REG = (uint8_t)note->period;
    NR24_REG = (uint8_t)(AUDHIGH_RESTART | (note->period >> 8));
}

void st_audio_init(void) ST_AUDIO_BANKED {
    frames_left = 0u;
    sound_on = 1u;
    NR52_REG = AUDENA_OFF;
    NR52_REG = AUDENA_ON;
    NR50_REG = AUDVOL_VOL_LEFT(4u) | AUDVOL_VOL_RIGHT(4u);
    NR51_REG = AUDTERM_2_LEFT | AUDTERM_2_RIGHT;
    NR21_REG = AUDLEN_DUTY_25;
}

uint8_t st_audio_enabled(void) ST_AUDIO_BANKED {
    return sound_on;
}

void st_audio_toggle(void) ST_AUDIO_BANKED {
    if (sound_on) {
        sound_on = 0u;
        frames_left = 0u;
        NR52_REG = AUDENA_OFF;
    } else {
        st_audio_init();
        st_audio_play(ST_AUDIO_CONFIRM);
    }
}

void st_audio_play(uint8_t cue) ST_AUDIO_BANKED {
    if (!sound_on || cue >= ST_AUDIO_CUE_COUNT) return;
    note = cues[cue];
    start_note();
}

void st_audio_tick(void) ST_AUDIO_BANKED {
    if (frames_left == 0u) return;
    if (--frames_left == 0u) {
        ++note;
        start_note();
    }
}
