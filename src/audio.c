#pragma bank 2

/* Original Starport Trader audio. SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "audio.h"
#include "campaign.h" /* UI result codes only. */

/* Keep the two fixed-ROM routines before all banked constants. SDCC
 * places preceding file-scope initializers with the next function. */
/* Stage only the current effect in WRAM so even a full-screen redraw
 * cannot eat the second note. No ROM banking or game access in VBlank.
 * The foreground disarms the countdown before replacing the packet. */
typedef struct { uint8_t gate, envelope, low, high; } STStep;
static volatile STStep packet[10]; /* longest cue + zero terminator */
static volatile uint8_t remaining, index_fx;

static void fire_step(void) NONBANKED {
    volatile STStep *step = &packet[index_fx++];
    if (!step->gate || !(step->low | step->high)) {
        NR22_REG = 0u;
    } else {
        if (step->envelope) {
            NR21_REG = step->gate & 0xc0u;
            NR22_REG = step->envelope;
        }
        NR23_REG = step->low;
        NR24_REG = step->high;
    }
    remaining = step->gate & 63u;
}

static void tick_effect(void) NONBANKED {
    if (remaining && !--remaining) fire_step();
}

#include "audio_score.h"

/* Pulse 2 patches. Duration in VBlanks, duty in the upper two bits.
 * A glide changes pitch without restarting the phase/envelope. */
typedef struct { uint8_t pitch, gate, envelope; } STFx;
#define BELL(n,t,e) {n, (t) | AUDLEN_DUTY_25, e}
#define BODY(n,t,e) {n, (t) | AUDLEN_DUTY_50, e}
#define PIN(n,t,e)  {n, (t) | AUDLEN_DUTY_12_5, e}
#define GLIDE(n,t)  {n, t, 0}
#define GAP(t)      {R, t, 0}

