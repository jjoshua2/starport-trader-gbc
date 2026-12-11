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
/* Short native melodic effects on channel 2, with optional noise accents. */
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
/* Original short rising fanfare on the separate effects channel. */
static const STNote achievement[] = {
    {1798u,5u,0x62u}, {1849u,5u,0x62u}, {1881u,5u,0x62u}, {1923u,14u,0x64u}, {0u,0u,0u}
};
static const STNote *const cues[ST_AUDIO_CUE_COUNT] = {
    title, move, confirm, cancel, warp, combat,
    trade, denied, service, equip, quest, alert, evade, win, loss, rescue, land, contact, saved, discard, hit, shield, paper, achievement
};

typedef struct {
    uint8_t length;     /* hardware 256-Hz length ticks, 1..64 */
    uint8_t envelope;
    uint8_t polynomial;
} STNoise;

/* Channel 4 adds mechanical texture while the pulse and wave voices keep
 * their own envelopes. No noise on ordinary cursor/confirmation clicks. */
static const STNoise noise_cues[ST_AUDIO_CUE_COUNT] = {
    {0u, 0u, 0u}, /* ST_AUDIO_TITLE */
    {0u, 0u, 0u}, /* ST_AUDIO_MOVE */
    {0u, 0u, 0u}, /* ST_AUDIO_CONFIRM */
    {0u, 0u, 0u}, /* ST_AUDIO_CANCEL */
    {48u, 0x43u, 0x55u}, /* ST_AUDIO_WARP */
    {16u, 0x53u, 0x2bu}, /* ST_AUDIO_COMBAT */
    {0u, 0u, 0u}, /* ST_AUDIO_TRADE */
    {0u, 0u, 0u}, /* ST_AUDIO_DENIED */
    {16u, 0x32u, 0x3bu}, /* ST_AUDIO_SERVICE */
    {8u, 0x32u, 0x2au}, /* ST_AUDIO_EQUIP */
    {0u, 0u, 0u}, /* ST_AUDIO_QUEST */
    {0u, 0u, 0u}, /* ST_AUDIO_ALERT */
    {32u, 0x43u, 0x65u}, /* ST_AUDIO_EVADE */
    {40u, 0x53u, 0x66u}, /* ST_AUDIO_WIN */
    {56u, 0x73u, 0x75u}, /* ST_AUDIO_LOSS */
    {0u, 0u, 0u}, /* ST_AUDIO_RESCUE */
    {28u, 0x32u, 0x64u}, /* ST_AUDIO_LAND */
    {0u, 0u, 0u}, /* ST_AUDIO_CONTACT */
    {0u, 0u, 0u}, /* ST_AUDIO_SAVE */
    {24u, 0x32u, 0x54u}, /* ST_AUDIO_DISCARD */
    {25u, 0x63u, 0x45u}, /* ST_AUDIO_HIT */
    {12u, 0x42u, 0x19u}, /* ST_AUDIO_SHIELD */
    {12u, 0x21u, 0x12u}, /* ST_AUDIO_PAPER */
    {0u, 0u, 0u}, /* ST_AUDIO_ACHIEVEMENT */
};

static void noise_for_cue(uint8_t cue) {
    const STNoise *n = &noise_cues[cue];
    if (!n->length) return;
    NR41_REG = (uint8_t)(64u - n->length);
    NR42_REG = n->envelope;
    NR43_REG = n->polynomial;
    NR44_REG = AUDHIGH_RESTART | AUDHIGH_LENGTH_ON;
}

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
    uint16_t loop_frames;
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
#define PULSE_F5  1860u
#define PULSE_G5  1881u
#define PULSE_A5  1899u

#define WAVE_A2  1452u
#define WAVE_BB2 1486u
#define WAVE_B2  1517u
#define WAVE_C3  1547u
#define WAVE_D3  1602u
#define WAVE_E3  1650u
#define WAVE_F3  1673u
#define WAVE_G3  1714u

