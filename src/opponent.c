/* Space Trader 1.2.2 opponent generation from Src/Traveler.c GenerateOpponent.
 * Pieter Spronck, copyright (C) 2000-2005, GPL-2.0-or-later.
 * This module is a source-derived backend, not yet wired to player encounters.
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include "opponent.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
static uint8_t scenario_combat(const STOpponentParams *p){
    if(p->scenario==ST_RULE_WARZONE)return p->kind==ST_ENC_PIRATE && st_politics[p->politics].pirates>=4u;
    return p->scenario==ST_RULE_IMPOSSIBLE_PLUS && (p->kind==ST_ENC_PIRATE || p->kind==ST_ENC_POLICE);
}
#endif
#include <string.h>
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#endif

static uint16_t rnd(STEncounterRoll roll,void *rng,uint16_t n){
    return n ? roll(rng,n) : 0;
}
static uint8_t has_gadget(const STOpponent *p,uint8_t item){
    uint8_t i;
    for(i=0;i<ST_SLOTS;i++)if(p->gadget[i]==(int8_t)item)return 1;
    return 0;
}
/* Palm ship draws stop at an inclusive cumulative boundary (sum >= die).
 * Keep that original balance. Palm's reversed equipment comparisons skipped
 * intermediate gear; OB-08 corrects only those draws to exclusive upper
 * bounds (die < sum). All draws use the same 0..99 roll and source tables. */
uint8_t st_enc_catalog_roll(uint8_t category,uint8_t die) ST_OPP_BANKED {
    uint8_t i,limit,weight;
    uint16_t sum=0u;
    if(die>=100u)return 255u;
    switch(category){
        case ST_OPP_ROLL_SHIP:limit=ST_BUYABLE_SHIPS;break;
        case ST_OPP_ROLL_WEAPON:limit=ST_BUYABLE_WEAPONS;break;
        case ST_OPP_ROLL_SHIELD:limit=ST_BUYABLE_SHIELDS;break;
        case ST_OPP_ROLL_GADGET:limit=ST_BUYABLE_GADGETS;break;
        default:return 255u;
    }
    for(i=0u;i<limit;i++){
        switch(category){
            case ST_OPP_ROLL_SHIP:weight=st_shiptypes[i].occurrence;break;
            case ST_OPP_ROLL_WEAPON:weight=st_weapons[i].chance;break;
            case ST_OPP_ROLL_SHIELD:weight=st_shields[i].chance;break;
            default:weight=st_gadgets[i].chance;break;
        }
        sum+=weight;
        if(die<sum || (category==ST_OPP_ROLL_SHIP && die==sum))return i;
    }
    return 255u; /* Invalid table; exhaustive regression prevents this. */
}
static uint8_t chance_select_gadget(STEncounterRoll roll,void *rng){
    return st_enc_catalog_roll(ST_OPP_ROLL_GADGET,(uint8_t)rnd(roll,rng,100u));
}
static uint8_t chance_select_weapon(STEncounterRoll roll,void *rng){
    return st_enc_catalog_roll(ST_OPP_ROLL_WEAPON,(uint8_t)rnd(roll,rng,100u));
}
static uint8_t chance_select_shield(STEncounterRoll roll,void *rng){
    return st_enc_catalog_roll(ST_OPP_ROLL_SHIELD,(uint8_t)rnd(roll,rng,100u));
}
static uint8_t permitted_ship(uint8_t type,const STOpponentParams *p,
                              uint8_t extra_strength){
    const STShipType *sh=&st_shiptypes[type];
    const STPolitics *gov=&st_politics[p->politics];
    if(p->kind==ST_ENC_PIRATE)
        return sh->pirates>=0 &&
           (uint16_t)gov->pirates+extra_strength >= (uint8_t)sh->pirates;
    if(p->kind==ST_ENC_POLICE)
        return sh->police>=0 &&
           (uint16_t)gov->police+extra_strength >= (uint8_t)sh->police;
    return sh->traders>=0 &&
           (uint16_t)gov->traders+extra_strength >= (uint8_t)sh->traders;
}
static uint8_t select_ship(STEncounterRoll roll,void *rng){
    return st_enc_catalog_roll(ST_OPP_ROLL_SHIP,(uint8_t)rnd(roll,rng,100u));
}
static uint8_t adjust_skill(uint8_t original,uint8_t difficulty){
    if(difficulty<=1u)return (uint8_t)(original+1u);
    if(difficulty==4u)return original<=1u?1u:(uint8_t)(original-1u);
    return original;
}

