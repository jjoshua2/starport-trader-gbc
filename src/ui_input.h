/* Controller repeat and proposed-quantity helpers; no game-state writes.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ST_UI_INPUT_H
#define ST_UI_INPUT_H
#include <stdint.h>

typedef struct {
    uint8_t last_keys, elapsed, countdown;
} STUIInput;

/* Keep the physical edge history when disarming at a screen transition. */
static inline void st_ui_disarm(STUIInput *input){
    input->countdown=0u;
    input->elapsed=0u;
}

/* One call per sampled VBlank. Never catch up missed frames after a redraw.
 * Only a lone, explicitly allowed direction can repeat. Any chord or action
 * disarms repetition until a fresh directional edge; action edges are unchanged.
 */
static inline uint8_t st_ui_input(STUIInput *input,uint8_t keys,uint8_t allowed){
    uint8_t hit=(uint8_t)(keys & (uint8_t)~input->last_keys);
    input->last_keys=keys;
    if(!keys || (keys & allowed)!=keys || (keys & (uint8_t)(keys-1u))){
        st_ui_disarm(input);
        return hit;
    }
    if(hit){
        input->elapsed=0u;
        input->countdown=18u;
        return hit;
    }
    if(!input->countdown)return 0u;
    if(input->elapsed<60u)++input->elapsed;
    if(--input->countdown)return 0u;
    input->countdown=input->elapsed>=60u?3u:6u;
    return keys;
}

/* A lone START edge in an eligible landed career arms a two-second gesture.
 * Count sampled VBlanks, not repeats or elapsed work during redraw.
 * A short release dispatches the usual context action; a chord cancels; completed/cancelled
 * gestures consume all input until every held key is released. */
#define ST_PORT_EXIT_HOLD_FRAMES 120u
#define ST_PORT_EXIT_BLOCKED 255u
enum { ST_PORT_START_PASS, ST_PORT_START_WAIT, ST_PORT_START_TAP, ST_PORT_START_EXIT };
static inline uint8_t st_ui_hold_action(uint8_t *held,uint8_t keys,uint8_t hit,
                                       uint8_t eligible,uint8_t start,uint8_t frames){
    if(*held==ST_PORT_EXIT_BLOCKED){
        if(!keys)*held=0u;
        return ST_PORT_START_WAIT;
    }
    if(*held){
        if(!eligible || (keys && keys!=start)){
            *held=keys?ST_PORT_EXIT_BLOCKED:0u;
            return ST_PORT_START_WAIT;
        }
        if(!keys){*held=0u;return ST_PORT_START_TAP;}
        if(++*held>=frames){
            *held=ST_PORT_EXIT_BLOCKED;
            return ST_PORT_START_EXIT;
        }
        return ST_PORT_START_WAIT;
    }
    if(eligible && (hit&start)){
        *held=keys==start?1u:ST_PORT_EXIT_BLOCKED;
        return ST_PORT_START_WAIT;
    }
    return ST_PORT_START_PASS;
}

static inline uint8_t st_ui_port_start(uint8_t *held,uint8_t keys,uint8_t hit,
                                       uint8_t eligible,uint8_t start){
    return st_ui_hold_action(held,keys,hit,eligible,start,ST_PORT_EXIT_HOLD_FRAMES);
}
#define ST_MARKET_PROFIT_HOLD_FRAMES 24u
/* Tap keeps the existing Select action; a deliberate hold toggles a
 * read-only market display. Chords cancel, and release cannot dump. */
static inline uint8_t st_ui_market_select(uint8_t *held,uint8_t keys,uint8_t hit,
                                       uint8_t eligible,uint8_t select){
    return st_ui_hold_action(held,keys,hit,eligible,select,ST_MARKET_PROFIT_HOLD_FRAMES);
}

/* Clamp before and after adjusting. Zero is possible only with no legal trade. */
static inline uint8_t st_ui_quantity(uint8_t quantity,uint8_t limit,int8_t delta){
    int16_t proposed;
    if(!limit)return 0u;
    if(quantity>limit)quantity=limit;
    proposed=(int16_t)quantity+delta;
    if(proposed<1)return 1u;
    if(proposed>limit)return limit;
    return (uint8_t)proposed;
}
static inline uint8_t st_ui_quantity_toggle_max(uint8_t quantity,uint8_t limit){
    if(!limit)return 0u;
    return quantity==limit?1u:limit;
}
/* Exact 32-bit amount editing without signed conversions or overflow. */
static inline uint32_t st_ui_amount(uint32_t value,uint32_t limit,uint32_t step,uint8_t up){
    if(value>limit)value=limit;
    if(up)return step>limit-value?limit:value+step;
    return step>value?0UL:value-step;
}
#endif