static const STFx title_call[] = {
    BELL(D4,6,0x62), BELL(A4,6,0x52), PIN(E5,8,0x53), BELL(D5,13,0x54),
    GAP(2), PIN(A4,8,0x22)
};
static const STFx move[] = { BELL(D5,3,0x31) };
static const STFx confirm[] = { BELL(A4,3,0x42), BELL(D5,6,0x52) };
static const STFx cancel[] = { BODY(A4,3,0x31), BODY(D4,5,0x32) };
/* Engine spin-up, octave jump and a fading transponder. */
static const STFx warp[] = {
    BODY(D3,3,0x64), GLIDE(F3,2), GLIDE(A3,2), GLIDE(D4,2), GLIDE(F4,2),
    GLIDE(A4,2), GLIDE(D5,2), BELL(A5,5,0x32), PIN(E5,9,0x23)
};
static const STFx combat[] = {
    PIN(A5,1,0x72), GLIDE(E5,1), GLIDE(B4,1), GLIDE(Fs4,1),
    GLIDE(D4,1), GLIDE(A3,2), GLIDE(E3,3)
};
static const STFx trade[] = {
    BELL(A4,3,0x53), BELL(D5,3,0x42), BELL(E5,7,0x43), PIN(A4,4,0x21)
};
static const STFx denied[] = { PIN(E3,4,0x61), GAP(2), BODY(Eb3,6,0x32) };
static const STFx service[] = {
    BODY(D3,3,0x43), GLIDE(A3,2), GAP(2), BELL(D4,4,0x43), BELL(A4,7,0x42)
};
static const STFx equip[] = {
    BODY(A3,3,0x52), GAP(2), BODY(D4,3,0x42), GAP(2), PIN(A4,3,0x42), BELL(D5,8,0x43)
};
static const STFx quest_call[] = {
    BELL(D4,5,0x63), PIN(A4,4,0x52), BELL(E5,6,0x52), BELL(F5,8,0x43),
    GAP(2), PIN(E5,5,0x22), PIN(D5,8,0x23)
};
static const STFx alert[] = {
    PIN(B4,4,0x74), GLIDE(F4,3), GAP(3), PIN(B4,4,0x53), GLIDE(F4,5)
};
static const STFx evade[] = {
    BODY(A3,2,0x53), GLIDE(D4,2), GLIDE(A4,2), GLIDE(D5,1), GLIDE(A4,1),
    GLIDE(E4,2), GLIDE(B3,2), GLIDE(Fs3,3)
};
static const STFx win[] = {
    BODY(D3,3,0x63), GLIDE(A2,3), GAP(2), BELL(A4,4,0x52), BELL(D5,4,0x52),
    PIN(Fs5,5,0x43), BELL(E5,4,0x32), BELL(D5,10,0x43)
};
static const STFx loss[] = {
    BODY(A3,4,0x65), GLIDE(F3,3), GLIDE(D3,3), GLIDE(A2,4),
    GLIDE(F2,5), GLIDE(D2,7), GAP(3), PIN(D3,9,0x23)
};
static const STFx rescue[] = {
    BELL(A4,5,0x56), GAP(3), BELL(A4,5,0x43), GAP(3),
    BELL(D5,7,0x53), PIN(E5,4,0x32), BELL(D5,9,0x43)
};
static const STFx land[] = {
    BODY(A3,3,0x44), GLIDE(F3,2), GLIDE(D3,4), GAP(2),
    BELL(A4,3,0x31), BELL(D4,7,0x42)
};
static const STFx contact[] = { PIN(E5,4,0x43), GAP(4), PIN(E5,3,0x32), BELL(B4,6,0x42) };
static const STFx saved[] = { BELL(D4,4,0x46), BELL(A4,4,0x43), PIN(D5,8,0x33) };
static const STFx discard[] = {
    PIN(E4,2,0x43), GLIDE(B3,2), GLIDE(G3,2), GLIDE(E3,2), GLIDE(B2,4)
};
static const STFx hit[] = {
    BODY(E3,2,0x72), GLIDE(A2,3), BODY(D3,2,0x41), GLIDE(D2,4)
};
static const STFx shield[] = {
    PIN(D5,2,0x53), GLIDE(Ab5,1), GLIDE(D5,1), GLIDE(Ab5,1),
    GLIDE(D5,2), PIN(A4,4,0x21)
};
static const STFx paper[] = { BELL(A3,2,0x31), GAP(2), BELL(D4,3,0x21) };

typedef struct {
    const STFx *notes;
    uint8_t count, length, envelope, polynomial;
} STCue;

/* Hardware-length noise layers in 256 Hz ticks. */
#define CUE(n,l,e,p) {n, sizeof(n)/sizeof(STFx), l, e, p}
static const STCue cues[ST_AUDIO_CUE_COUNT] = {
    CUE(title_call,0,0,0), CUE(move,0,0,0), CUE(confirm,0,0,0), CUE(cancel,0,0,0),
    CUE(warp,60,0x53,0x55), CUE(combat,14,0x51,0x2b),
    CUE(trade,0,0,0), CUE(denied,0,0,0),
    CUE(service,19,0x32,0x3b), CUE(equip,10,0x42,0x2a),
    CUE(quest_call,0,0,0), CUE(alert,0,0,0),
    CUE(evade,40,0x43,0x65), CUE(win,48,0x63,0x66),
    CUE(loss,64,0x74,0x75), CUE(rescue,0,0,0),
    CUE(land,32,0x42,0x64), CUE(contact,0,0,0), CUE(saved,0,0,0),
    CUE(discard,28,0x33,0x54), CUE(hit,28,0x62,0x45),
    CUE(shield,16,0x42,0x19), CUE(paper,18,0x22,0x12)
};

static uint8_t sound_on, music_on, music_scene;
static uint16_t music_clock;
static uint8_t bar, step, until_step;
static uint8_t dock_bar, chart_bar;

static uint16_t audio_now(void) {
    uint16_t a, b;
    do {
        a = sys_time;
        b = sys_time;
    } while (a != b);
    return a;
}

static void noise(uint8_t length, uint8_t envelope, uint8_t polynomial) {
    NR41_REG = (uint8_t)(64u - length);
    NR42_REG = envelope;
    NR43_REG = polynomial;
    NR44_REG = AUDHIGH_RESTART | AUDHIGH_LENGTH_ON;
}