uint16_t st_enc_ship_trials(const STOpponentParams *p) ST_OPP_BANKED {
    int32_t tries=1;
    if(p->kind==ST_ENC_PIRATE)tries=1+(int32_t)(p->player_worth/100000UL);
    if(p->kind==ST_ENC_POLICE){
        /* Check the stricter tier first so the five-roll tier is reachable. */
        if(p->police_record < -70 || p->wild_aboard)tries=5;
        else if(p->police_record < -30)tries=3;
    }
    if(p->kind==ST_ENC_PIRATE || p->kind==ST_ENC_POLICE)tries+=(int32_t)p->difficulty-2;
    if(p->kind==ST_ENC_MANTIS)tries=1+p->difficulty;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p))tries+=st_lab_profile->ship_trials;
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(scenario_combat(p))++tries;
#endif
    if(tries<1)tries=1;
    if(tries>2000)tries=2000;
    return (uint16_t)tries;
}

/* Skill.c takes the highest skill over the captain and all selected crew. */
static void merge_crew_skills(STOpponent *out,const uint8_t packed[2]){
    uint8_t v;
    v=packed[0]&15u;if(v>out->ship.pilot)out->ship.pilot=v;
    v=packed[0]>>4;if(v>out->ship.fighter)out->ship.fighter=v;
    v=packed[1]&15u;if(v>out->trader)out->trader=v;
    v=packed[1]>>4;if(v>out->ship.engineer)out->ship.engineer=v;
}
uint8_t st_enc_generate_opponent(STOpponent *out,const STOpponentParams *p,
                                 STEncounterRoll roll,void *rng) ST_OPP_BANKED {
    int32_t gear_tries;
    uint16_t choose_tries,t,rejections=0;
    uint8_t type=0,i,j,count,bonus;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t tougher,fill;
#endif
    const STShipType *type_def;
    uint16_t bays,stock_total;
    if(!out || !p || !roll || p->difficulty>4u || p->politics>=ST_POLITICS ||
       p->kind<ST_ENC_PIRATE || p->kind>ST_ENC_MANTIS)return 0;

#ifdef ST_ACHIEVEMENT_REVIEW
    tougher=scenario_combat(p);
    fill=tougher && p->scenario==ST_RULE_WARZONE && p->difficulty<4u;
#endif
    memset(out,0,sizeof(*out));
    for(i=0;i<ST_SLOTS;i++){
        out->ship.weapon[i]=-1;out->ship.shield[i]=-1;
        out->gadget[i]=-1;
    }
    out->kind=p->kind;
    /* The original starts at Flea for traders, Gnat for police/pirates. */
    type=(p->kind==ST_ENC_TRADER)?0u:ST_SHIP_GNAT;
    bonus=p->difficulty>=2u ? (uint8_t)(p->difficulty-2u) : 0u;
    choose_tries=st_enc_ship_trials(p);
    for(t=0;t<(uint16_t)choose_tries;t++){
        uint8_t selected=0,found=0;
        while(!found){
            if(++rejections>30000u)return 0; /* reject impossible options */
#ifdef ST_CHALLENGE_LAB
            if(st_lab_applies(p) && st_lab_profile->exact_ship_weights)
                selected=st_lab_ship_roll((uint8_t)rnd(roll,rng,100u));
            else
#elif defined(ST_ACHIEVEMENT_REVIEW)
            if(tougher){
                uint8_t die=(uint8_t)rnd(roll,rng,100u);
                selected=die==99u?ST_BUYABLE_SHIPS-1u:st_enc_catalog_roll(ST_OPP_ROLL_SHIP,die+1u);
            }else
#endif
                selected=select_ship(roll,rng);
            if(p->kind==ST_ENC_MANTIS || permitted_ship(selected,p,bonus))found=1;
        }
        if(selected>type)type=selected;
    }
    if(p->kind==ST_ENC_MANTIS)type=ST_SHIP_MANTIS;
    out->ship.ship_type=type;
    type_def=&st_shiptypes[type];
    out->ship.ship_size=type_def->size;
    out->ship.max_hull=type_def->hull_strength;
    gear_tries=(int32_t)(p->player_worth/150000UL)+(int32_t)p->difficulty-2;
    if(p->kind==ST_ENC_MANTIS)gear_tries=1+p->difficulty;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p))gear_tries+=st_lab_profile->gear_trials;
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(tougher)++gear_tries;
#endif
    if(gear_tries<1)gear_tries=1;
    if(gear_tries>2000)gear_tries=2000;

    /* Original gadget count favors richer/harder opponents. */
    if(type_def->gadget_slots==0u)count=0;
    else if(p->difficulty<=3u){
        count=(uint8_t)rnd(roll,rng,(uint16_t)type_def->gadget_slots+1u);
        if(count<type_def->gadget_slots){
            if(gear_tries>4)++count;
            else if(gear_tries>2)count+=(uint8_t)rnd(roll,rng,2);
        }
    }else count=type_def->gadget_slots;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p) && st_lab_profile->fill_percent && count<type_def->gadget_slots &&
       rnd(roll,rng,100u)<st_lab_profile->fill_percent)++count;
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(fill && count<type_def->gadget_slots && rnd(roll,rng,100u)<25u)++count;
#endif
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;
        int32_t k;
        for(k=0;k<gear_tries;k++){
            j=chance_select_gadget(roll,rng);
            if(!has_gadget(out,j) && j>strongest)strongest=j;
        }
        out->gadget[i]=(int8_t)strongest;
    }

    /* The original simulates cargo carried by pirates, police and traders. */
    bays=type_def->cargo_bays;
    for(i=0;i<ST_SLOTS;i++)if(out->gadget[i]==ST_GADGET_EXTRA_BAYS)bays+=5u;
    stock_total=0;
    if(bays>5u && p->kind!=ST_ENC_MANTIS){
        if(p->difficulty>=2u){
            stock_total=(uint16_t)(3u+rnd(roll,rng,(uint16_t)(bays-5u)));
            if(stock_total>15u)stock_total=15u;
        }else stock_total=bays;
        if(p->kind==ST_ENC_POLICE)stock_total=0;
        if(p->kind==ST_ENC_PIRATE){
            if(p->difficulty<2u)stock_total=(uint16_t)(stock_total*4u/5u);
            else stock_total=(uint16_t)(stock_total/p->difficulty);
        }
        if(stock_total<1u)stock_total=1u; /* Palm original keeps one */
        t=0;
        while(t<stock_total){
            uint16_t qty;
            j=(uint8_t)rnd(roll,rng,ST_GOODS);
            qty=(uint16_t)(1u+rnd(roll,rng,(uint16_t)(ST_GOODS-j)));
            if(qty>stock_total-t)qty=(uint16_t)(stock_total-t);
            out->cargo[j]=(uint16_t)(out->cargo[j]+qty);
            t=(uint16_t)(t+qty);
        }
    }
    out->fuel=type_def->fuel_tanks;

    if(!type_def->weapon_slots)count=0;
    else if(type_def->weapon_slots==1u)count=1;
    else if(p->difficulty<=3u){
        count=(uint8_t)(1u+rnd(roll,rng,type_def->weapon_slots));
        if(count<type_def->weapon_slots){
            if(gear_tries>4 && p->difficulty>=3u)++count;
            else if(gear_tries>3 || p->difficulty>=3u)
                count+=(uint8_t)rnd(roll,rng,2);
        }
    }else count=type_def->weapon_slots;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p) && st_lab_profile->fill_percent && count<type_def->weapon_slots &&
       rnd(roll,rng,100u)<st_lab_profile->fill_percent)++count;
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(fill && count<type_def->weapon_slots && rnd(roll,rng,100u)<25u)++count;
#endif
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;int32_t k;
        for(k=0;k<gear_tries;k++){
            j=chance_select_weapon(roll,rng);
            if(j>strongest)strongest=j;
        }
        out->ship.weapon[i]=(int8_t)strongest;
    }

    if(!type_def->shield_slots)count=0;
    else if(p->difficulty<=3u){
        count=(uint8_t)rnd(roll,rng,(uint16_t)type_def->shield_slots+1u);
        if(count<type_def->shield_slots){
            if(gear_tries>3)++count;
            else if(gear_tries>1)count+=(uint8_t)rnd(roll,rng,2);
        }
    }else count=type_def->shield_slots;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p) && st_lab_profile->fill_percent && count<type_def->shield_slots &&
       rnd(roll,rng,100u)<st_lab_profile->fill_percent)++count;
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(fill && count<type_def->shield_slots && rnd(roll,rng,100u)<25u)++count;
#endif
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;int32_t k;uint16_t maxstrength=0;
        for(k=0;k<gear_tries;k++){
            j=chance_select_shield(roll,rng);
            if(j>strongest)strongest=j;
        }
        out->ship.shield[i]=(int8_t)strongest;
        for(j=0;j<5u;j++){
            uint16_t strength=(uint16_t)(1u+rnd(roll,rng,st_shields[strongest].power));
            if(strength>maxstrength)maxstrength=strength;
        }
        out->ship.shield_strength[i]=maxstrength;
    }

    /* Original hull: if shielded, 80% chance of full health;
     * otherwise maximum of five rolls in [1,max_hull].
     */
    if(out->ship.shield[0]>=0 && rnd(roll,rng,10)<=7u)
        out->ship.hull=type_def->hull_strength;
    else{
        uint16_t hmax=0;
        for(i=0;i<5;i++){
            uint16_t candidate=(uint16_t)(1u+rnd(roll,rng,type_def->hull_strength));
            if(candidate>hmax)hmax=candidate;
        }
        out->ship.hull=hmax;
    }

    if(p->kind==ST_ENC_MANTIS)out->ship.hull=type_def->hull_strength;

    /* Original temporary captain has independent uniform 1..10 skills. */
    out->ship.pilot=(uint8_t)(1u+rnd(roll,rng,10));
    out->ship.fighter=(uint8_t)(1u+rnd(roll,rng,10));
    out->trader=(uint8_t)(1u+rnd(roll,rng,10));
    out->ship.engineer=(uint8_t)(1u+rnd(roll,rng,10));
    if(p->wild_at_kravat && rnd(roll,rng,10u)<p->difficulty+1u)out->ship.engineer=10u;
    if(p->difficulty<=3u){
        count=(uint8_t)(1u+rnd(roll,rng,type_def->crew_quarters));
        if(p->difficulty>=3u && count<type_def->crew_quarters)++count;
    }else count=type_def->crew_quarters;
    out->crew_count=count;
    for(i=1;i<count;i++){
        j=(uint8_t)rnd(roll,rng,31u);
        if(p->mercenary_skills){
            if(!j)merge_crew_skills(out,p->commander_skills);
            else if(j==30u)merge_crew_skills(out,p->zeethibal_skills);
            else merge_crew_skills(out,p->mercenary_skills[j-1u]);
        }
    }
    /* Skill.c uses the global completed Jarek reward for TraderSkill. */
    if(p->jarek_bonus)++out->trader;
    /* Gadgets are boosts for the owner of the corresponding skill. */
    if(has_gadget(out,ST_GADGET_TARGETING))out->ship.fighter+=ST_GADGET_SKILL_BONUS;
    if(has_gadget(out,ST_GADGET_NAVIGATING))out->ship.pilot+=ST_GADGET_SKILL_BONUS;
    if(has_gadget(out,ST_GADGET_CLOAKING))out->ship.pilot+=ST_GADGET_CLOAK_PILOT_BONUS;
    if(has_gadget(out,ST_GADGET_AUTO_REPAIR))out->ship.engineer+=ST_GADGET_SKILL_BONUS;
    out->ship.pilot=adjust_skill(out->ship.pilot,p->difficulty);
    out->ship.fighter=adjust_skill(out->ship.fighter,p->difficulty);
    out->trader=adjust_skill(out->trader,p->difficulty);
    out->ship.engineer=adjust_skill(out->ship.engineer,p->difficulty);
