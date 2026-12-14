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

uint8_t st_game_encounter_action_index(const uint8_t actions[4],uint8_t count,uint8_t action) ST_ENC_GAME_BANKED {
    uint8_t i;
    for(i=0u;i<count;i++)if(actions[i]==action)return i;
    return ST_ENC_ACTION_NO_SHORTCUT;
}
/* After an ordinary still-fighting round retain the explicit action.
 * Changed enemy posture should instead focus the first (pass/board) choice. */
uint8_t st_game_encounter_round_focus(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    uint8_t actions[4],count,index,good=0u;
    const STEncounterSession *s=&g->encounter.session;
    if(!g->encounter.active || g->game_over || s->phase!=ST_ENC_ACTIVE ||
       !s->hostile || s->opponent_fleeing || s->opponent_surrendered)return 0u;
    count=st_game_encounter_options(g,actions,&good);
    index=st_game_encounter_action_index(actions,count,action);
    return index==ST_ENC_ACTION_NO_SHORTCUT?0u:index;
}

/* Original Encounter.c action warnings. A single confirmation
 * replaces multiple consecutive Palm dialogs; never mutate state to ask. */
uint8_t st_game_encounter_needs_confirmation(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    const STEncounterSession *s=&g->encounter.session;
    uint8_t kind=g->encounter.kind,inspection;
    if(s->phase!=ST_ENC_ACTIVE || st_game_encounter_action_status(g,action)!=ST_ENC_READY)return 0u;
    inspection=(uint8_t)(kind==ST_ENC_POLICE && !s->hostile && !s->opponent_fleeing && !s->police_pass);
    if(action==ST_ENC_ACTION_SURRENDER)return st_game_encounter_can_surrender(g);
    if(action==ST_ENC_ACTION_MEET)return kind>=ST_ENC_AHAB && kind<=ST_ENC_HUIE && !s->hostile;
    if(action==ST_ENC_ACTION_INSPECT)
        return inspection && (g->cargo[ST_GOOD_BLASTERS] || g->cargo[ST_GOOD_CRYSTALS] ||
                              g->wild.status==1u || st_reactor_active(g));
    if(action==ST_ENC_ACTION_YIELD){
        if(kind==ST_ENC_CUSTOMS && !s->hostile)return 1u;
        return (kind==ST_ENC_POLICE || kind==ST_ENC_CUSTOMS) && s->hostile &&
               !s->opponent_fleeing && g->police_score> -70;
    }
    if(action==ST_ENC_ACTION_GIVE_ARTIFACT)
        return kind==ST_ENC_MANTIS && s->hostile && !s->opponent_fleeing && g->campaign.artifact;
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

/* Observable UI policy: never consult a future outcome, enemy damage
 * capacity, or RNG. All arithmetic uses the player's actual known state. */
uint8_t st_game_auto_hull_percent(const STGame *g) ST_ENC_GAME_BANKED {
    static const uint8_t values[]={35u,15u,25u,50u};
    return values[g->combat_options&ST_COMBAT_HULL_MASK];
}
uint16_t st_game_shield_total(const STGame *g,uint8_t capacity) ST_ENC_GAME_BANKED {
    uint8_t i;
    uint16_t total=0u;
    for(i=0u;i<ST_SLOTS;i++){
        int8_t shield=g->shield[i];
        if(shield>=0 && shield<(int8_t)ST_SHIELDS)
            total+=capacity?st_shields[shield].power:g->shield_strength[i];
    }
    return total;
}
static uint8_t low_hull(const STGame *g){
    return (uint32_t)g->hull*100u <=
        (uint32_t)st_game_hull_max(g)*st_game_auto_hull_percent(g);
}
uint8_t st_game_auto_pause(const STGame *g,uint16_t before_hull,uint16_t before_shields) ST_ENC_GAME_BANKED {
    if(low_hull(g))return ST_AUTO_PAUSE_HULL;
    if(!(g->combat_options&ST_COMBAT_NO_SHIELD_STOP) &&
       before_shields && !st_game_shield_total(g,0u))return ST_AUTO_PAUSE_SHIELD;
    if(!(g->combat_options&ST_COMBAT_NO_HEAVY_STOP) &&
       before_hull>g->hull &&
       (uint32_t)(before_hull-g->hull)*4u>=st_game_hull_max(g))
        return ST_AUTO_PAUSE_HEAVY;
    return ST_AUTO_PAUSE_NONE;
}
void st_game_combat_preset(STGame *g,uint8_t preset) ST_ENC_GAME_BANKED {
    /* Cautious/Balanced/Aggressive change only these UI preferences,
     * not the player's opt-in bit or any other flight option. */
    if(preset>2u)return;
    g->preferences&=(uint16_t)~ST_PREF_SPEED_MASK;
    g->combat_options=ST_COMBAT_HULL_35;
    if(preset==0u){g->preferences|=ST_PREF_SPEED_SLOW;g->combat_options=ST_COMBAT_HULL_50;}
    else if(preset==2u){g->preferences|=ST_PREF_SPEED_FAST;
        g->combat_options=ST_COMBAT_HULL_15|ST_COMBAT_NO_SHIELD_STOP|ST_COMBAT_NO_HEAVY_STOP;}
}

/* Palm Continuous/AutoAttack/AutoFlee. Pause for changed enemy posture,
 * configured hull threshold and the existing confirmation rules.
 * Manual actions retain exact original gameplay. */
uint8_t st_game_encounter_can_repeat(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    const STEncounterSession *s=&g->encounter.session;
    if(!(g->preferences&ST_PREF_CONTINUOUS) || !g->encounter.active || g->game_over ||
       s->phase!=ST_ENC_ACTIVE || !s->hostile || s->opponent_fleeing ||
       s->opponent_surrendered || !s->opponent.ship.hull ||
       low_hull(g))return 0u;
    if(action!=ST_ENC_ACTION_ATTACK && action!=ST_ENC_ACTION_FLEE)return 0u;
    if(st_game_encounter_action_status(g,action)!=ST_ENC_READY)return 0u;
    return !st_game_encounter_needs_confirmation(g,action);
}

/* RAM-only combat: four, two or 1.33 rounds per second at nominal 60Hz. */
uint8_t st_game_auto_period(const STGame *g) ST_ENC_GAME_BANKED {
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    return speed==ST_PREF_SPEED_FAST?ST_AUTO_FAST_FRAMES:speed==ST_PREF_SPEED_SLOW?45u:30u;
}
void st_game_cycle_auto_speed(STGame *g,uint8_t forward) ST_ENC_GAME_BANKED {
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    /* Display order Slow, Medium, Fast. */
    if(forward)speed=speed==ST_PREF_SPEED_SLOW?0u:speed==0u?ST_PREF_SPEED_FAST:ST_PREF_SPEED_SLOW;
    else speed=speed==ST_PREF_SPEED_FAST?0u:speed==0u?ST_PREF_SPEED_SLOW:ST_PREF_SPEED_FAST;
    g->preferences=(uint16_t)((g->preferences&~ST_PREF_SPEED_MASK)|speed);
}
