/* Original encounter probability and combat calculations from:
 * Space Trader 1.2.2 Src/Traveler.c, Src/Encounter.c and Src/spacetrader.h.
 * Copyright (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * RNG is injected. Screens, missions and opponents are deliberately separate.
 */
#ifdef __SDCC
#pragma bank 2
#endif
#include "encounter_rules.h"

static const uint8_t weapon_power[ST_ENC_MAX_WEAPONS]={15,25,35,85};

uint16_t st_enc_total_weapons(const int8_t ids[ST_ENC_SLOTS],int8_t minimum,int8_t maximum) ST_ENC_BANKED {
    uint8_t i;uint16_t strength=0;
    for(i=0;i<ST_ENC_SLOTS;i++){
        int8_t id=ids[i];
        if(id<0)break; /* same packed-slot semantics as original TotalWeapons */
        if(id>=ST_ENC_MAX_WEAPONS)continue;
        if((minimum>=0 && id<minimum)||(maximum>=0 && id>maximum))continue;
        strength=(uint16_t)(strength+weapon_power[(uint8_t)id]);
    }
    return strength;
}
uint8_t st_enc_roll_kind(uint8_t die,uint8_t difficulty,uint8_t is_flea,uint8_t raided,
                         uint8_t pirate_strength,uint8_t police_strength,uint8_t trader_strength,
                         int16_t police_record) ST_ENC_BANKED {
    uint16_t roll,police_multiplier,total;
    if(difficulty>ST_ENC_IMPOSSIBLE || die >= (uint8_t)(44-2*difficulty))return ST_ENC_NONE;
    roll=is_flea?(uint16_t)die*2u:die;
    police_multiplier= police_record < -70 ? 3u:(police_record < -30 ? 2u:1u);
    total=pirate_strength;
    if(!raided && roll<total)return ST_ENC_PIRATE;
    total=(uint16_t)(total+(uint16_t)police_strength*police_multiplier);
    if(roll<total)return ST_ENC_POLICE;
    total=(uint16_t)(total+trader_strength);
    if(roll<total)return ST_ENC_TRADER;
    return ST_ENC_NONE;
}
uint8_t st_enc_player_escapes(uint8_t difficulty,uint8_t player_pilot,uint8_t opponent_pilot,
                             uint16_t die7,uint16_t die_opponent) ST_ENC_BANKED {
    if(difficulty==ST_ENC_BEGINNER)return 1;
    if(difficulty>ST_ENC_IMPOSSIBLE || die7>=7u || !opponent_pilot ||
       die_opponent>=opponent_pilot)return 0;
    return ((die7+player_pilot/3u)*2u)>=
           (die_opponent*(2u+difficulty));
}
uint8_t st_enc_opponent_escapes(uint8_t player_pilot,uint8_t opponent_pilot,
                               uint16_t die_player,uint16_t die_opponent) ST_ENC_BANKED {
    if(!player_pilot || die_player>=player_pilot ||
       die_opponent>=(7u+opponent_pilot/3u))return 0;
    return die_player*4u <= die_opponent*2u;
}
uint16_t st_enc_bounty(uint32_t ship_value) ST_ENC_BANKED {
    uint32_t bounty=((ship_value/200u)/25u)*25u;
    if(bounty<25u)bounty=25u;
    if(bounty>2500u)bounty=2500u;
    return (uint16_t)bounty;
}
uint8_t st_enc_scoop_good(uint8_t difficulty,STEncounterRoll roll,void *state) ST_ENC_BANKED {
    uint8_t good;
    if(!roll || difficulty>ST_ENC_IMPOSSIBLE)return ST_ENC_NO_SCOOP;
    if(difficulty>=ST_ENC_NORMAL && roll(state,difficulty)!=1u)return ST_ENC_NO_SCOOP;
    good=(uint8_t)roll(state,10u);
    if(good>=5u)good=(uint8_t)roll(state,10u);
    return good;
}
STAttackResult st_enc_attack(const STEncounterShip *attacker,STEncounterShip *defender,
                            STAttackRules rules,STEncounterRoll roll,void *state) ST_ENC_BANKED {
    STAttackResult out={0,0,0,0};
    uint16_t strength,range,shield_hit,defending_max,attack_roll,defense_roll;
    uint32_t damage;
    uint8_t i,cap_divisor;
    if(!attacker || !defender || !roll || rules.difficulty>ST_ENC_IMPOSSIBLE)
        return out;
    if(rules.difficulty==ST_ENC_BEGINNER && rules.defender_is_player &&
       rules.defender_fleeing)return out;
    range=(uint16_t)attacker->fighter + defender->ship_size;
    if(!range)return out;
    /* Original attack hit check calls both RNG draws, even with zero weapons. */
    attack_roll=roll(state,range);
    defense_roll=roll(state,(uint16_t)(5u+(defender->pilot>>1u)));
    if(attack_roll<(uint16_t)(rules.defender_fleeing?2u:1u)*defense_roll)
        return out;
    strength=st_enc_total_weapons(attacker->weapon,-1,-1);
    if(defender->ship_type==ST_ENC_SCARAB_TYPE){
        strength=(uint16_t)(st_enc_total_weapons(attacker->weapon,0,0)+
                            st_enc_total_weapons(attacker->weapon,3,3));
    }
    if(!strength)return out;
    range=(uint16_t)((uint32_t)strength*(100u+2u*attacker->engineer)/100u);
    if(!range)return out;
    damage=roll(state,range);
    if(!damage)return out;
    /* C source uses a floating multiplier and truncates to a long; these exact
     * percent multipliers reproduce the same truncation without GBC floats.
     */
    if(rules.defender_is_player && rules.player_reactor_active) {
        uint16_t multiplier=rules.difficulty<ST_ENC_NORMAL
            ? (uint16_t)(100u+(rules.difficulty+1u)*25u)
            : (uint16_t)(100u+(rules.difficulty+1u)*33u);
        damage=damage*multiplier/100u;
    }
    out.hit=1;
    for(i=0;i<ST_ENC_SLOTS;i++){
        if(defender->shield[i]<0)break;
        shield_hit=(uint16_t)(damage>defender->shield_strength[i]?
                              defender->shield_strength[i]:damage);
        defender->shield_strength[i]=(uint16_t)(defender->shield_strength[i]-shield_hit);
        out.shield_damage=(uint16_t)(out.shield_damage+shield_hit);
        damage-=shield_hit;
        if(!damage)break;
    }
    if(damage){
        uint16_t engineer_save=defender->engineer?
                            roll(state,defender->engineer):0;
        damage=engineer_save>=damage?1u:damage-engineer_save;
        /* Opponents need at least two hull hits to be destroyed.
         * Player: 4 on Beginner, 3 on Easy, 2 on Normal, 1 on Hard+.
         */
        cap_divisor=rules.defender_is_player
            ? (uint8_t)(ST_ENC_IMPOSSIBLE-rules.difficulty) : 2u;
        if(!cap_divisor)cap_divisor=1;
        defending_max=defender->max_hull;
        if(rules.defender_is_player && rules.player_scarab_upgrade)
            defending_max=(uint16_t)(defending_max+50u);
        if(damage>defending_max/cap_divisor)
            damage=defending_max/cap_divisor;
        if(damage>defender->hull)damage=defender->hull;
        out.hull_damage=(uint16_t)damage;
        defender->hull=(uint16_t)(defender->hull-out.hull_damage);
    }
    out.destroyed=defender->hull==0;
    return out;
}