/* Rounded bass with a shoulder on each half cycle so its harmonics
 * survive small speakers. Half level, eight sample units peak to peak. */
static const uint8_t bass_wave[16] = {
    0x8au,0xbcu,0xccu,0xbbu,0xaau,0xaau,0x99u,0x98u,
    0x86u,0x54u,0x44u,0x55u,0x66u,0x66u,0x77u,0x78u
};

static void enable_apu(void) {
    uint8_t i;
    NR52_REG = AUDENA_OFF;
    NR52_REG = AUDENA_ON;
    NR50_REG = AUDVOL_VOL_LEFT(4u) | AUDVOL_VOL_RIGHT(4u);
    NR51_REG = 0xffu; /* full mix to both ears and mono speaker */
    NR10_REG = 0u;
    NR30_REG = 0u;
    for (i = 0u; i < sizeof(bass_wave); ++i) AUD3WAVE[i] = bass_wave[i];
}

static void restart_music(void) {
    music_clock = audio_now();
    step = 0u;
    bar = music_scene == ST_MUSIC_DOCK ? dock_bar :
          music_scene == ST_MUSIC_NAVIGATION ? chart_bar : 0u;
    until_step = 1u;
    NR12_REG = 0u;
    NR30_REG = 0u;
    if (!remaining) {
        NR22_REG = 0u;
        NR42_REG = 0u;
    }
}

void st_audio_init(void) ST_AUDIO_BANKED {
    remaining = dock_bar = chart_bar = 0u;
    music_scene = ST_MUSIC_NONE;
    music_on = sound_on = 1u;
    enable_apu();
    restart_music();
    __critical { add_VBL(tick_effect); }
}

uint8_t st_audio_enabled(void) ST_AUDIO_BANKED {
    return sound_on;
}

void st_audio_set_enabled(uint8_t enabled) ST_AUDIO_BANKED {
    enabled = (enabled != 0u);
    if (sound_on == enabled) return;
    sound_on = enabled;
    remaining = 0u;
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
    /* A quick look at the map shouldn't keep replaying bar one. */
    if (music_scene == ST_MUSIC_DOCK || music_scene == ST_MUSIC_NAVIGATION) {
        uint8_t resume = bar;
        if (step && ++resume == themes[music_scene].bars) resume = 0u;
        if (music_scene == ST_MUSIC_DOCK) dock_bar = resume;
        else chart_bar = resume;
    }
    if (scene == ST_MUSIC_TITLE) dock_bar = chart_bar = 0u;
    music_scene = scene;
    restart_music();
}

