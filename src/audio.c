#pragma bank 2

/* Original Starport Trader audio. SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "audio.h"
#include "campaign.h" /* UI result codes only. */

enum {
    H, R,
    C2, Cs2, D2, Eb2, E2, F2, Fs2, G2, Ab2, A2, Bb2, B2,
    C3, Cs3, D3, Eb3, E3, F3, Fs3, G3, Ab3, A3, Bb3, B3,
    C4, Cs4, D4, Eb4, E4, F4, Fs4, G4, Ab4, A4, Bb4, B4,
    C5, Cs5, D5, Eb5, E5, F5, Fs5, G5, Ab5, A5, Bb5, B5, C6
};

/* Round 2048 - 131072 / f once, with A4 = 440 Hz. Wave indexes
 * one octave higher since its 32-sample period is twice as long. */
static const uint16_t periods[] = {
    0, 0,
    44, 157, 263, 363, 457, 547, 631, 711, 786, 856, 923, 986,
    1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517,
    1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783,
    1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915, 1923
};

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
/* Brief, interruptible menu gestures, kept below the outcome cues. */
static const STFx point_down[] = { BODY(A4,2,0x32), GLIDE(E4,3) };
static const STFx point_up[] = { BELL(A4,2,0x32), GLIDE(E5,3) };
static const STFx ready[] = { BELL(D4,3,0x43), BELL(A4,3,0x32), PIN(D5,7,0x33) };
static const STFx compare[] = { PIN(Fs4,2,0x32), GAP(1), PIN(B4,4,0x23) };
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
    BELL(A4,3,0x53), BELL(E4,3,0x42), BODY(D4,5,0x32), PIN(A3,3,0x21)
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
    BELL(B4,4,0x54), GLIDE(F4,3), GAP(3), BELL(B4,4,0x43), GLIDE(F4,5)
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
    BELL(D5,2,0x53), GLIDE(A5,1), GLIDE(D5,1), GLIDE(A5,1),
    GLIDE(D5,2), PIN(A4,4,0x21)
};
static const STFx paper[] = { BELL(A3,2,0x31), GAP(2), BELL(D4,3,0x21) };

/* Cash out descends, cash in rises. The ledger uses a separate, softer
 * two-part response so settling debt never sounds like a market sale. */
static const STFx sell[] = {
    BELL(D4,3,0x52), BELL(A4,3,0x43), PIN(E5,5,0x42), BELL(D5,6,0x33)
};
static const STFx borrow[] = { BODY(D4,3,0x42), GAP(1), BELL(A4,4,0x32), PIN(A4,4,0x21) };
static const STFx repay[] = { BELL(A4,3,0x43), GAP(1), BODY(E4,3,0x32), BODY(D4,5,0x31) };
static const STFx fuel[] = {
    BODY(A2,2,0x54), GLIDE(D3,2), GLIDE(F3,2), GLIDE(A3,2), GLIDE(D4,2), PIN(A4,5,0x32)
};
static const STFx repair[] = {
    BODY(D3,3,0x52), GAP(2), BODY(A3,2,0x42), GAP(2), BELL(D4,6,0x43)
};
static const STFx ship[] = {
    BODY(D3,5,0x54), GLIDE(A3,3), GAP(2), BELL(D4,4,0x53), BELL(A4,4,0x43),
    BELL(E5,5,0x42), BELL(D5,9,0x43), GAP(2), PIN(A4,5,0x22)
};
static const STFx salvage[] = {
    BODY(D3,3,0x43), GAP(2), PIN(F4,2,0x42), BELL(A4,3,0x43), BELL(D5,6,0x33)
};
static const STFx track[] = { PIN(A4,3,0x43), GAP(2), BELL(E5,5,0x42), PIN(E5,4,0x21) };
static const STFx untrack[] = { BELL(E5,3,0x32), GAP(2), PIN(A4,5,0x32) };
static const STFx hire[] = { BELL(D4,4,0x43), BELL(F4,4,0x42), BODY(A4,7,0x33) };
static const STFx dismiss[] = { BODY(A4,4,0x33), BELL(F4,4,0x32), BELL(D4,7,0x32) };