/* Sixteen bars of dock music, four 30-frame beats per bar; A/B phrases. */
static const STMusicNote dock_melody[] = {
    {PULSE_D4,30u}, {PULSE_F4,15u}, {PULSE_A4,15u}, {PULSE_E5,45u}, {0u,15u},
    {PULSE_D5,30u}, {PULSE_C5,30u}, {PULSE_A4,30u}, {0u,30u},
    {PULSE_BB4,30u}, {PULSE_D5,30u}, {PULSE_G4,45u}, {0u,15u},
    {PULSE_E4,30u}, {PULSE_G4,15u}, {PULSE_C5,15u}, {PULSE_B4,30u}, {0u,30u},
    {PULSE_F4,30u}, {PULSE_A4,30u}, {PULSE_D5,45u}, {0u,15u},
    {PULSE_E5,30u}, {PULSE_D5,15u}, {PULSE_A4,15u}, {PULSE_C5,45u}, {0u,15u},
    {PULSE_BB4,30u}, {PULSE_A4,30u}, {PULSE_G4,30u}, {PULSE_E4,30u},
    {PULSE_CS4,30u}, {PULSE_E4,30u}, {PULSE_A4,30u}, {0u,30u},
    /* B section: original contrasting phrase, then return to A. */
    {PULSE_F4,15u}, {PULSE_A4,15u}, {PULSE_C5,30u}, {PULSE_D5,30u}, {PULSE_F5,30u},
    {PULSE_E5,30u}, {PULSE_D5,15u}, {PULSE_C5,15u}, {PULSE_A4,45u}, {0u,15u},
    {PULSE_G4,30u}, {PULSE_BB4,15u}, {PULSE_D5,15u}, {PULSE_G5,30u}, {PULSE_F5,30u},
    {PULSE_E5,30u}, {PULSE_C5,30u}, {PULSE_G4,30u}, {0u,30u},
    {PULSE_A4,15u}, {PULSE_C5,15u}, {PULSE_D5,30u}, {PULSE_F5,30u}, {PULSE_E5,30u},
    {PULSE_D5,30u}, {PULSE_BB4,30u}, {PULSE_G4,45u}, {0u,15u},
    {PULSE_CS4,30u}, {PULSE_E4,30u}, {PULSE_A4,30u}, {PULSE_BB4,15u}, {PULSE_A4,15u},
    {PULSE_F4,30u}, {PULSE_E4,15u}, {PULSE_D4,15u}, {PULSE_A4,30u}, {0u,30u},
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
    /* B section: original contrasting phrase, then return to A. */
    {WAVE_D3,60u}, {WAVE_F3,30u}, {WAVE_A2,30u},
    {WAVE_F3,60u}, {WAVE_C3,30u}, {WAVE_E3,30u},
    {WAVE_G3,60u}, {WAVE_D3,30u}, {WAVE_BB2,30u},
    {WAVE_C3,60u}, {WAVE_G3,30u}, {WAVE_E3,30u},
    {WAVE_D3,60u}, {WAVE_A2,30u}, {WAVE_F3,30u},
    {WAVE_G3,60u}, {WAVE_BB2,30u}, {WAVE_D3,30u},
    {WAVE_A2,60u}, {WAVE_E3,30u}, {WAVE_A2,30u},
    {WAVE_D3,60u}, {WAVE_A2,30u}, {WAVE_A2,30u},
    {0u,0u}
};

