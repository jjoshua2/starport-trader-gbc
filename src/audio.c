#pragma bank 2

/* Original Starport Trader audio. SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "audio.h"
#include "campaign.h" /* UI result codes only. */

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
/* Short native effects, independent of music and limited to channel 2. */
static const STNote trade[] = {
    {1849u,3u,0x53u}, {1923u,5u,0x52u}, {1990u,5u,0x42u}, {0u,0u,0u}
};
static const STNote denied[] = {
    {1517u,5u,0x61u}, {1452u,8u,0x42u}, {0u,0u,0u}
};
static const STNote service[] = {
    {1452u,3u,0x44u}, {1650u,3u,0x44u}, {1798u,8u,0x43u}, {0u,0u,0u}
};
static const STNote equip[] = {
    {1602u,3u,0x55u}, {0u,2u,0x00u}, {1798u,3u,0x55u}, {1881u,7u,0x53u}, {0u,0u,0u}
};
static const STNote quest[] = {
    {1547u,6u,0x63u}, {1714u,6u,0x53u}, {1798u,6u,0x53u}, {1849u,11u,0x54u}, {0u,0u,0u}
};
static const STNote alert[] = {
    {1714u,5u,0x74u}, {0u,3u,0x00u}, {1547u,5u,0x64u}, {0u,3u,0x00u}, {1452u,8u,0x53u}, {0u,0u,0u}
};
static const STNote evade[] = {
    {1379u,3u,0x65u}, {1547u,3u,0x54u}, {1714u,3u,0x53u}, {1849u,5u,0x42u}, {0u,0u,0u}
};
static const STNote win[] = {
    {1650u,4u,0x64u}, {1750u,4u,0x64u}, {1849u,4u,0x64u}, {1923u,10u,0x54u}, {0u,0u,0u}
};
static const STNote loss[] = {
    {1714u,5u,0x75u}, {1452u,5u,0x65u}, {1176u,14u,0x54u}, {0u,0u,0u}
};
static const STNote rescue[] = {
    {1452u,6u,0x56u}, {0u,3u,0x00u}, {1798u,6u,0x56u}, {0u,3u,0x00u}, {1881u,8u,0x54u}, {0u,0u,0u}
};
static const STNote land[] = {
    {1798u,5u,0x45u}, {1650u,5u,0x44u}, {1547u,8u,0x43u}, {0u,0u,0u}
};
static const STNote contact[] = {
    {1750u,4u,0x66u}, {0u,3u,0x00u}, {1750u,6u,0x56u}, {0u,0u,0u}
};
static const STNote saved[] = {
    {1714u,4u,0x46u}, {1849u,7u,0x45u}, {0u,0u,0u}
};
static const STNote discard[] = {
    {1798u,3u,0x47u}, {1602u,3u,0x46u}, {1379u,6u,0x43u}, {0u,0u,0u}
};
static const STNote hit[] = {
    {1379u,3u,0x76u}, {1176u,6u,0x55u}, {0u,0u,0u}
};
static const STNote shield[] = {
    {1923u,3u,0x67u}, {1750u,4u,0x46u}, {0u,0u,0u}
};
static const STNote paper[] = {
    {1881u,2u,0x37u}, {1650u,2u,0x36u}, {1849u,4u,0x35u}, {0u,0u,0u}
};
static const STNote *const cues[ST_AUDIO_CUE_COUNT] = {
    title, move, confirm, cancel, warp, combat,
    trade, denied, service, equip, quest, alert, evade, win, loss, rescue, land, contact, saved, discard, hit, shield, paper
};

typedef struct {
    uint16_t period;
    uint8_t frames;
} STMusicNote;

typedef struct {
    const STMusicNote *loop;
    const STMusicNote *next;
    uint8_t frames;
} STTrack;

typedef struct {
    const STMusicNote *melody;
    const STMusicNote *bass;
    uint8_t pulse_envelope;
} STTheme;

