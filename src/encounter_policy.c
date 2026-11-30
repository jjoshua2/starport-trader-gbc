/* Controller-independent encounter confirmation policy. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 9
#endif
#include "game.h"
#include "cargo_quests.h"

/* B uses an offered non-aggressive exit; never roll to flee a fleeing foe
 * or silently skip a surrender where only Board/Attack are offered. */
uint8_t st_game_encounter_back_action(const uint8_t actions[4],uint8_t count) ST_ENC_GAME_BANKED {
    uint8_t i;
    for(i=0u;i<count;i++)
        if(actions[i]==ST_ENC_ACTION_IGNORE || actions[i]==ST_ENC_ACTION_FLEE)return actions[i];
    return ST_ENC_ACTION_NO_SHORTCUT;
}

/* Original Encounter.c attack/flee/bribe warnings. A single confirmation
 * replaces multiple consecutive Palm dialogs; never mutate state to ask. */
uint8_t st_game_encounter_needs_confirmation(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    const STEncounterSession *s=&g->encounter.session;
    uint8_t kind=g->encounter.kind,inspection;
    if(!g->encounter.active || s->phase!=ST_ENC_ACTIVE)return 0u;
    inspection=(uint8_t)(kind==ST_ENC_POLICE && !s->hostile && !s->opponent_fleeing && !s->police_pass);
    if(action==ST_ENC_ACTION_BRIBE)return st_game_encounter_bribe(g)!=0u;
    if(action==ST_ENC_ACTION_ATTACK){
        if((kind==ST_ENC_POLICE || kind==ST_ENC_CUSTOMS) && g->police_score> -10)return 1u;
        if(inspection && !(g->cargo[ST_GOOD_BLASTERS] || g->cargo[ST_GOOD_CRYSTALS]))return 1u;
        if(kind==ST_ENC_TRADER && !s->hostile && !s->opponent_fleeing && g->police_score>=0)return 1u;
        if(kind>=ST_ENC_AHAB && kind<=ST_ENC_HUIE && !s->hostile)return 1u;
    }
    if(action==ST_ENC_ACTION_FLEE){
        if(kind==ST_ENC_CUSTOMS && !s->hostile)return 1u;
        if(inspection && !(g->cargo[ST_GOOD_BLASTERS] || g->cargo[ST_GOOD_CRYSTALS]) && g->wild.status!=1u && !st_reactor_active(g))return 1u;
    }
    return 0u;
}

/* Palm Continuous/AutoAttack/AutoFlee, Encounter.c ExecuteAction and
 * EncounterFormHandleEvent. The GBC pauses at a changed enemy posture
 * (including ordinary flight), and at one-quarter hull, to let the player
 * reconsider. This is UI policy only: manual actions retain the exact rules.
 */
uint8_t st_game_encounter_can_repeat(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    const STEncounterSession *s=&g->encounter.session;
    if(!(g->preferences&ST_PREF_CONTINUOUS) || !g->encounter.active || g->game_over ||
       s->phase!=ST_ENC_ACTIVE || !s->hostile || s->opponent_fleeing ||
       s->opponent_surrendered || !s->opponent.ship.hull ||
       g->hull<=st_game_hull_max(g)/4u)return 0u;
    if(action!=ST_ENC_ACTION_ATTACK && action!=ST_ENC_ACTION_FLEE)return 0u;
    if(action==ST_ENC_ACTION_ATTACK &&
       !st_enc_total_weapons(s->player.weapon,-1,-1))return 0u;
    return !st_game_encounter_needs_confirmation(g,action);
}

/* Fixed reveal cadence. Medium provides 30 visible frames plus a
 * scanout/input guard; Fast is an explicit shorter-window opt-in. */
uint8_t st_game_auto_period(const STGame *g) ST_ENC_GAME_BANKED {
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    return speed==ST_PREF_SPEED_FAST?24u:speed==ST_PREF_SPEED_SLOW?60u:32u;
}
void st_game_cycle_auto_speed(STGame *g,uint8_t forward) ST_ENC_GAME_BANKED {
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    /* Display order Slow, Medium, Fast. */
    if(forward)speed=speed==ST_PREF_SPEED_SLOW?0u:speed==0u?ST_PREF_SPEED_FAST:ST_PREF_SPEED_SLOW;
    else speed=speed==ST_PREF_SPEED_FAST?0u:speed==0u?ST_PREF_SPEED_SLOW:ST_PREF_SPEED_FAST;
    g->preferences=(uint16_t)((g->preferences&~ST_PREF_SPEED_MASK)|speed);
}
