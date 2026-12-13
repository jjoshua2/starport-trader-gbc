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
    ST_AUDIO_POINT_DOWN,
    ST_AUDIO_POINT_UP,
    ST_AUDIO_READY,
    ST_AUDIO_COMPARE,
    ST_AUDIO_WARP,
    ST_AUDIO_COMBAT,
    ST_AUDIO_TRADE,
    ST_AUDIO_DENIED,
    ST_AUDIO_SERVICE,
    ST_AUDIO_EQUIP,
    ST_AUDIO_QUEST,
    ST_AUDIO_ALERT,
    ST_AUDIO_EVADE,
    ST_AUDIO_WIN,
    ST_AUDIO_LOSS,
    ST_AUDIO_RESCUE,
    ST_AUDIO_LAND,
    ST_AUDIO_CONTACT,
    ST_AUDIO_SAVE,
    ST_AUDIO_DISCARD,
    ST_AUDIO_HIT,
    ST_AUDIO_SHIELD,
    ST_AUDIO_PAPER,
    ST_AUDIO_SELL,
    ST_AUDIO_BORROW,
    ST_AUDIO_REPAY,
    ST_AUDIO_FUEL,
    ST_AUDIO_REPAIR,
    ST_AUDIO_SHIP,
    ST_AUDIO_SALVAGE,
    ST_AUDIO_TRACK,
    ST_AUDIO_UNTRACK,
    ST_AUDIO_HIRE,
    ST_AUDIO_DISMISS,
    ST_AUDIO_BEAM,
    ST_AUDIO_BURST,
    ST_AUDIO_MORGAN,
    ST_AUDIO_CLEARANCE,
    ST_AUDIO_FINE,
    ST_AUDIO_BRIBE,
    ST_AUDIO_RANSOM,
    ST_AUDIO_SKILL,
    ST_AUDIO_STRANGE,
    ST_AUDIO_ASSIGNMENT,
    ST_AUDIO_CLUE,
    ST_AUDIO_JACKPOT,
    ST_AUDIO_FAILED,
    ST_AUDIO_SINGULARITY,
    ST_AUDIO_POD,
    ST_AUDIO_SWITCH_ON,
    ST_AUDIO_SWITCH_OFF,
    ST_AUDIO_RETIRE,
    ST_AUDIO_MOON,
#if defined(ST_ACHIEVEMENT_REVIEW) || defined(ST_ACHIEVEMENT_UI_FIXTURE)
    ST_AUDIO_ACHIEVEMENT,
#endif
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
/* Call after actual visible results, never during speculative auto combat. */
void st_audio_result(uint8_t cue, uint8_t succeeded) ST_AUDIO_BANKED;
void st_audio_encounter(uint8_t outcome, uint8_t action) ST_AUDIO_BANKED;
void st_audio_round(uint8_t cue, uint8_t impacts, uint8_t paused) ST_AUDIO_BANKED;
void st_audio_quest(uint8_t event, uint8_t result) ST_AUDIO_BANKED;
void st_audio_tick(void) ST_AUDIO_BANKED;

#endif
