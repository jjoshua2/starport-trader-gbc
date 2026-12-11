/* Gameplay stages around Pieter Spronck's Space Trader 1.2.2 combat.
 * Original fight order and scoring: Src/Encounter.c ExecuteAction,
 * original fighter/pilot formulas in encounter_rules.c; GPL-2.0-or-later.
 * Incomplete: no surrender, plunder, inspections, diplomacy, escape pods,
 * reputation-driven preflight AI or legendary/quest ships yet.
 */
#ifdef __SDCC
#pragma bank 3
#endif
#include "encounter_session.h"
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#define ST_PATROL_RANGE(n) st_lab_patrol_range(n)
#elif defined(ST_ACHIEVEMENT_REVIEW)
#include "scenario_rules.h"
#define ST_PATROL_RANGE(n) (scenario==ST_RULE_POLICE?(n)/2u:(n))
#else
#define ST_PATROL_RANGE(n) (n)
#endif
#include <string.h>

static STAttackRules attack_rule(uint8_t difficulty,uint8_t is_player,
                                 uint8_t fleeing,uint8_t reactor_active){
    STAttackRules rule;
    rule.difficulty=difficulty;
    rule.defender_is_player=is_player;
    rule.defender_fleeing=fleeing;
    rule.player_reactor_active=reactor_active;
    rule.player_scarab_upgrade=0;
    return rule;
}
uint8_t st_enc_session_start(STEncounterSession *session,
                            const STEncounterShip *player,
                            const STOpponentParams *params,
                            STEncounterRoll roll,void *rng) ST_SESSION_BANKED {
    if(!session || !player || !params || !roll)return 0;
    if(params->difficulty>ST_ENC_IMPOSSIBLE || params->kind==ST_ENC_NONE)
       return 0;
    memset(session,0,sizeof(*session));
    if(!st_enc_generate_opponent(&session->opponent,params,roll,rng))return 0;
    session->player=*player;
    session->phase=ST_ENC_ACTIVE;
    session->difficulty=params->difficulty;
    session->police_record=params->police_record;
    session->hostile=params->kind==ST_ENC_PIRATE || params->kind==ST_ENC_MANTIS;
    return 1;
}
static uint8_t opponent_cloaked(const STEncounterSession *s){
    uint8_t i;
    for(i=0;i<ST_SLOTS;i++)
        if(s->opponent.gadget[i]==ST_GADGET_CLOAKING &&
           s->opponent.ship.engineer>s->player.engineer)return 1u;
    return 0u;
}
uint8_t st_enc_session_civilian(STEncounterSession *s,uint16_t reputation,
    uint8_t player_cloak,STEncounterRoll roll,void *rng) ST_SESSION_BANKED {
    uint8_t type=s->opponent.ship.ship_type,hidden=opponent_cloaked(s);
    s->hostile=0u;s->opponent_fleeing=0u;
    if(s->opponent.kind==ST_ENC_MANTIS){s->hostile=1u;return 1u;}
    if(!(player_cloak && s->player.engineer>s->opponent.ship.engineer)){
        if(s->opponent.kind==ST_ENC_PIRATE){
            if(type>=7u || roll(rng,1500u)>(uint32_t)reputation*4UL/(1u+type) ||
               type>s->player.ship_type)s->hostile=1u;
            else s->opponent_fleeing=1u;
        }else if(s->opponent.kind==ST_ENC_TRADER && s->police_record<=-10 &&
                 roll(rng,1500u)<=(uint32_t)reputation*10UL/(1u+type) && !hidden)
            s->opponent_fleeing=1u;
    }
    return (uint8_t)(s->hostile || !hidden);
}
uint8_t st_enc_session_patrol(STEncounterSession *s,uint16_t reputation,
    uint8_t player_cloak,uint8_t *inspected,STEncounterRoll roll,void *rng) ST_SESSION_BANKED {
#ifdef ST_ACHIEVEMENT_REVIEW
    return st_enc_session_patrol_rule(s,reputation,player_cloak,inspected,roll,rng,ST_RULE_CLASSIC);
}
uint8_t st_enc_session_patrol_rule(STEncounterSession *s,uint16_t reputation,
    uint8_t player_cloak,uint8_t *inspected,STEncounterRoll roll,void *rng,uint8_t scenario) ST_SESSION_BANKED {
#endif
    uint8_t enemy_cloak=opponent_cloaked(s);
    /* Traveler.c: a cloak works only against a weaker engineer.
     * An unarmed patrol's tentative disposition in Palm is overwritten by
     * the subsequent reputation check, so use the effective final posture. */
    s->hostile=0u;s->opponent_fleeing=0u;s->police_pass=1u;
    if(!(player_cloak && s->player.engineer>s->opponent.ship.engineer)){
        if(s->police_record< -5){
            if(reputation<40u || roll(rng,1500u)>reputation/(1u+s->opponent.ship.ship_type))
                s->hostile=1u;
            else if(!enemy_cloak){
                if(s->opponent.ship.ship_type>s->player.ship_type)s->hostile=1u;
                else s->opponent_fleeing=1u;
            }
        }else if((s->police_record<0 && !*inspected) ||
                 (s->police_record<5 && roll(rng,ST_PATROL_RANGE((uint16_t)(12u-s->difficulty)))==0u && !*inspected) ||
                 (s->police_record>=5 && roll(rng,ST_PATROL_RANGE(40u))==1u && !*inspected)){
            s->police_pass=0u;*inspected=1u;
        }
    }
    return (uint8_t)(s->hostile || s->opponent_fleeing || !s->police_pass || !enemy_cloak);
}
static uint8_t below_fraction(uint16_t hull,uint16_t before,uint8_t num,uint8_t den){
    return hull<(uint16_t)((uint32_t)before*num/den);
}
void st_enc_session_react(STEncounterSession *s,uint16_t player_before,
    uint16_t opponent_before,STEncounterRoll roll,void *rng) ST_SESSION_BANKED {
    uint8_t flee=0u,surrender=0u,kind=s->opponent.kind;
    uint16_t hull=s->opponent.ship.hull,player=s->player.hull;
    if(s->phase!=ST_ENC_ACTIVE || hull>=opponent_before)return;
    if(kind==ST_ENC_POLICE){
        if(below_fraction(hull,opponent_before,1u,2u) &&
           (!below_fraction(player,player_before,1u,2u) || roll(rng,10u)>5u))flee=1u;
    }else if(kind==ST_ENC_PIRATE){
        if(below_fraction(hull,opponent_before,2u,3u)){
            if(below_fraction(player,player_before,2u,3u)){
                if(roll(rng,10u)>3u)flee=1u;
            }else{
                flee=1u;
                if(roll(rng,10u)>8u && s->opponent.ship.ship_type<ST_BUYABLE_SHIPS)surrender=1u;
            }
        }
    }else if(kind==ST_ENC_TRADER){
        if(below_fraction(hull,opponent_before,2u,3u)){
            flee=1u;surrender=(uint8_t)(roll(rng,10u)>3u);
        }else if(below_fraction(hull,opponent_before,9u,10u)){
            if(below_fraction(player,player_before,2u,3u))flee=(uint8_t)(roll(rng,10u)>7u);
            else if(below_fraction(player,player_before,9u,10u))flee=(uint8_t)(roll(rng,10u)>3u);
            else flee=1u;
        }
    }
    if(flee){s->opponent_fleeing=1u;s->opponent_surrendered=surrender;}
}
/* Palm Encounter.c attack control: each shot at police costs record,
 * but a neutral trader's first provocation alone incurs the attack penalty.
 * Call before a trader decides whether to flee, so an unarmed trader
 * does not evade the first-attack penalty by immediately changing posture. */