/* Opening three steps identify the shot even when an impact follows. */
static const STFx beam[] = {
    BODY(E5,2,0x53), GLIDE(B4,1), GLIDE(E4,2), GLIDE(D4,2), GLIDE(A3,4)
};
static const STFx burst[] = {
    BELL(D5,1,0x61), GAP(1), BELL(A4,2,0x61), GLIDE(D4,2), GAP(1), BELL(A3,3,0x41)
};
static const STFx morgan[] = {
    BODY(D3,1,0x64), GLIDE(A4,1), PIN(F5,2,0x62), GLIDE(C5,1), GLIDE(A4,2),
    GLIDE(D4,3), PIN(D3,4,0x31)
};

/* Patrol transponder and two different debits. */
static const STFx clearance[] = { PIN(A4,3,0x45), GAP(2), BELL(E5,4,0x33), BELL(A5,6,0x23) };
static const STFx fine[] = { BODY(Bb3,4,0x55), GLIDE(E3,3), GAP(3), BODY(Bb2,7,0x43) };
static const STFx bribe[] = { PIN(A4,2,0x35), PIN(E4,2,0x32), GAP(3), BODY(B3,5,0x42) };
static const STFx ransom[] = { BODY(F4,3,0x55), BODY(B3,3,0x43), BODY(F3,4,0x42), GLIDE(E3,6) };
/* The two bottles give no information until DRINK commits. */
static const STFx skill[] = {
    PIN(E4,2,0x45), PIN(A4,2,0x42), BELL(C5,4,0x43), BELL(E5,7,0x44), PIN(A5,6,0x22)
};
static const STFx strange[] = {
    PIN(E4,2,0x45), PIN(A4,2,0x42), BODY(Bb4,3,0x43), GLIDE(A4,2),
    GLIDE(Bb4,2), GLIDE(F4,3), BODY(Eb4,7,0x32)
};
static const STFx assignment[] = {
    BELL(D4,3,0x45), BELL(A4,4,0x43), GAP(2), PIN(E5,6,0x42), PIN(A4,4,0x21)
};
static const STFx clue[] = { PIN(E5,3,0x34), GAP(3), PIN(F5,3,0x33), GAP(3), BELL(A5,7,0x24) };
static const STFx jackpot[] = {
    BELL(D4,3,0x63), BELL(Fs4,3,0x52), BELL(A4,3,0x43), PIN(D5,4,0x43),
    GAP(2), BELL(Fs5,4,0x42), PIN(A5,5,0x33), BELL(D5,9,0x34)
};
static const STFx failed[] = {
    BELL(D4,5,0x55), BELL(Bb3,5,0x43), BODY(A3,7,0x43), GAP(3), BODY(D3,10,0x33)
};
static const STFx singularity[] = {
    PIN(A5,2,0x54), GLIDE(E5,2), GLIDE(A4,2), GLIDE(E4,2), GLIDE(A3,3),
    GLIDE(E3,3), GAP(3), BELL(D5,5,0x42), PIN(A5,7,0x23)
};
static const STFx pod[] = {
    BODY(D3,4,0x53), GAP(2), BODY(D4,4,0x42), GAP(2), BELL(A4,4,0x43), BELL(D5,6,0x32)
};
static const STFx switch_on[] = { BELL(E4,2,0x34), PIN(B4,5,0x32) };
static const STFx switch_off[] = { PIN(B4,2,0x34), BODY(E4,5,0x32) };
/* Sign off with the launch call reversed, or resolve it in D major. */
static const STFx retire[] = {
    BELL(E5,5,0x45), BELL(A4,5,0x44), BODY(D4,9,0x44), GAP(3), PIN(A3,10,0x23)
};
static const STFx moon[] = {
    BELL(D4,4,0x56), BELL(A4,4,0x55), PIN(E5,5,0x45), BELL(Fs5,7,0x44),
    GAP(2), BELL(A5,5,0x33), BELL(D5,12,0x35)
};