void st_audio_play(uint8_t cue) ST_AUDIO_BANKED {
    const STCue *fx;
    const STFx *n;
    uint8_t i;
    if (!sound_on || cue >= ST_AUDIO_CUE_COUNT) return;
    fx = &cues[cue];
    if (fx->count >= sizeof(packet) / sizeof(packet[0])) return;
    remaining = 0u;
    for (i = 0u, n = fx->notes; i < fx->count; ++i, ++n) {
        uint16_t pitch = periods[n->pitch];
        packet[i].gate = n->gate;
        packet[i].envelope = n->envelope;
        packet[i].low = (uint8_t)pitch;
        packet[i].high = (uint8_t)((pitch >> 8) | (n->envelope ? AUDHIGH_RESTART : 0u));
    }
    packet[i].gate = 0u;
    index_fx = 0u;
    fire_step();
    if (fx->length) noise(fx->length, fx->envelope, fx->polynomial);
    if (cue == ST_AUDIO_TITLE && music_scene == ST_MUSIC_TITLE && music_on) {
        music_clock = audio_now();
        until_step = 44u;
    }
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

/* Length-limited drum patches, quieter than the effects on the same voice. */
static const uint8_t kit[][3] = {
    {0,0,0}, {24,0x41,0x67}, {16,0x31,0x35}, {5,0x11,0x15},
    {14,0x21,0x24}, {21,0x32,0x5c}
};

/* Every authored bar starts with an explicit attack or rest in both
 * sustained voices. Only restore an event that was actually skipped;
 * an uninterrupted hold must not restart its envelope. */
static uint8_t overdue_key(const uint8_t *keys, uint8_t slot, uint8_t missed) {
    while (keys[slot] == H && missed && slot) {
        --slot;
        --missed;
    }
    return keys[slot];
}

static void play_row(const STTheme *song, uint8_t row, uint8_t skipped) {
    const STBar *measure = &song->score[bar];
    uint8_t key = measure->lead[row];
    uint16_t pitch;
    if (key == H && skipped) key = overdue_key(measure->lead, row, skipped);
    if (key != H) {
        if (key == R) NR12_REG = 0u;
        else {
            pitch = periods[key & 63u];
            NR11_REG = song->duty;
            NR12_REG = key & 64u ? 0x22u : song->envelope;
            NR13_REG = (uint8_t)pitch;
            NR14_REG = AUDHIGH_RESTART | (uint8_t)(pitch >> 8);
        }
    }
    if (!(row & 1u) || skipped) {
        /* Bass events are on even rows. On an odd destination row its
         * previous even row was missed only when at least one row was
         * skipped; narrow the search window in units of bass slots. */
        key = measure->bass[row >> 1];
        if (key == H && skipped)
            key = overdue_key(measure->bass, row >> 1,
                              (uint8_t)((skipped - (row & 1u)) >> 1));
        if (key != H) {
            if (key == R) NR30_REG = 0u;
            else {
                pitch = periods[key + 12u];
                NR30_REG = 0x80u;
                NR31_REG = 0u; /* hard limit of one second during a stall */
                NR32_REG = 0x40u;
                NR33_REG = (uint8_t)pitch;
                NR34_REG = AUDHIGH_RESTART | AUDHIGH_LENGTH_ON | (uint8_t)(pitch >> 8);
            }
        }
    }
    /* Effects own both auxiliary voices through their last frame,
     * including interior rests. Rejoin only at the next written attack. */
    if (remaining) return;
    if (row & 1u) {
        key = measure->reply[row >> 1];
        if (key != R) {
            pitch = periods[key];
            NR21_REG = AUDLEN_DUTY_25 | 32u;
            NR22_REG = 0x23u;
            NR23_REG = (uint8_t)pitch;
            NR24_REG = AUDHIGH_RESTART | AUDHIGH_LENGTH_ON | (uint8_t)(pitch >> 8);
        }
    }
    key = drums[measure->rhythm][row];
    if (key) noise(kit[key][0], kit[key][1], kit[key][2]);
}

void st_audio_tick(void) ST_AUDIO_BANKED {
    const STTheme *song;
    uint16_t now, elapsed;
    uint8_t skipped = 0u;
    if (!sound_on || !music_on || music_scene == ST_MUSIC_NONE) return;
    now = audio_now();
    elapsed = now - music_clock;
    music_clock = now;
    if (elapsed < until_step) {
        until_step -= (uint8_t)elapsed;
        return;
    }
    song = &themes[music_scene];
    elapsed -= until_step;
    /* A long load can span whole bars. Skip their rows in one go,
     * never playing a burst of stale percussion after a blocking draw. */
    if (elapsed >= (uint16_t)song->step_frames * 16u) {
        uint16_t span = (uint16_t)song->step_frames * 16u;
        bar = (uint8_t)((bar + elapsed / span) % song->bars);
        elapsed %= span;
        skipped = 16u;
    }
    while (elapsed >= song->step_frames) {
        elapsed -= song->step_frames;
        if (skipped < 16u) ++skipped;
        if (++step == 16u) {
            step = 0u;
            if (++bar == song->bars) bar = 0u;
        }
    }
    until_step = song->step_frames - (uint8_t)elapsed;
    play_row(song, step, skipped);
    if (++step == 16u) {
        step = 0u;
        if (++bar == song->bars) bar = 0u;
    }
}