/* APU register periods for a 440 Hz A4. The bass pitches use the wave channel. */
#define PULSE_CS4 1575u
#define PULSE_D4  1602u
#define PULSE_E4  1650u
#define PULSE_F4  1673u
#define PULSE_G4  1714u
#define PULSE_A4  1750u
#define PULSE_BB4 1767u
#define PULSE_B4  1783u
#define PULSE_C5  1798u
#define PULSE_D5  1825u
#define PULSE_EB5 1837u
#define PULSE_E5  1849u

#define WAVE_A2  1452u
#define WAVE_BB2 1486u
#define WAVE_B2  1517u
#define WAVE_C3  1547u
#define WAVE_D3  1602u
#define WAVE_E3  1650u
#define WAVE_F3  1673u
#define WAVE_G3  1714u

/* Eight bars of dock music, four 30-frame beats per bar in both voices. */
static const STMusicNote dock_melody[] = {
    {PULSE_D4,30u}, {PULSE_F4,15u}, {PULSE_A4,15u}, {PULSE_E5,45u}, {0u,15u},
    {PULSE_D5,30u}, {PULSE_C5,30u}, {PULSE_A4,30u}, {0u,30u},
    {PULSE_BB4,30u}, {PULSE_D5,30u}, {PULSE_G4,45u}, {0u,15u},
    {PULSE_E4,30u}, {PULSE_G4,15u}, {PULSE_C5,15u}, {PULSE_B4,30u}, {0u,30u},
    {PULSE_F4,30u}, {PULSE_A4,30u}, {PULSE_D5,45u}, {0u,15u},
    {PULSE_E5,30u}, {PULSE_D5,15u}, {PULSE_A4,15u}, {PULSE_C5,45u}, {0u,15u},
    {PULSE_BB4,30u}, {PULSE_A4,30u}, {PULSE_G4,30u}, {PULSE_E4,30u},
    {PULSE_CS4,30u}, {PULSE_E4,30u}, {PULSE_A4,30u}, {0u,30u},
    {0u,0u}
};
static const STMusicNote dock_bass[] = {
    {WAVE_D3,60u}, {WAVE_A2,30u}, {WAVE_D3,30u},
    {WAVE_F3,60u}, {WAVE_C3,30u}, {WAVE_F3,30u},
    {WAVE_BB2,60u}, {WAVE_F3,30u}, {WAVE_BB2,30u},
    {WAVE_C3,60u}, {WAVE_G3,30u}, {WAVE_E3,30u},
    {WAVE_D3,60u}, {WAVE_A2,30u}, {WAVE_D3,30u},
    {WAVE_F3,60u}, {WAVE_C3,30u}, {WAVE_F3,30u},
    {WAVE_BB2,60u}, {WAVE_G3,30u}, {WAVE_E3,30u},
    {WAVE_A2,60u}, {WAVE_E3,30u}, {WAVE_A2,30u},
    {0u,0u}
};

/* Four bars of encounter music, four 20-frame beats per bar. */
static const STMusicNote encounter_melody[] = {
    {PULSE_E4,20u}, {0u,10u}, {PULSE_BB4,10u}, {PULSE_A4,20u}, {0u,20u},
    {PULSE_E4,20u}, {0u,20u}, {PULSE_D5,10u}, {PULSE_B4,10u}, {0u,20u},
    {PULSE_G4,20u}, {0u,10u}, {PULSE_C5,10u}, {PULSE_EB5,20u}, {0u,20u},
    {PULSE_E4,20u}, {0u,20u}, {PULSE_F4,10u}, {PULSE_B4,10u}, {0u,20u},
    {0u,0u}
};
static const STMusicNote encounter_bass[] = {
    {WAVE_E3,40u}, {WAVE_E3,20u}, {WAVE_F3,20u},
    {WAVE_E3,40u}, {WAVE_B2,20u}, {WAVE_D3,20u},
    {WAVE_G3,40u}, {WAVE_F3,20u}, {WAVE_G3,20u},
    {WAVE_E3,40u}, {WAVE_F3,20u}, {WAVE_B2,20u},
    {0u,0u}
};
static const STTheme themes[ST_MUSIC_SCENE_COUNT] = {
    {0, 0, 0u},
    {dock_melody, dock_bass, 0x35u},
    {encounter_melody, encounter_bass, 0x23u}
};
static const uint8_t bass_wave[16] = {
    0x89u, 0xabu, 0xcdu, 0xeeu, 0xfeu, 0xedu, 0xcau, 0x98u,
    0x76u, 0x54u, 0x32u, 0x11u, 0x01u, 0x12u, 0x34u, 0x56u
};