typedef struct {
    const STFx *notes;
    uint8_t count, length, envelope, polynomial;
} STCue;

/* SDCC places the notes and pitch table with the next function in
 * fixed ROM. Keep the directory in bank 2 and publish only the active
 * descriptors to VBlank. An action, impact and warning fit in 18 bytes. */
static STCue chain[3];
static volatile uint8_t remaining, part, parts, index_fx;
static uint8_t active_cue;
static uint16_t last_move;
static uint8_t attached;

static void noise(uint8_t length, uint8_t envelope, uint8_t polynomial) NONBANKED {
    NR41_REG = (uint8_t)(64u - length);
    NR42_REG = envelope;
    NR43_REG = polynomial;
    NR44_REG = AUDHIGH_RESTART | AUDHIGH_LENGTH_ON;
}

static void fire_step(void) NONBANKED {
    const STCue *cue = &chain[part];
    const STFx *n;
    uint16_t pitch;
    if (index_fx == cue->count) {
        if (++part == parts) {
            NR22_REG = 0u;
            return;
        }
        ++cue;
        index_fx = 0u;
    }
    if (!index_fx && cue->length) noise(cue->length, cue->envelope, cue->polynomial);
    n = &cue->notes[index_fx++];
    if (n->pitch == R) NR22_REG = 0u;
    else {
        pitch = periods[n->pitch];
        if (n->envelope) {
            NR21_REG = n->gate & 0xc0u;
            NR22_REG = n->envelope;
            pitch |= 0x8000u;
        }
        NR23_REG = (uint8_t)pitch;
        NR24_REG = (uint8_t)(pitch >> 8);
    }
    remaining = n->gate & 63u;
}

static void tick_effect(void) NONBANKED {
    if (remaining && !--remaining) fire_step();
}

#if defined(ST_ACHIEVEMENT_REVIEW) || defined(ST_ACHIEVEMENT_UI_FIXTURE)
/* Original rising achievement fanfare, on the separate effects channel. */
static const STFx achievement[] = {
    BELL(C5,5,0x62), BELL(E5,5,0x62), BELL(G5,5,0x62), BELL(C6,14,0x64)
};
#endif

/* Hardware-length noise layers in 256 Hz ticks. */
#define CUE(n,l,e,p) {n, sizeof(n)/sizeof(STFx), l, e, p}
static const STCue cues[ST_AUDIO_CUE_COUNT] = {
    CUE(title_call,0,0,0), CUE(move,0,0,0), CUE(confirm,0,0,0), CUE(cancel,0,0,0),
    CUE(point_down,0,0,0), CUE(point_up,0,0,0), CUE(ready,0,0,0), CUE(compare,0,0,0),
    CUE(warp,60,0x53,0x55), CUE(combat,14,0x51,0x2b),
    CUE(trade,0,0,0), CUE(denied,0,0,0),
    CUE(service,19,0x32,0x3b), CUE(equip,10,0x42,0x2a),
    CUE(quest_call,0,0,0), CUE(alert,0,0,0),
    CUE(evade,40,0x43,0x65), CUE(win,48,0x63,0x66),
    CUE(loss,64,0x74,0x75), CUE(rescue,0,0,0),
    CUE(land,32,0x42,0x64), CUE(contact,0,0,0), CUE(saved,0,0,0),
    CUE(discard,28,0x33,0x54), CUE(hit,28,0x62,0x45),
    CUE(shield,12,0x31,0x19), CUE(paper,15,0x21,0x12),
    CUE(sell,0,0,0), CUE(borrow,0,0,0), CUE(repay,0,0,0),
    CUE(fuel,30,0x32,0x52), CUE(repair,9,0x42,0x3a), CUE(ship,32,0x43,0x63),
    CUE(salvage,14,0x32,0x49), CUE(track,0,0,0), CUE(untrack,0,0,0),
    CUE(hire,0,0,0), CUE(dismiss,0,0,0),
    CUE(beam,17,0x32,0x39), CUE(burst,20,0x42,0x3b), CUE(morgan,23,0x53,0x47),
    CUE(clearance,0,0,0), CUE(fine,15,0x32,0x44), CUE(bribe,0,0,0), CUE(ransom,0,0,0),
    CUE(skill,0,0,0), CUE(strange,0,0,0), CUE(assignment,0,0,0), CUE(clue,0,0,0),
    CUE(jackpot,0,0,0), CUE(failed,0,0,0), CUE(singularity,53,0x43,0x58),
    CUE(pod,13,0x43,0x4b), CUE(switch_on,0,0,0), CUE(switch_off,0,0,0),
    CUE(retire,0,0,0), CUE(moon,0,0,0)
#if defined(ST_ACHIEVEMENT_REVIEW) || defined(ST_ACHIEVEMENT_UI_FIXTURE)
    , CUE(achievement,0,0,0)
#endif
};