#ifdef ST_CHALLENGE_LAB
    if(st_lab_applies(p)){
        out->ship.pilot+=st_lab_profile->crew_bonus;
        out->ship.fighter+=st_lab_profile->crew_bonus;
        out->ship.engineer+=st_lab_profile->crew_bonus;
    }
#elif defined(ST_ACHIEVEMENT_REVIEW)
    if(tougher && p->scenario==ST_RULE_IMPOSSIBLE_PLUS){
        ++out->ship.pilot;++out->ship.fighter;++out->ship.engineer;
    }
#endif
    return 1;
}
uint16_t st_enc_opponent_bounty(const STOpponent *p) ST_OPP_BANKED {
    uint8_t i;
    uint32_t price=st_shiptypes[p->ship.ship_type].price;
    for(i=0;i<ST_SLOTS;i++){
        if(p->ship.weapon[i]>=0 && (uint8_t)p->ship.weapon[i]<ST_WEAPONS)
            price+=st_weapons[(uint8_t)p->ship.weapon[i]].price;
        if(p->ship.shield[i]>=0 && (uint8_t)p->ship.shield[i]<ST_SHIELDS)
            price+=st_shields[(uint8_t)p->ship.shield[i]].price;
    }
    /* Original EnemyShipPrice multiplies by 2*pilot+engineer+3*fighter / 60. */
    price=price*(2u*p->ship.pilot+p->ship.engineer+3u*p->ship.fighter)/60u;
    return st_enc_bounty(price);
}