static const STNote *note;
static uint8_t frames_left;
static uint8_t sound_on;
static uint8_t music_on;
static uint8_t music_scene;
static STTrack lead;
static STTrack bass;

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

static void enable_apu(void) {
    uint8_t i;
    NR52_REG = AUDENA_OFF;
    NR52_REG = AUDENA_ON;
    NR50_REG = AUDVOL_VOL_LEFT(4u) | AUDVOL_VOL_RIGHT(4u);
    NR51_REG = AUDTERM_1_LEFT | AUDTERM_1_RIGHT | AUDTERM_2_LEFT | AUDTERM_2_RIGHT |
               AUDTERM_3_LEFT | AUDTERM_3_RIGHT;
    NR10_REG = 0u;
    NR11_REG = AUDLEN_DUTY_25;
    NR21_REG = AUDLEN_DUTY_25;
    NR30_REG = 0u;
    for (i = 0u; i < sizeof(bass_wave); ++i) AUD3WAVE[i] = bass_wave[i];
}

static void restart_music(void) {
    lead.frames = 0u;
    bass.frames = 0u;
    NR12_REG = 0u;
    NR30_REG = 0u;
    if (sound_on && music_on && music_scene != ST_MUSIC_NONE) {
        const STTheme *theme = &themes[music_scene];
        lead.next = lead.loop = theme->melody;
        bass.next = bass.loop = theme->bass;
        lead.frames = 1u;
        bass.frames = 1u;
    }
}

static uint16_t next_music_note(STTrack *track) {
    const STMusicNote *next = track->next;
    if (next->frames == 0u) next = track->loop;
    track->frames = next->frames;
    track->next = next + 1;
    return next->period;
}

void st_audio_init(void) ST_AUDIO_BANKED {
    frames_left = 0u;
    music_scene = ST_MUSIC_NONE;
    music_on = 1u;
    sound_on = 1u;
    enable_apu();
    restart_music();
}

uint8_t st_audio_enabled(void) ST_AUDIO_BANKED {
    return sound_on;
}

void st_audio_set_enabled(uint8_t enabled) ST_AUDIO_BANKED {
    enabled = (enabled != 0u);
    if (sound_on == enabled) return;
    sound_on = enabled;
    frames_left = 0u;
    if (sound_on) enable_apu();
    else NR52_REG = AUDENA_OFF;
    restart_music();
}

void st_audio_toggle(void) ST_AUDIO_BANKED {
    st_audio_set_enabled(!sound_on);
    if (sound_on) st_audio_play(ST_AUDIO_CONFIRM);
}

uint8_t st_audio_music_enabled(void) ST_AUDIO_BANKED {
    return music_on;
}

void st_audio_set_music(uint8_t enabled) ST_AUDIO_BANKED {
    enabled = (enabled != 0u);
    if (music_on == enabled) return;
    music_on = enabled;
    restart_music();
}

void st_audio_set_scene(uint8_t scene) ST_AUDIO_BANKED {
    if (scene >= ST_MUSIC_SCENE_COUNT || scene == music_scene) return;
    music_scene = scene;
    restart_music();
}

void st_audio_play(uint8_t cue) ST_AUDIO_BANKED {
    if (!sound_on || cue >= ST_AUDIO_CUE_COUNT) return;
    note = cues[cue];
    start_note();
}