/* Eight bars of encounter music, four 20-frame beats per bar. */
static const STMusicNote encounter_melody[] = {
    {PULSE_E4,20u}, {0u,10u}, {PULSE_BB4,10u}, {PULSE_A4,20u}, {0u,20u},
    {PULSE_E4,20u}, {0u,20u}, {PULSE_D5,10u}, {PULSE_B4,10u}, {0u,20u},
    {PULSE_G4,20u}, {0u,10u}, {PULSE_C5,10u}, {PULSE_EB5,20u}, {0u,20u},
    {PULSE_E4,20u}, {0u,20u}, {PULSE_F4,10u}, {PULSE_B4,10u}, {0u,20u},
    /* B section: original contrasting phrase, then return to A. */
    {PULSE_E4,10u}, {0u,10u}, {PULSE_E4,10u}, {PULSE_B4,10u}, {PULSE_C5,20u}, {PULSE_BB4,10u}, {0u,10u},
    {PULSE_G4,20u}, {PULSE_D5,10u}, {PULSE_EB5,10u}, {PULSE_D5,20u}, {0u,20u},
    {PULSE_F4,10u}, {0u,10u}, {PULSE_C5,20u}, {PULSE_B4,10u}, {PULSE_BB4,10u}, {PULSE_A4,20u},
    {PULSE_B4,20u}, {PULSE_F4,10u}, {PULSE_B4,10u}, {PULSE_E4,20u}, {0u,20u},
    {0u,0u}
};
static const STMusicNote encounter_bass[] = {
    {WAVE_E3,40u}, {WAVE_E3,20u}, {WAVE_F3,20u},
    {WAVE_E3,40u}, {WAVE_B2,20u}, {WAVE_D3,20u},
    {WAVE_G3,40u}, {WAVE_F3,20u}, {WAVE_G3,20u},
    {WAVE_E3,40u}, {WAVE_F3,20u}, {WAVE_B2,20u},
    /* B section: original contrasting phrase, then return to A. */
    {WAVE_E3,20u}, {WAVE_B2,20u}, {WAVE_C3,20u}, {WAVE_E3,20u},
    {WAVE_G3,40u}, {WAVE_D3,20u}, {WAVE_F3,20u},
    {WAVE_F3,40u}, {WAVE_C3,20u}, {WAVE_B2,20u},
    {WAVE_E3,40u}, {WAVE_B2,20u}, {WAVE_F3,20u},
    {0u,0u}
};
/* Original scene themes; both voices have exactly equal loop lengths.
 * Title, navigation and quest have contrasting A/B sections (eight bars).
 * Ending themes retain their short, intentional four-bar resolution. */