void st_enc_session_note_attack(STEncounterSession *s) ST_SESSION_BANKED {
    if(s->phase!=ST_ENC_ACTIVE)return;
    if(s->opponent.kind==ST_ENC_POLICE){
        if(s->police_record> -10)s->police_record=-10;
        s->police_record=s->police_record<INT16_MIN+3?INT16_MIN:(int16_t)(s->police_record-3);
    }else if(s->opponent.kind==ST_ENC_TRADER && !s->hostile && !s->opponent_fleeing){
        if(s->police_record>=0)s->police_record=-5;
        else s->police_record=s->police_record<INT16_MIN+2?INT16_MIN:(int16_t)(s->police_record-2);
    }
    s->provoked=1u;s->hostile=1u;
}
void st_enc_session_step_reactor(STEncounterSession *s,uint8_t action,STEncounterTurn *out,
                         STEncounterRoll roll,void *rng,uint8_t reactor_active) ST_SESSION_BANKED {
    uint16_t hull_before,opponent_before;
    STAttackResult a;
    uint8_t difficulty;
    if(!out)return;
    memset(out,0,sizeof(*out));
    if(!s || !roll){out->phase=ST_ENC_ACTIVE;return;}
    out->phase=s->phase;
    if(s->phase!=ST_ENC_ACTIVE || action>ST_ENC_ACTION_ATTACK)return;
    if(action==ST_ENC_ACTION_ATTACK && !st_enc_total_weapons(s->player.weapon,-1,-1))return;
    if(action==ST_ENC_ACTION_IGNORE){
        if(s->opponent_surrendered || (s->hostile && !s->opponent_fleeing))return;
        s->phase=ST_ENC_IGNORED;
        out->accepted=1;out->phase=s->phase;
        return;
    }
    if(action==ST_ENC_ACTION_ATTACK)st_enc_session_note_attack(s);
    out->accepted=1;
    difficulty=s->difficulty;
    hull_before=s->player.hull;
    opponent_before=s->opponent.ship.hull;
    if(s->hostile && !s->opponent_fleeing){
        a=st_enc_attack(&s->opponent.ship,&s->player,
                         attack_rule(difficulty,1u,action==ST_ENC_ACTION_FLEE,reactor_active),
                         roll,rng);
        out->player_shield_damage=a.shield_damage;
        out->player_hull_damage=a.hull_damage;
    }
    /* Palm ExecuteAction fires both volleys before checking destruction. */
    if(action==ST_ENC_ACTION_ATTACK){
        a=st_enc_attack(&s->player,&s->opponent.ship,
                        attack_rule(difficulty,0u,(uint8_t)(s->opponent_fleeing && !s->opponent_surrendered),0u),roll,rng);
        out->enemy_shield_damage=a.shield_damage;
        out->enemy_hull_damage=a.hull_damage;
    }
    if(!s->player.hull && !s->opponent.ship.hull)s->phase=ST_ENC_BOTH_LOST;
    else if(!s->opponent.ship.hull){
        s->phase=ST_ENC_WON;
        s->reputation_gain=(int16_t)(s->reputation_gain+
                         1+(s->opponent.ship.ship_type>>1));
        if(s->opponent.kind==ST_ENC_PIRATE){
            /* Palm's bounty dialog already requires a non-criminal record.
             * Apply that same eligibility to the actual payment. The kill
             * still improves the record even when no bounty is awarded. */
            if(s->police_record>=-5)
                s->reward_credits=st_enc_opponent_bounty(&s->opponent);
            if(s->police_record<INT16_MAX)++s->police_record;
        }else if(s->opponent.kind==ST_ENC_MONSTER || s->opponent.kind==ST_ENC_DRAGONFLY || s->opponent.kind==ST_ENC_SCARAB){
            /* Quest reward is claimed at port, not an ordinary pirate bounty. */
            if(s->police_record<INT16_MAX)++s->police_record;
        }else if(s->opponent.kind==ST_ENC_TRADER)
            s->police_record=s->police_record<INT16_MIN+4?INT16_MIN:(int16_t)(s->police_record-4);
        else if(s->opponent.kind==ST_ENC_POLICE)
            s->police_record=s->police_record<INT16_MIN+6?INT16_MIN:(int16_t)(s->police_record-6);
    }else if(!s->player.hull)s->phase=ST_ENC_LOST;
    else if(action==ST_ENC_ACTION_FLEE){
        if(difficulty==0)s->phase=ST_ENC_ESCAPED;
        else{
            uint16_t enemy=roll(rng,s->opponent.ship.pilot ? s->opponent.ship.pilot : 1u);
            uint16_t player=roll(rng,7u);
            if(st_enc_player_escapes(difficulty,s->player.pilot,s->opponent.ship.pilot,player,enemy))
                s->phase=ST_ENC_ESCAPED;
        }
    }else if(s->opponent_fleeing){
        uint16_t enemy=roll(rng,(uint16_t)(7u+s->opponent.ship.pilot/3u));
        uint16_t player=roll(rng,s->player.pilot ? s->player.pilot : 1u);
        if(st_enc_opponent_escapes(s->player.pilot,s->opponent.ship.pilot,player,enemy))
            s->phase=ST_ENC_OPPONENT_ESCAPED;
    }

    st_enc_session_react(s,hull_before,opponent_before,roll,rng);
    if(s->rounds<255u)++s->rounds;
    out->phase=s->phase;
    out->reward_credits=s->phase==ST_ENC_WON ? s->reward_credits : 0;
    return;
}

void st_enc_session_step(STEncounterSession *s,uint8_t action,STEncounterTurn *out,
                         STEncounterRoll roll,void *rng) ST_SESSION_BANKED {
    st_enc_session_step_reactor(s,action,out,roll,rng,0u);
}