void st_audio_result(uint8_t cue, uint8_t succeeded) ST_AUDIO_BANKED {
    st_audio_play(succeeded ? cue : ST_AUDIO_DENIED);
}

void st_audio_encounter(uint8_t outcome, uint8_t action) ST_AUDIO_BANKED {
    uint8_t cue;
    switch (outcome) {
        case ST_ENC_OUTCOME_INVALID: cue=ST_AUDIO_DENIED; break;
        case ST_ENC_OUTCOME_WON: cue=ST_AUDIO_WIN; break;
        case ST_ENC_OUTCOME_DESTROYED: cue=ST_AUDIO_LOSS; break;
        case ST_ENC_OUTCOME_RESCUED: cue=ST_AUDIO_RESCUE; break;
        case ST_ENC_OUTCOME_ESCAPED: cue=ST_AUDIO_EVADE; break;
        case ST_ENC_OUTCOME_SEIZED:
        case ST_ENC_OUTCOME_SURRENDERED:
        case ST_ENC_OUTCOME_ARRESTED:
        case ST_ENC_OUTCOME_ARTIFACT_LOST:
        case ST_ENC_OUTCOME_LITTERING:
        case ST_ENC_OUTCOME_BLACKMAIL: cue=ST_AUDIO_ALERT; break;
        case ST_ENC_OUTCOME_BRIBED:
        case ST_ENC_OUTCOME_TRADED:
        case ST_ENC_OUTCOME_SALVAGED:
        case ST_ENC_OUTCOME_BOARDED: cue=ST_AUDIO_TRADE; break;
        case ST_ENC_OUTCOME_JETTISONED: cue=ST_AUDIO_DISCARD; break;
        case ST_ENC_OUTCOME_TRAINED:
        case ST_ENC_OUTCOME_TONIC_GOOD:
        case ST_ENC_OUTCOME_TONIC_OLD: cue=ST_AUDIO_QUEST; break;
        case ST_ENC_OUTCOME_CLEARED: cue=ST_AUDIO_CONFIRM; break;
        default:
            if(action==ST_ENC_ACTION_ATTACK)cue=ST_AUDIO_COMBAT;
            else if(action==ST_ENC_ACTION_FLEE)cue=ST_AUDIO_EVADE;
            else return;
    }
    st_audio_play(cue);
}

void st_audio_quest(uint8_t event, uint8_t result) ST_AUDIO_BANKED {
    if(result!=ST_TRADE_OK)st_audio_play(ST_AUDIO_DENIED);
    else if(event==ST_EVENT_INVASION_FAILED || event==ST_EVENT_EXPERIMENT_FAILED ||
            event==ST_EVENT_WILD_LEAVE)st_audio_play(ST_AUDIO_ALERT);
    else st_audio_play(ST_AUDIO_QUEST);
}

void st_audio_tick(void) ST_AUDIO_BANKED {
    if (frames_left != 0u && --frames_left == 0u) {
        ++note;
        start_note();
    }
    if (lead.frames != 0u && --lead.frames == 0u) {
        uint16_t period = next_music_note(&lead);
        NR12_REG = 0u;
        if (period != 0u) {
            NR12_REG = themes[music_scene].pulse_envelope;
            NR13_REG = (uint8_t)period;
            NR14_REG = (uint8_t)(AUDHIGH_RESTART | (period >> 8));
        }
    }
    if (bass.frames != 0u && --bass.frames == 0u) {
        uint16_t period = next_music_note(&bass);
        NR30_REG = 0u;
        if (period != 0u) {
            NR30_REG = 0x80u;
            /* Limit notes in hardware if a menu redraw spans multiple frames. */
            NR31_REG = (uint8_t)(256u - (uint16_t)bass.frames * 4u);
            NR32_REG = 0x60u;
            NR33_REG = (uint8_t)period;
            NR34_REG = (uint8_t)(AUDHIGH_RESTART | AUDHIGH_LENGTH_ON | (period >> 8));
        }
    }
}
