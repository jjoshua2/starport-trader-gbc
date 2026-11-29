/* Space Trader 1.2.2 opponent generation from Src/Traveler.c GenerateOpponent.
 * Pieter Spronck, copyright (C) 2000-2005, GPL-2.0-or-later.
 * This module is a source-derived backend, not yet wired to player encounters.
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include "opponent.h"
#include <string.h>

static uint16_t rnd(STEncounterRoll roll,void *rng,uint16_t n){
    return n ? roll(rng,n) : 0;
}
static uint8_t has_gadget(const STOpponent *p,uint8_t item){
    uint8_t i;
    for(i=0;i<ST_SLOTS;i++)if(p->gadget[i]==(int8_t)item)return 1;
    return 0;
}
/* Palm Traveler.c uses a reversed cumulative comparison for all three
 * gear lotteries. That sent the initial range to the final item, and the
 * rest to item zero. Walk forward only when the roll is outside the
 * current cumulative interval. Retain the original 0..99 draw, weights,
 * strongest-of-N selection, buyable limits and duplicate-gadget checks. */
uint8_t st_enc_gear_for_roll(uint8_t category,uint8_t k) ST_OPP_BANKED {
    uint8_t j=0u,n;
    uint16_t sum;
    if(k>=100u)return 255u;
    switch(category){
        case ST_OPP_WEAPON:
            n=ST_BUYABLE_WEAPONS;sum=st_weapons[0].chance;
            while(k>=sum && j<n-1u){++j;sum+=st_weapons[j].chance;}
            return j;
        case ST_OPP_SHIELD:
            n=ST_BUYABLE_SHIELDS;sum=st_shields[0].chance;
            while(k>=sum && j<n-1u){++j;sum+=st_shields[j].chance;}
            return j;
        case ST_OPP_GADGET:
            n=ST_BUYABLE_GADGETS;sum=st_gadgets[0].chance;
            while(k>=sum && j<n-1u){++j;sum+=st_gadgets[j].chance;}
            return j;
        default:return 255u;
    }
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
    uint8_t index=0;
    uint16_t value=rnd(roll,rng,100);
    uint16_t sum=(uint16_t)st_shiptypes[0].occurrence;
    while(sum<value && index<ST_BUYABLE_SHIPS-1u){
        ++index;sum=(uint16_t)(sum+st_shiptypes[index].occurrence);
    }
    return index;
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
    tries+=(int32_t)p->difficulty-2;
    if(p->kind==ST_ENC_MANTIS)tries=1+p->difficulty;
    if(tries<1)tries=1;
    if(tries>2000)tries=2000;
    return (uint16_t)tries;
}

uint8_t st_enc_generate_opponent(STOpponent *out,const STOpponentParams *p,
                                 STEncounterRoll roll,void *rng) ST_OPP_BANKED {
    int32_t gear_tries;
    uint16_t choose_tries,t,rejections=0;
    uint8_t type=0,i,j,count,bonus;
    const STShipType *type_def;
    uint16_t bays,stock_total;
    if(!out || !p || !roll || p->difficulty>4u || p->politics>=ST_POLITICS ||
       p->kind<ST_ENC_PIRATE || p->kind>ST_ENC_MANTIS)return 0;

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
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;
        int32_t k;
        for(k=0;k<gear_tries;k++){
            j=st_enc_gear_for_roll(ST_OPP_GADGET,(uint8_t)rnd(roll,rng,100u));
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
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;int32_t k;
        for(k=0;k<gear_tries;k++){
            j=st_enc_gear_for_roll(ST_OPP_WEAPON,(uint8_t)rnd(roll,rng,100u));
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
    if(count>ST_SLOTS)return 0;
    for(i=0;i<count;i++){
        uint8_t strongest=0;int32_t k;uint16_t maxstrength=0;
        for(k=0;k<gear_tries;k++){
            j=st_enc_gear_for_roll(ST_OPP_SHIELD,(uint8_t)rnd(roll,rng,100u));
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

    /* Original assigns 1..10 skill stats to temporary opponent pilot;
     * further random mercenaries need the persistent original crew table.
     */
    out->ship.pilot=(uint8_t)(1u+rnd(roll,rng,10));
    out->ship.fighter=(uint8_t)(1u+rnd(roll,rng,10));
    out->trader=(uint8_t)(1u+rnd(roll,rng,10));
    out->ship.engineer=(uint8_t)(1u+rnd(roll,rng,10));
    if(p->difficulty<=3u){
        count=(uint8_t)(1u+rnd(roll,rng,type_def->crew_quarters));
        if(p->difficulty>=3u && count<type_def->crew_quarters)++count;
    }else count=type_def->crew_quarters;
    out->crew_count=count;
    for(i=1;i<count;i++) (void)rnd(roll,rng,31);
    /* Gadgets are boosts for the owner of the corresponding skill. */
    if(has_gadget(out,ST_GADGET_TARGETING))out->ship.fighter+=ST_GADGET_SKILL_BONUS;
    if(has_gadget(out,ST_GADGET_NAVIGATING))out->ship.pilot+=ST_GADGET_SKILL_BONUS;
    if(has_gadget(out,ST_GADGET_CLOAKING))out->ship.pilot+=ST_GADGET_CLOAK_PILOT_BONUS;
    if(has_gadget(out,ST_GADGET_AUTO_REPAIR))out->ship.engineer+=ST_GADGET_SKILL_BONUS;
    out->ship.pilot=adjust_skill(out->ship.pilot,p->difficulty);
    out->ship.fighter=adjust_skill(out->ship.fighter,p->difficulty);
    out->trader=adjust_skill(out->trader,p->difficulty);
    out->ship.engineer=adjust_skill(out->ship.engineer,p->difficulty);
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