#include "audio_score.h"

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
    last_move = audio_now() - 12u;
    music_scene = ST_MUSIC_NONE;
    music_on = sound_on = 1u;
    enable_apu();
    restart_music();
    attached = 0u;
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

static void cue_start(uint8_t cue, uint8_t hit_cue, uint8_t paused) {
    uint8_t menu = cue >= ST_AUDIO_MOVE && cue < ST_AUDIO_WARP;
    if (!sound_on || cue >= ST_AUDIO_CUE_COUNT) return;
    if (menu && remaining && active_cue >= ST_AUDIO_WARP) return;
    if (cue == ST_AUDIO_MOVE) {
        uint16_t now = audio_now();
        if ((uint16_t)(now - last_move) < 10u) return;
        last_move = now;
    }
    /* Disarm the interrupt before replacing the descriptors. Publish
     * remaining last, once even a three-part round is ready. */
    remaining = 0u;
    active_cue = cue;
    part = 0u;
    parts = 1u;
    chain[0] = cues[cue];
    if (hit_cue) {
        chain[0].count = 3u;
        chain[1] = cues[hit_cue];
        parts = 2u;
    }
    if (paused) chain[parts++] = cues[ST_AUDIO_ALERT];
    index_fx = 0u;
    /* Sample generic keys on the next foreground tick. This lets a
     * result replace the key click, and leaves the entire VBlank
     * budget available to redraw menus at normal speed. */
    if (menu) {
        remaining = 1u;
    } else {
        if (!attached) {
            __critical { add_VBL(tick_effect); }
            attached = 1u;
        }
        fire_step();
    }
}

void st_audio_play(uint8_t cue) ST_AUDIO_BANKED {
    cue_start(cue, 0u, 0u);
    if (cue == ST_AUDIO_TITLE && music_scene == ST_MUSIC_TITLE && music_on) {
        music_clock = audio_now();
        until_step = 44u;
    }
}

void st_audio_round(uint8_t cue, uint8_t impacts, uint8_t paused) ST_AUDIO_BANKED {
    uint8_t hit_cue = (impacts & 2u) ? ST_AUDIO_HIT : (impacts & 1u) ? ST_AUDIO_SHIELD : 0u;
    if (cue != ST_AUDIO_CUE_COUNT) cue_start(cue, hit_cue, paused);
    else if (hit_cue) cue_start(hit_cue, 0u, paused);
    else if (paused) st_audio_play(ST_AUDIO_ALERT);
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
#ifdef ST_ACHIEVEMENT_REVIEW
        case ST_ENC_OUTCOME_REACTOR_ONLY:
#endif
        case ST_ENC_OUTCOME_SEIZED: cue=ST_AUDIO_FINE; break;
        case ST_ENC_OUTCOME_SURRENDERED:
        case ST_ENC_OUTCOME_ARRESTED:
        case ST_ENC_OUTCOME_ARTIFACT_LOST:
        case ST_ENC_OUTCOME_LITTERING: cue=ST_AUDIO_ALERT; break;
        case ST_ENC_OUTCOME_BLACKMAIL: cue=ST_AUDIO_RANSOM; break;
        case ST_ENC_OUTCOME_BRIBED: cue=ST_AUDIO_BRIBE; break;
        case ST_ENC_OUTCOME_TRADED: cue=action==ST_ENC_ACTION_SELL?ST_AUDIO_SELL:ST_AUDIO_TRADE; break;
        case ST_ENC_OUTCOME_SALVAGED:
        case ST_ENC_OUTCOME_BOARDED: cue=ST_AUDIO_SALVAGE; break;
        case ST_ENC_OUTCOME_JETTISONED: cue=ST_AUDIO_DISCARD; break;
        case ST_ENC_OUTCOME_TRAINED:
        case ST_ENC_OUTCOME_TONIC_GOOD: cue=ST_AUDIO_SKILL; break;
        case ST_ENC_OUTCOME_TONIC_OLD: cue=ST_AUDIO_STRANGE; break;
        case ST_ENC_OUTCOME_CLEARED: cue=ST_AUDIO_CLEARANCE; break;
        default:
            if(action==ST_ENC_ACTION_ATTACK)cue=ST_AUDIO_COMBAT;
            else if(action==ST_ENC_ACTION_FLEE)cue=ST_AUDIO_EVADE;
            else return;
    }
    st_audio_play(cue);
}