static const STMusicNote title_melody[] = {
    {PULSE_D4,25u}, {PULSE_A4,25u}, {PULSE_D5,25u}, {PULSE_E5,25u},
    {PULSE_F4,25u}, {PULSE_A4,25u}, {PULSE_C5,25u}, {PULSE_A4,25u},
    {PULSE_G4,25u}, {PULSE_BB4,25u}, {PULSE_D5,25u}, {PULSE_C5,25u},
    {PULSE_E4,25u}, {PULSE_CS4,25u}, {PULSE_D4,35u}, {0u,15u},
    /* B section: original contrasting phrase, then return to A. */
    {PULSE_A4,25u}, {PULSE_D5,12u}, {PULSE_F5,13u}, {PULSE_E5,25u}, {PULSE_D5,25u},
    {PULSE_C5,25u}, {PULSE_A4,25u}, {PULSE_G4,25u}, {PULSE_F4,25u},
    {PULSE_BB4,25u}, {PULSE_D5,25u}, {PULSE_G5,25u}, {PULSE_F5,25u},
    {PULSE_E5,25u}, {PULSE_CS4,25u}, {PULSE_D4,35u}, {0u,15u},
    {0u,0u}
};
static const STMusicNote title_bass[] = {
    {WAVE_D3,50u}, {WAVE_A2,50u},
    {WAVE_F3,50u}, {WAVE_C3,50u},
    {WAVE_G3,50u}, {WAVE_BB2,50u},
    {WAVE_A2,50u}, {WAVE_D3,50u},
    /* B section: original contrasting phrase, then return to A. */
    {WAVE_D3,50u}, {WAVE_F3,50u},
    {WAVE_C3,50u}, {WAVE_F3,50u},
    {WAVE_G3,50u}, {WAVE_BB2,50u},
    {WAVE_A2,50u}, {WAVE_D3,50u},
    {0u,0u}
};
static const STMusicNote navigation_melody[] = {
    {PULSE_A4,36u}, {0u,12u}, {PULSE_D5,24u}, {PULSE_E5,24u},
    {PULSE_C5,24u}, {PULSE_A4,24u}, {0u,24u}, {PULSE_G4,24u},
    {PULSE_F4,36u}, {0u,12u}, {PULSE_A4,24u}, {PULSE_D5,24u},
    {PULSE_E5,24u}, {PULSE_B4,24u}, {PULSE_A4,36u}, {0u,12u},
    /* B section: original contrasting phrase, then return to A. */
    {PULSE_D5,24u}, {PULSE_A4,12u}, {PULSE_C5,12u}, {PULSE_E5,24u}, {0u,24u},
    {PULSE_F5,36u}, {PULSE_E5,12u}, {PULSE_D5,24u}, {PULSE_C5,24u},
    {PULSE_BB4,24u}, {PULSE_G4,24u}, {PULSE_D5,36u}, {0u,12u},
    {PULSE_E5,24u}, {PULSE_B4,24u}, {PULSE_A4,36u}, {0u,12u},
    {0u,0u}
};
static const STMusicNote navigation_bass[] = {
    {WAVE_D3,48u}, {WAVE_A2,48u},
    {WAVE_C3,48u}, {WAVE_G3,48u},
    {WAVE_BB2,48u}, {WAVE_F3,48u},
    {WAVE_A2,48u}, {WAVE_E3,48u},
    /* B section: original contrasting phrase, then return to A. */
    {WAVE_D3,48u}, {WAVE_A2,48u},
    {WAVE_F3,48u}, {WAVE_C3,48u},
    {WAVE_G3,48u}, {WAVE_BB2,48u},
    {WAVE_A2,48u}, {WAVE_E3,48u},
    {0u,0u}
};
static const STMusicNote quest_melody[] = {
    {PULSE_E4,28u}, {0u,14u}, {PULSE_B4,14u}, {PULSE_BB4,28u}, {0u,28u},
    {PULSE_G4,28u}, {PULSE_D5,28u}, {PULSE_C5,28u}, {0u,28u},
    {PULSE_F4,28u}, {PULSE_A4,28u}, {PULSE_EB5,28u}, {0u,28u},
    {PULSE_B4,28u}, {PULSE_F4,28u}, {PULSE_E4,42u}, {0u,14u},
    /* B section: original contrasting phrase, then return to A. */
    {PULSE_B4,28u}, {PULSE_E5,14u}, {PULSE_G5,14u}, {PULSE_F5,28u}, {0u,28u},
    {PULSE_EB5,28u}, {PULSE_D5,28u}, {PULSE_C5,28u}, {0u,28u},
    {PULSE_G4,28u}, {PULSE_BB4,14u}, {PULSE_C5,14u}, {PULSE_F5,28u}, {PULSE_E5,28u},
    {PULSE_B4,28u}, {PULSE_F4,28u}, {PULSE_E4,42u}, {0u,14u},
    {0u,0u}
};
static const STMusicNote quest_bass[] = {
    {WAVE_E3,56u}, {WAVE_B2,56u},
    {WAVE_C3,56u}, {WAVE_G3,56u},
    {WAVE_F3,56u}, {WAVE_C3,56u},
    {WAVE_B2,56u}, {WAVE_E3,56u},
    /* B section: original contrasting phrase, then return to A. */
    {WAVE_E3,56u}, {WAVE_B2,56u},
    {WAVE_C3,56u}, {WAVE_G3,56u},
    {WAVE_BB2,56u}, {WAVE_F3,56u},
    {WAVE_B2,56u}, {WAVE_E3,56u},
    {0u,0u}
};
static const STMusicNote victory_melody[] = {
    {PULSE_D4,18u}, {PULSE_G4,18u}, {PULSE_B4,18u}, {PULSE_D5,18u}, {PULSE_E5,24u},
    {PULSE_E5,24u}, {PULSE_D5,24u}, {PULSE_B4,24u}, {PULSE_G4,24u},
    {PULSE_A4,24u}, {PULSE_C5,24u}, {PULSE_E5,24u}, {PULSE_D5,24u},
    {PULSE_B4,24u}, {PULSE_A4,12u}, {PULSE_G4,48u}, {0u,12u},
    {0u,0u}
};
static const STMusicNote victory_bass[] = {
    {WAVE_G3,48u}, {WAVE_D3,48u},
    {WAVE_C3,48u}, {WAVE_G3,48u},
    {WAVE_A2,48u}, {WAVE_D3,48u},
    {WAVE_G3,48u}, {WAVE_G3,48u},
    {0u,0u}
};
static const STMusicNote retirement_melody[] = {
    {PULSE_G4,32u}, {PULSE_E4,32u}, {PULSE_D4,32u}, {0u,32u},
    {PULSE_E4,32u}, {PULSE_G4,32u}, {PULSE_C5,48u}, {0u,16u},
    {PULSE_A4,32u}, {PULSE_F4,32u}, {PULSE_D4,48u}, {0u,16u},
    {PULSE_E4,32u}, {PULSE_D4,32u}, {PULSE_C5,48u}, {0u,16u},
    {0u,0u}
};
static const STMusicNote retirement_bass[] = {
    {WAVE_C3,64u}, {WAVE_G3,64u},
    {WAVE_C3,64u}, {WAVE_E3,64u},
    {WAVE_F3,64u}, {WAVE_D3,64u},
    {WAVE_G3,64u}, {WAVE_C3,64u},
    {0u,0u}
};
static const STMusicNote defeat_melody[] = {
    {PULSE_A4,32u}, {PULSE_F4,32u}, {PULSE_E4,32u}, {0u,32u},
    {PULSE_G4,32u}, {PULSE_EB5,32u}, {PULSE_D5,32u}, {0u,32u},
    {PULSE_BB4,32u}, {PULSE_F4,32u}, {PULSE_E4,32u}, {0u,32u},
    {PULSE_F4,32u}, {PULSE_E4,32u}, {PULSE_D4,48u}, {0u,16u},
    {0u,0u}
};
static const STMusicNote defeat_bass[] = {
    {WAVE_D3,64u}, {WAVE_A2,64u},
    {WAVE_C3,64u}, {WAVE_G3,64u},
    {WAVE_BB2,64u}, {WAVE_F3,64u},
    {WAVE_A2,64u}, {WAVE_D3,64u},
    {0u,0u}
};
static const STTheme themes[ST_MUSIC_SCENE_COUNT] = {
    {0, 0, 0u, 0u},
    {dock_melody, dock_bass, 0x35u, 1920u},
    {encounter_melody, encounter_bass, 0x23u, 640u},
    {title_melody, title_bass, 0x34u, 800u},
    {navigation_melody, navigation_bass, 0x24u, 768u},
    {quest_melody, quest_bass, 0x33u, 896u},
    {victory_melody, victory_bass, 0x45u, 384u},
    {retirement_melody, retirement_bass, 0x36u, 512u},
    {defeat_melody, defeat_bass, 0x32u, 512u}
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
static uint16_t effects_clock, music_clock;

/* sys_time counts delivered VBlanks at either CPU speed. A double read
 * avoids a torn 16-bit value across a VBlank without masking interrupts.
 * Audio remains foreground-only: never bank-switch from the input ISR. */
static uint16_t audio_now(void) {
    uint16_t first, second;
    do {
        first = sys_time;
        second = sys_time;
    } while (first != second);
    return first;
}

/* A pulse length is at most 64 hardware ticks (~16 frames). Longer
 * melody notes keep the original envelope; short notes/rests cannot
 * remain active indefinitely if a renderer temporarily blocks. */
static uint8_t pulse_length(uint8_t frames) {
    return frames <= 16u ? (uint8_t)(64u - (uint8_t)(frames * 4u)) : 0u;
}

static void sound_effect_note(void) {
    if (!frames_left || note->period == 0u) {
        NR22_REG = 0u;
        return;
    }
    NR21_REG = AUDLEN_DUTY_25 | pulse_length(frames_left);
    NR22_REG = note->envelope;
    NR23_REG = (uint8_t)note->period;
    NR24_REG = (uint8_t)(AUDHIGH_RESTART | (frames_left <= 16u ? AUDHIGH_LENGTH_ON : 0u) |
                         (note->period >> 8));
}

static void start_note(void) {
    frames_left = note->frames;
    sound_effect_note();
}

/* Skip expired notes rather than play a burst of late sounds. Only
 * retrigger the note that is current at the next foreground tick. */
static void advance_effect(uint16_t elapsed) {
    if (!frames_left || !elapsed) return;
    if (elapsed < frames_left) {
        frames_left -= (uint8_t)elapsed;
        return;
    }
    do {
        elapsed -= frames_left;
        ++note;
        frames_left = note->frames;
    } while (frames_left && elapsed >= frames_left);
    if (frames_left) frames_left -= (uint8_t)elapsed;
    sound_effect_note();
}

static void enable_apu(void) {
    uint8_t i;
    NR52_REG = AUDENA_OFF;
    NR52_REG = AUDENA_ON;
    NR50_REG = AUDVOL_VOL_LEFT(4u) | AUDVOL_VOL_RIGHT(4u);
    NR51_REG = AUDTERM_1_LEFT | AUDTERM_1_RIGHT | AUDTERM_2_LEFT | AUDTERM_2_RIGHT |
               AUDTERM_3_LEFT | AUDTERM_3_RIGHT | AUDTERM_4_LEFT | AUDTERM_4_RIGHT;
    NR10_REG = 0u;
    NR11_REG = AUDLEN_DUTY_25;
    NR21_REG = AUDLEN_DUTY_25;
    NR30_REG = 0u;
    for (i = 0u; i < sizeof(bass_wave); ++i) AUD3WAVE[i] = bass_wave[i];
}

static void restart_music(void) {
    music_clock = audio_now();
    lead.frames = 0u;
    bass.frames = 0u;
    NR12_REG = 0u;
    NR30_REG = 0u;
    if (sound_on && music_on && music_scene != ST_MUSIC_NONE) {
        const STTheme *theme = &themes[music_scene];
        lead.next = lead.loop = theme->melody;
        bass.next = bass.loop = theme->bass;
        /* Leave the short boot motif room before the title loop enters. */
        lead.frames = bass.frames = (music_scene == ST_MUSIC_TITLE ? 44u : 1u);
    }
}

static uint16_t next_music_note(STTrack *track) {
    const STMusicNote *next = track->next;
    if (next->frames == 0u) next = track->loop;
    track->frames = next->frames;
    track->next = next + 1;
    return next->period;
}

/* Advance past whole loops in constant time, then at most one loop of
 * note records. Both voices share exactly the same loop frame count.
 * Return 1 only if the current hardware note needs changing. */
static uint8_t advance_track(STTrack *track, uint16_t elapsed,
                             uint16_t loop_frames, uint16_t *period) {
    if (!track->frames || !elapsed) return 0u;
    if (elapsed < track->frames) {
        track->frames -= (uint8_t)elapsed;
        return 0u;
    }
    elapsed -= track->frames;
    if (elapsed >= loop_frames) elapsed %= loop_frames;
    do {
        *period = next_music_note(track);
        if (elapsed < track->frames) break;
        elapsed -= track->frames;
    } while (1);
    track->frames -= (uint8_t)elapsed;
    return 1u;
}

void st_audio_init(void) ST_AUDIO_BANKED {
    effects_clock = audio_now();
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
    effects_clock = audio_now();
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
    effects_clock = audio_now();
    if (cue == ST_AUDIO_TITLE && music_scene == ST_MUSIC_TITLE && music_on) {
        music_clock = effects_clock;
        lead.frames = bass.frames = 44u;
    }
    note = cues[cue];
    start_note();
    noise_for_cue(cue);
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
    uint16_t now = audio_now(), elapsed, period;
    elapsed = (uint16_t)(now - effects_clock);
    effects_clock = now;
    advance_effect(elapsed);
    elapsed = (uint16_t)(now - music_clock);
    music_clock = now;
    if (!elapsed || !sound_on || !music_on || music_scene == ST_MUSIC_NONE) return;
    /* Most frames are inside the current note in both voices. Keep
     * that hot path compact; call the catch-up walker only at a boundary. */
    if (elapsed < lead.frames && elapsed < bass.frames) {
        lead.frames -= (uint8_t)elapsed;
        bass.frames -= (uint8_t)elapsed;
        return;
    }
    if (advance_track(&lead, elapsed, themes[music_scene].loop_frames, &period)) {
        NR12_REG = 0u;
        if (period != 0u) {
            NR11_REG = AUDLEN_DUTY_25 | pulse_length(lead.frames);
            NR12_REG = themes[music_scene].pulse_envelope;
            NR13_REG = (uint8_t)period;
            NR14_REG = (uint8_t)(AUDHIGH_RESTART | (lead.frames <= 16u ? AUDHIGH_LENGTH_ON : 0u) |
                                 (period >> 8));
        }
    }
    if (advance_track(&bass, elapsed, themes[music_scene].loop_frames, &period)) {
        NR30_REG = 0u;
        if (period != 0u) {
            NR30_REG = 0x80u;
            /* 64 video frames fit the wave channel's 256 length ticks. */
            NR31_REG = (uint8_t)(256u - (uint16_t)bass.frames * 4u);
            NR32_REG = 0x60u;
            NR33_REG = (uint8_t)period;
            NR34_REG = (uint8_t)(AUDHIGH_RESTART | AUDHIGH_LENGTH_ON | (period >> 8));
        }
    }
}