void st_audio_quest(uint8_t event, uint8_t result) ST_AUDIO_BANKED {
    uint8_t cue;
    if(result!=ST_TRADE_OK)cue=ST_AUDIO_DENIED;
    else switch(event) {
        case ST_EVENT_INVASION_FAILED: case ST_EVENT_EXPERIMENT_FAILED:
        case ST_EVENT_WILD_LEAVE: cue=ST_AUDIO_FAILED; break;
        case ST_EVENT_LOTTERY: cue=ST_AUDIO_JACKPOT; break;
        case ST_EVENT_SKILL: cue=ST_AUDIO_SKILL; break;
        case ST_EVENT_DRAGONFLY_CLUE: cue=ST_AUDIO_CLUE; break;
        case ST_EVENT_CARGO: case ST_EVENT_COMPACTOR: case ST_EVENT_MORGAN_LASER:
        case ST_EVENT_LIGHTNING_SHIELD: case ST_EVENT_HULL_UPGRADE: cue=ST_AUDIO_EQUIP; break;
        case ST_EVENT_TRIBBLE_BUY: cue=ST_AUDIO_TRADE; break;
        case ST_EVENT_TRIBBLE_SELL: cue=ST_AUDIO_SELL; break;
        case ST_EVENT_MEDICINE_PICKUP: case ST_EVENT_ARTIFACT_PICKUP:
        case ST_EVENT_JAREK_PICKUP: case ST_EVENT_WILD_PICKUP: case ST_EVENT_REACTOR_PICKUP:
        case ST_EVENT_MONSTER_OFFER: case ST_EVENT_DRAGONFLY_OFFER: case ST_EVENT_SCARAB_OFFER:
        case ST_EVENT_INVASION_WARNING: case ST_EVENT_EXPERIMENT_OFFER: cue=ST_AUDIO_ASSIGNMENT; break;
        default: cue=ST_AUDIO_QUEST; break;
    }
    st_audio_play(cue);
}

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
        /* A wave length of 256 ticks lasts about 60 frames, but a tied
         * note can run for 96. Reload the counter at each tie without
         * retriggering the waveform. A stalled player still times out. */
        if (key == H) {
            NR31_REG = 0u;
        } else {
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
    /* Long results keep time through blocking saves and screen changes.
     * Detach in the foreground, never from inside the interrupt list. */
    if (attached && !remaining) {
        __critical { remove_VBL(tick_effect); }
        attached = 0u;
    }
    if (!attached) tick_effect();
    if (!sound_on || !music_on || music_scene == ST_MUSIC_NONE) return;
    now = audio_now();
    /* A committed ending gets a short solo before its downbeat.
     * Restoring the same screen from SRAM plays only the theme. */
    if (remaining && music_scene >= ST_MUSIC_VICTORY &&
        (active_cue == ST_AUDIO_MOON || active_cue == ST_AUDIO_RETIRE || active_cue == ST_AUDIO_LOSS)) {
        music_clock = now;
        return;
    }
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
