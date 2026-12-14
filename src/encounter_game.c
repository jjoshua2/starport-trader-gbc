/* Persistent in-game encounter bridge, copyright (C) 2026 contributors.
 * Pieter Spronck, Space Trader 1.2.2 original encounter mechanics;
 * GPL-2.0-or-later. Uses source-derived opponent.c + encounter_session.c
 * rather than inventing a duplicate opponent generator.
 *
 * Patrol and cargo interactions are original Starport Trader implementations.
 * Special encounters remain unimplemented.
 */
#ifdef __SDCC
#pragma bank 1
#endif
#include "game.h"
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#elif defined(ST_ACHIEVEMENT_REVIEW)
#include "scenario_rules.h"
#endif
#include "news.h"
#include "recovery.h"
#include "cargo_quests.h"
#include "campaign.h"
#include "boss_quests.h"
#include "rare_encounters.h"
#include <string.h>
#ifdef __SDCC
#define ST_ENC_CALLBACK_HOME __nonbanked
#else
#define ST_ENC_CALLBACK_HOME
#endif
static uint16_t groll(void *ctx,uint16_t max) ST_ENC_CALLBACK_HOME {
    STGame *g=(STGame *)ctx;
    return st_random(&g->galaxy,max);
}
static uint16_t paid_bounty;
uint16_t st_game_encounter_paid_bounty(void) ST_ENC_GAME_BANKED {
    return paid_bounty;
}
static uint32_t worth(const STGame *g){
    /* Original CurrentWorth includes debt and a purchased moon. */
    int32_t value=st_game_ship_tradein(g)+(int32_t)g->credits-(int32_t)g->debt+
        (g->campaign.moon_bought?500000L:0L);
    return value>0?(uint32_t)value:0u;
}
static STEncounterShip player_ship(const STGame *g){
    STEncounterShip p;
    uint8_t i;
    memset(&p,0,sizeof(p));
    p.ship_type=g->ship_type;
    p.ship_size=st_shiptypes[g->ship_type].size;
    p.max_hull=st_game_hull_max(g);
    p.hull=g->hull;
    p.fighter=st_game_effective_skill(g,ST_SKILL_FIGHTER);
    p.pilot=st_game_effective_skill(g,ST_SKILL_PILOT);
    p.engineer=st_game_effective_skill(g,ST_SKILL_ENGINEER);
    for(i=0;i<ST_SLOTS;i++){
        p.weapon[i]=g->weapon[i];
        p.shield[i]=g->shield[i];
        p.shield_strength[i]=g->shield_strength[i];
    }
    return p;
}
static void sync_player(STGame *g){
    uint8_t i;
    STEncounterSession *s=&g->encounter.session;
    g->hull=s->player.hull;
    for(i=0;i<ST_SLOTS;i++)
        g->shield_strength[i]=s->player.shield_strength[i];
    st_game_set_police_score(g,s->police_record);
}
static const STPolitics *current_politics(const STGame *g){
    return &st_politics[g->galaxy.systems[g->current].market.politics];
}
/* Palm's inspections cover both controlled goods everywhere, even in
 * governments where the goods may be traded. Market restrictions are
 * independent of the orbital patrol's enforcement rules. */
static uint8_t contraband(const STGame *g){
    return g->cargo[ST_GOOD_BLASTERS] || g->cargo[ST_GOOD_CRYSTALS];
}
static int32_t net_worth(const STGame *g){
    return st_game_ship_tradein(g)+(int32_t)g->credits-(int32_t)g->debt+
           (g->campaign.moon_bought?500000L:0L);
}
static void charge_or_debt(STGame *g,uint32_t charge){
    if(g->credits>=charge)g->credits-=charge;
    else{
        uint32_t shortage=charge-g->credits;
        g->debt=shortage>ST_MAX_CREDITS-g->debt?ST_MAX_CREDITS:g->debt+shortage;
        g->credits=0u;
    }
}
uint16_t st_game_encounter_bribe(const STGame *g) ST_ENC_GAME_BANKED {
    uint32_t quote;
    int32_t net;
    const STPolitics *p;
    if(!g || g->game_over || !g->encounter.active || g->encounter.kind!=ST_ENC_POLICE ||
       g->encounter.session.phase!=ST_ENC_ACTIVE || g->encounter.session.opponent_fleeing ||
       g->encounter.session.hostile || g->encounter.session.police_pass)return 0u;
    p=current_politics(g);
    if(!p->bribe)return 0u;
    net=net_worth(g);
    quote=net>0 ? (uint32_t)net/((10UL+5UL*(4u-g->difficulty))*p->bribe) : 0UL;
    quote=((quote+99UL)/100UL)*100UL;
    if(g->wild.status==1u || st_reactor_active(g))quote*=g->difficulty<=2u ? 2u : 3u;
    if(quote<100UL)quote=100UL;
    if(quote>10000UL)quote=10000UL;
    return (uint16_t)quote;
}
uint16_t st_game_inspection_fine(const STGame *g) ST_ENC_GAME_BANKED {
    uint32_t fine;
    int32_t net;
    if(!contraband(g))return 0u;
    /* Encounter.c calculates worth after impounding both controlled lots.
     * Exclude their cost basis without touching cargo during the warning. */
    net=net_worth(g)-(int32_t)g->cost_basis[ST_GOOD_BLASTERS]-(int32_t)g->cost_basis[ST_GOOD_CRYSTALS];
    fine=net>0 ? (uint32_t)net/((6UL-g->difficulty)*10UL) : 0UL;
    fine=((fine+49UL)/50UL)*50UL;
    if(fine<100UL)return 100u;
    return fine>10000UL?10000u:(uint16_t)fine;
}
#ifdef ST_ACHIEVEMENT_REVIEW
/* One shared compartment. Overflow exposes the shipment. Wild's arrest
 * includes a full search. The separate Marie Celeste customs event never
 * calls inspect(). A reactor is seized even on a successful cargo roll. */
uint8_t st_game_can_conceal(const STGame *g) ST_ENC_GAME_BANKED {
    uint16_t units=g->cargo[ST_GOOD_BLASTERS]+g->cargo[ST_GOOD_CRYSTALS];
    return units && units<=ST_HIDDEN_BAYS && g->wild.status!=1u &&
           g->career_extension[ST_NG_CAREER_BYTE] && st_game_has_gadget(g,ST_GADGET_SMUGGLER);
}
#endif
static uint8_t inspect(STGame *g){
    uint16_t fine=st_game_inspection_fine(g);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(fine && st_game_can_conceal(g) && st_random(&g->galaxy,100u)<95u)fine=0u;
#endif
    if(fine){
        g->cargo[ST_GOOD_BLASTERS]=g->cargo[ST_GOOD_CRYSTALS]=0u;
        g->cost_basis[ST_GOOD_BLASTERS]=g->cost_basis[ST_GOOD_CRYSTALS]=0u;
        g->marie_pending=0u;
        charge_or_debt(g,fine);
        if(g->police_score>INT16_MIN)st_game_set_police_score(g,(int16_t)(g->police_score-1));
    }else if(g->wild.status!=1u && g->police_score<INT16_MAX)
        st_game_set_police_score(g,(int16_t)(g->police_score+1));
    if(g->wild.status==1u){
        st_campaign_wild_arrest(g);return ST_ENC_OUTCOME_ARRESTED;
    }
    if(st_reactor_active(g)){
        g->cargo_quests.reactor=0u;
#ifdef ST_ACHIEVEMENT_REVIEW
        /* Keep Silent Cargo evidence when the shipment is still aboard. */
        if(!fine && contraband(g))return ST_ENC_OUTCOME_REACTOR_ONLY;
#endif
        return ST_ENC_OUTCOME_SEIZED;
    }
    return fine?ST_ENC_OUTCOME_SEIZED:ST_ENC_OUTCOME_CLEARED;
}
static uint16_t opponent_free_bays(const STOpponent *ship){
    uint16_t used=0u,bays=st_shiptypes[ship->ship.ship_type].cargo_bays;
    uint8_t i;
    for(i=0;i<ST_SLOTS;i++)if(ship->gadget[i]==ST_GADGET_EXTRA_BAYS)bays+=5u;
    for(i=0;i<ST_GOODS;i++)used+=ship->cargo[i];
    return used<bays?(uint16_t)(bays-used):0u;
}
static uint8_t controlled_good(uint8_t good){
    return good==ST_GOOD_BLASTERS || good==ST_GOOD_CRYSTALS;
}
uint16_t st_enc_orbit_price(uint8_t action,uint8_t good,uint16_t base,uint8_t roll) ST_ENC_GAME_BANKED {
    const STGood *item;
    uint8_t factor,controlled,threshold;
    uint32_t steps,price;
    if(good>=ST_GOODS || !base || roll>=100u ||
       (action!=ST_ENC_ACTION_BUY && action!=ST_ENC_ACTION_SELL))return 0u;
    item=&st_goods[good];
    controlled=controlled_good(good);
    threshold=controlled ? 45u : 10u;
    /* Orbital quote arithmetic from Space Trader 1.2.2, Src/Encounter.c.
     * Player buys are rounded down. Player sales advance to the next step
     * even if the adjusted price already lands on a step. */
    if(action==ST_ENC_ACTION_BUY)
        factor=roll<=threshold ? 110u : (controlled ? 80u : 90u);
    else
        factor=roll<=threshold ? (controlled ? 80u : 90u) : 110u;
    steps=((uint32_t)base*factor/100u)/(uint16_t)item->orbit_round;
    if(action==ST_ENC_ACTION_SELL)++steps;
    price=steps*(uint16_t)item->orbit_round;
    if(price<(uint16_t)item->orbit_min)return (uint16_t)item->orbit_min;
    if(price>(uint16_t)item->orbit_max)return (uint16_t)item->orbit_max;
    return (uint16_t)price;
}
static uint16_t contact_roll(const STGame *g,uint8_t salt){
    const STSystem *world=&g->galaxy.systems[g->current];
    const STEncounterShip *ship=&g->encounter.session.opponent.ship;
    uint32_t seed=((uint32_t)g->days<<16)|((uint16_t)world->x<<8)|world->y;
    /* Only use fields that stay fixed throughout a contact. Changing
     * cargo, trying to flee or reloading must never reroll an offer. */
    seed^=(uint32_t)(1u+g->encounter.ticks_left)*0x9e3779b9UL;
    seed^=(uint32_t)(1u+ship->ship_type)*0x85ebca6bUL;
    seed^=(uint32_t)salt*0xc2b2ae35UL;
    seed^=seed<<13;
    seed^=seed>>17;
    seed^=seed<<5;
    return (uint16_t)seed;
}
/* Cargo.c HasTradeableItems: use the destination's quoted prices, and
 * restrict criminal contacts to controlled goods. The trader offers to sell
 * first; when that isn't possible it may buy from the commander instead.
 * Unlike Palm, require actual free opponent capacity (documented fix). */
static uint8_t orbit_eligible(const STGame *g,uint8_t action,uint8_t good){
    const STOpponent *trader=&g->encounter.session.opponent;
    if(controlled_good(good)!=(g->police_score< -5))return 0u;
    if(action==ST_ENC_ACTION_BUY)return trader->cargo[good] && g->buy_price[good];
    return g->cargo[good] && g->sell_price[good] && opponent_free_bays(trader);
}
uint8_t st_game_choose_orbit_offer(const STGame *g,uint16_t die) ST_ENC_GAME_BANKED {
    uint8_t i;
    if(die>=100u || g->encounter.session.hostile || g->encounter.session.opponent_fleeing)
        return ST_ENC_ACTION_IGNORE;
    if(st_game_hold(g)<st_game_cargo_bays(g))
        for(i=0u;i<ST_GOODS;i++)if(orbit_eligible(g,ST_ENC_ACTION_BUY,i))return ST_ENC_ACTION_BUY;
    for(i=0u;i<ST_GOODS;i++)if(orbit_eligible(g,ST_ENC_ACTION_SELL,i))return ST_ENC_ACTION_SELL;
    return ST_ENC_ACTION_IGNORE;
}
uint8_t st_game_encounter_trade_direction(const STGame *g) ST_ENC_GAME_BANKED {
    if(!g || g->game_over || !g->encounter.active || g->encounter.kind!=ST_ENC_TRADER ||
       g->encounter.session.hostile || g->encounter.session.opponent_fleeing ||
       g->encounter.session.phase!=ST_ENC_ACTIVE)return ST_ENC_ACTION_IGNORE;
    return g->encounter.orbit_offer;
}
/* Select one eligible commodity using the same contact-local entropy as
 * the stable price. Neither menu navigation nor a save/reload can reroll.
 * An accepted or declined deal ends the contact, so the eligible set does
 * not change while this offer is live. */
static uint8_t orbit_good(const STGame *g,uint8_t action){
    uint8_t i,n=0u,pick;
    for(i=0u;i<ST_GOODS;i++)if(orbit_eligible(g,action,i))++n;
    if(!n)return ST_GOODS;
    pick=(uint8_t)(contact_roll(g,0u)%n);
    for(i=0u;i<ST_GOODS;i++)if(orbit_eligible(g,action,i)){
        if(!pick)return i;
        --pick;
    }
    return ST_GOODS;
}
uint16_t st_game_encounter_quote(const STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED {
    uint16_t base;
    if((action!=ST_ENC_ACTION_BUY && action!=ST_ENC_ACTION_SELL) ||
       action!=st_game_encounter_trade_direction(g) || good>=ST_GOODS ||
       good!=orbit_good(g,action))return 0u;
    base=action==ST_ENC_ACTION_BUY ? g->buy_price[good] : g->sell_price[good];
    return st_enc_orbit_price(action,good,base,(uint8_t)(contact_roll(g,(uint8_t)(good+1u))%100u));
}
uint16_t st_game_encounter_trade_limit(const STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED {
    uint16_t price=st_game_encounter_quote(g,action,good),n,space,used;
    if(!price)return 0u;
    if(action==ST_ENC_ACTION_BUY){
        space=st_game_cargo_bays(g);used=st_game_hold(g);
        if(used>=space)return 0u;
        n=g->encounter.session.opponent.cargo[good];
        if(n>space-used)n=space-used;
        if(n>g->credits/price)n=(uint16_t)(g->credits/price);
    }else{
        n=g->cargo[good];space=opponent_free_bays(&g->encounter.session.opponent);
        if(n>space)n=space;
    }
    return n;
}
/* Recover cargo by commodity order. A null destination only measures the
 * recoverable amount. Both callers close the contact after taking it. */
/* Keep a wreck available even if the player must discard cargo first. */
static uint8_t recoverable_wreck(const STGame *g){
    uint8_t i;
    if(g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER)return 0u;
    for(i=0u;i<ST_GOODS;i++)
        if(g->encounter.session.opponent.cargo[i])return 1u;
    return 0u;
}
static void roll_wreck(STGame *g){
    uint8_t good;
    if(g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER)return;
    /* A destroyed ship yields a chance at one drifting canister, not its hold.
     * Store the result in the existing saved cargo array: no reload rerolls. */
    good=st_enc_scoop_good(g->difficulty,groll,g);
    memset(g->encounter.session.opponent.cargo,0,sizeof(g->encounter.session.opponent.cargo));
    if(good<ST_GOODS)g->encounter.session.opponent.cargo[good]=1u;
}
uint8_t st_game_encounter_wreck_good(const STGame *g) ST_ENC_GAME_BANKED {
    uint8_t i,good=ST_GOODS;
    if(!g || !g->encounter.active || g->encounter.session.phase!=ST_ENC_WON || !recoverable_wreck(g))return ST_GOODS;
    for(i=0u;i<ST_GOODS;i++)if(g->encounter.session.opponent.cargo[i]){
        /* Keep legacy saved multi-unit wreck offers intact. */
        if(good<ST_GOODS || g->encounter.session.opponent.cargo[i]!=1u)return ST_GOODS;
        good=i;
    }
    return good;
}
uint8_t st_game_encounter_can_jettison(const STGame *g) ST_ENC_GAME_BANKED {
    return g && !g->game_over && g->encounter.active &&
           st_game_hold(g) &&
           ((g->encounter.session.phase==ST_ENC_WON && recoverable_wreck(g)) ||
            g->encounter.session.phase==ST_ENC_BOARDING ||
            (g->encounter.kind==ST_ENC_MARIE && (g->marie_pending || g->encounter.session.opponent.cargo[ST_GOOD_CRYSTALS])));
}
uint8_t st_game_encounter_jettison(STGame *g,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED {
    uint16_t old;
    if(!st_game_encounter_can_jettison(g) || good>=ST_GOODS || !amount || !g->cargo[good])
        return ST_ENC_OUTCOME_INVALID;
    old=g->cargo[good];
    if(amount>old)amount=old;
    g->cost_basis[good]=g->cost_basis[good]*(old-amount)/old;
    g->cargo[good]-=amount;
    if(!g->cargo[ST_GOOD_CRYSTALS])g->marie_pending=0u;
    /* Original Cargo.c: one detection roll per confirmed disposal. */
    if(st_random(&g->galaxy,10u)<g->difficulty+1u){
        if(g->police_score>-5)st_game_set_police_score(g,-5);
        else if(g->police_score>INT16_MIN)st_game_set_police_score(g,(int16_t)(g->police_score-1));
        g->encounter.session.police_record=g->police_score;
        g->port_news|=ST_PORT_NEWS_BIT(ST_PORT_LITTER);
        return ST_ENC_OUTCOME_LITTERING;
    }
    return ST_ENC_OUTCOME_JETTISONED;
}
static uint16_t contact_cargo(const STGame *g,uint16_t *destination){
    const STOpponent *opponent=&g->encounter.session.opponent;
    uint16_t free_bays=st_game_cargo_bays(g),used=st_game_hold(g),recovered=0u;
    uint8_t i;
    if(g->encounter.kind==ST_ENC_POLICE || g->encounter.kind==ST_ENC_MANTIS || used>=free_bays)return 0u;
    free_bays-=used;
    for(i=0u;i<ST_GOODS && free_bays;i++){
        uint16_t quantity=opponent->cargo[i];
        if(!quantity)continue;
        if(quantity>free_bays)quantity=free_bays;
        if(destination)destination[i]+=quantity;
        recovered+=quantity;
        free_bays-=quantity;
    }
    return recovered;
}
static uint8_t can_board(const STGame *g){
    const STEncounterSession *session;
    if(!g || g->game_over || !g->encounter.active ||
       (g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER))return 0u;
    session=&g->encounter.session;
    return (uint8_t)(session->phase==ST_ENC_ACTIVE && session->opponent_surrendered &&
        session->opponent_fleeing && session->opponent.ship.hull!=0u);
}
uint16_t st_game_encounter_boarding_yield(const STGame *g) ST_ENC_GAME_BANKED {
    return (can_board(g) || (g && g->encounter.active && g->encounter.session.phase==ST_ENC_BOARDING)) ?
        contact_cargo(g,0):0u;
}
uint16_t st_game_encounter_plunder_limit(const STGame *g,uint8_t good) ST_ENC_GAME_BANKED {
    uint16_t used,bays,n;
    if(!g || g->game_over || !g->encounter.active || good>=ST_GOODS ||
       g->encounter.session.phase!=ST_ENC_BOARDING ||
       (g->encounter.kind!=ST_ENC_TRADER && g->encounter.kind!=ST_ENC_PIRATE))return 0u;
    used=st_game_hold(g);bays=st_game_cargo_bays(g);
    if(used>=bays)return 0u;
    n=g->encounter.session.opponent.cargo[good];bays-=used;
    return n<bays?n:bays;
}
uint8_t st_game_encounter_plunder(STGame *g,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED {
    uint16_t n=st_game_encounter_plunder_limit(g,good);
    if(!n || !amount)return ST_ENC_OUTCOME_INVALID;
    if(amount>n)amount=n;
    g->cargo[good]+=amount;
    g->encounter.session.opponent.cargo[good]-=amount;
    return ST_ENC_OUTCOME_SALVAGED;
}
static void step_with_gadgets(STGame *g,uint8_t action,STEncounterTurn *turn){
    STEncounterSession *session=&g->encounter.session;
    uint8_t pilot=session->player.pilot,fighter=session->player.fighter,
            engineer=session->player.engineer;
    /* Older saves carry player skill snapshots from before gear bonuses
     * applied. Recompute affected roles without adding the same bonus twice. */
    if(st_game_has_gadget(g,ST_GADGET_NAVIGATING) || st_game_has_gadget(g,ST_GADGET_CLOAKING))
        session->player.pilot=st_game_effective_skill(g,ST_SKILL_PILOT);
    if(st_game_has_gadget(g,ST_GADGET_TARGETING))
        session->player.fighter=st_game_effective_skill(g,ST_SKILL_FIGHTER);
    if(st_game_has_gadget(g,ST_GADGET_AUTO_REPAIR))
        session->player.engineer=st_game_effective_skill(g,ST_SKILL_ENGINEER);
    /* Original attack button: unarmed traders flee immediately. Armed
     * traders reconsider their posture against the player's reputation. */
    if(action==ST_ENC_ACTION_ATTACK && g->encounter.kind==ST_ENC_TRADER &&
       session->phase==ST_ENC_ACTIVE){
        st_enc_session_note_attack(session);
        /* Palm reconsiders every trader attack except TRADERFLEE;
         * TRADERSURRENDER is a distinct posture, not TRADERFLEE. */
        if(!session->opponent_fleeing || session->opponent_surrendered){
            session->opponent_surrendered=0u;
            session->opponent_fleeing=(uint8_t)(!st_enc_total_weapons(session->opponent.ship.weapon,-1,-1) ||
                st_random(&g->galaxy,1500u)<=(uint32_t)g->reputation*10UL/(1u+session->opponent.ship.ship_type));
        }
    }
    st_enc_session_step_reactor(session,action,turn,groll,g,st_reactor_active(g));
    if(!turn->accepted){
        session->player.pilot=pilot;
        session->player.fighter=fighter;
        session->player.engineer=engineer;
    }
}
uint8_t st_game_encounter_next(STGame *g) ST_ENC_GAME_BANKED {
    STEncounterState *e;
    const STPolitics *p;
    STOpponentParams params={0};
    STEncounterShip player;
    uint8_t die,kind,engineer;
    if(!g || g->game_over)return 0u;
    e=&g->encounter;
    e->active=0u;
    e->kind=ST_ENC_NONE;e->orbit_offer=ST_ENC_ACTION_IGNORE;
    p=current_politics(g);
    params.mercenary_skills=g->mercenaries.skills;
    params.commander_skills[0]=(uint8_t)(g->commander_pilot|(g->commander_fighter<<4));
    params.commander_skills[1]=(uint8_t)(g->commander_trader|(g->commander_engineer<<4));
    {const uint8_t *zeethibal=g->wild.status==2u?g->wild.zeethibal:g->mercenaries.skills[ST_MERCENARIES];
     params.zeethibal_skills[0]=zeethibal[0];params.zeethibal_skills[1]=zeethibal[1];}
    params.jarek_bonus=(uint8_t)(g->campaign_extra.jarek==2u);
    params.wild_at_kravat=(uint8_t)(g->wild.status==1u && g->current==ST_EVENT_KRAVAT);
    /* Empty ticks and suppressed contacts can repair hull and shields,
     * but cannot change the crew, skills or gadgets. Sample the skill
     * again after each player interaction, still rolling once per tick. */
    engineer=e->arrival_pending && e->ticks_left ? st_game_effective_skill(g,ST_SKILL_ENGINEER) : 0u;
    while(e->ticks_left){
        --e->ticks_left;
        if(e->arrival_pending)st_game_repair_tick(g,(uint8_t)st_random(&g->galaxy,engineer));
        if(!e->ticks_left && st_boss_due(g)){
            player=player_ship(g);
            st_boss_start(g,&player,st_boss_due(g));
            return 1u;
        }
        /* Traveler.c: conquered Gemulon replaces ordinary contacts; elsewhere
         * the artifact attracts aliens only on an otherwise empty tick. */
        if(g->current==ST_EVENT_GEMULON &&
           (g->campaign_extra.invasion==ST_INVASION_FAILED ||
            g->campaign_extra.invasion==ST_INVASION_ACKNOWLEDGED)){
            kind=st_random(&g->galaxy,10u)>4u ? ST_ENC_MANTIS : ST_ENC_NONE;
        }else{
            die=(uint8_t)st_random(&g->galaxy,(uint16_t)(44u-2u*g->difficulty));
            kind=st_enc_roll_kind(die,g->difficulty,g->ship_type==0u,
                                  e->raided,
#ifdef ST_CHALLENGE_LAB
                                  st_lab_pirates(p->pirates),
#elif defined(ST_ACHIEVEMENT_REVIEW)
                                  st_scenario_pirates(g->galaxy.scenario,p->pirates),
#else
                                  p->pirates,
#endif
 #ifdef ST_CHALLENGE_LAB
                                  st_lab_police(p->police),
 #elif defined(ST_ACHIEVEMENT_REVIEW)
                                  st_scenario_police(g->galaxy.scenario,p->police),
 #else
                                  p->police,
 #endif
                                  p->traders,g->police_score);
            if(kind==ST_ENC_NONE && g->wild.status==1u && g->current==ST_EVENT_KRAVAT &&
               st_random(&g->galaxy,100u)<(g->difficulty<=1u ? 25u : (g->difficulty==2u ? 33u : 50u)))
                kind=ST_ENC_POLICE;
            if(kind==ST_ENC_NONE && g->campaign.artifact &&
               st_random(&g->galaxy,20u)<=3u)kind=ST_ENC_MANTIS;
        }
        if(kind==ST_ENC_NONE)kind=st_rare_pick(g);
        if(kind==ST_ENC_NONE)continue;
        params.kind=kind;
#ifdef ST_ACHIEVEMENT_REVIEW
        params.scenario=g->galaxy.scenario;
#endif
        params.difficulty=g->difficulty;
        params.politics=g->galaxy.systems[g->current].market.politics;
        params.player_worth=worth(g);
        params.police_record=g->police_score;
        params.wild_aboard=g->wild.status==1u;
        player=player_ship(g);
        if(kind>=ST_ENC_MARIE){
            if(st_rare_start(g,&player,&params,kind,groll))return 1u;
            continue;
        }
        if(st_enc_session_start(&e->session,&player,&params,groll,g)){
#ifdef ST_ACHIEVEMENT_REVIEW
            if(kind==ST_ENC_POLICE && !st_enc_session_patrol_rule(&e->session,g->reputation,
               st_game_has_gadget(g,ST_GADGET_CLOAKING),&e->inspected,groll,g,g->galaxy.scenario))continue;
#else
            if(kind==ST_ENC_POLICE && !st_enc_session_patrol(&e->session,g->reputation,
               st_game_has_gadget(g,ST_GADGET_CLOAKING),&e->inspected,groll,g))continue;
#endif
            if((kind==ST_ENC_PIRATE || kind==ST_ENC_TRADER || kind==ST_ENC_MANTIS) &&
               !st_enc_session_civilian(&e->session,g->reputation,
                   st_game_has_gadget(g,ST_GADGET_CLOAKING),groll,g))continue;
            e->active=1u;
            e->kind=kind;
            if(kind==ST_ENC_TRADER && !e->session.opponent_fleeing)
                e->orbit_offer=st_game_choose_orbit_offer(g,st_random(&g->galaxy,1000u));
            if(st_game_should_skip_contact(g)){
                e->active=0u;e->kind=ST_ENC_NONE;e->orbit_offer=ST_ENC_ACTION_IGNORE;
                continue;
            }
            return 1u;
        }
    }
    if(g->marie_pending){
        if(g->cargo[ST_GOOD_CRYSTALS]){
            params.kind=ST_ENC_POLICE;params.difficulty=g->difficulty;
            params.politics=g->galaxy.systems[g->current].market.politics;
            params.player_worth=worth(g);params.police_record=g->police_score;
            params.wild_aboard=g->wild.status==1u;player=player_ship(g);
            if(st_rare_start(g,&player,&params,ST_ENC_CUSTOMS,groll))return 1u;
        }
        g->marie_pending=0u;
    }
    st_cargo_quests_arrive(g);
    st_game_finish_arrival(g);
    return 0u;
}
void st_game_begin_encounter_route_via(STGame *g,uint8_t wormhole) ST_ENC_GAME_BANKED {
    memset(&g->encounter,0,sizeof(g->encounter));
    g->encounter.ticks_left=ST_ROUTE_ROLLS;g->encounter.arrival_pending=1u;
    /* Scarab overrides the first click on a wormhole/singularity voyage
     * whose actual destination is the active exit, including rip redirects. */
    if(wormhole && g->scarab_status==ST_SCARAB_HUNT && g->current==g->scarab_exit){
        STEncounterShip player=player_ship(g);
        --g->encounter.ticks_left;
        st_game_repair_tick(g,(uint8_t)st_random(&g->galaxy,st_game_effective_skill(g,ST_SKILL_ENGINEER)));
        player.hull=g->hull;
        memcpy(player.shield_strength,g->shield_strength,sizeof(player.shield_strength));
        st_boss_start(g,&player,ST_ENC_SCARAB);
        return;
    }
    (void)st_game_encounter_next(g);
}
void st_game_begin_encounter_route(STGame *g) ST_ENC_GAME_BANKED {
    st_game_begin_encounter_route_via(g,0u);
}
/* A ship with a spare crew berth can take Wild after either kind of surrender. */
uint8_t st_game_surrender_loses_wild(const STGame *g) ST_ENC_GAME_BANKED {
    uint8_t ship=g->encounter.session.opponent.ship.ship_type;
    return g->wild.status==1u && ship<ST_SHIPS && st_shiptypes[ship].crew_quarters>1u;
}
uint8_t st_game_encounter_can_surrender(const STGame *g) ST_ENC_GAME_BANKED {
    return g && !g->game_over && g->encounter.active &&
           (g->encounter.kind==ST_ENC_PIRATE || g->encounter.kind==ST_ENC_SCARAB) &&
           g->encounter.session.phase==ST_ENC_ACTIVE &&
           g->encounter.session.hostile && !g->encounter.session.opponent_fleeing;
}
uint16_t st_game_encounter_blackmail(const STGame *g) ST_ENC_GAME_BANKED {
    int32_t amount;
    if(!st_game_encounter_can_surrender(g) || st_game_hold(g))return 0u;
    amount=net_worth(g)/20L;
    return amount<500L?500u:amount>25000L?25000u:(uint16_t)amount;
}
/* Encounter.c surrender: steal at most the pirate's remaining hold
 * capacity, choosing random nonempty commodities when capacity is limited. */
static uint8_t surrender_to_pirate(STGame *g){
    uint16_t total=st_game_hold(g),bays,amount,old;
    uint8_t i,outcome=ST_ENC_OUTCOME_SURRENDERED;
    if(!total){
        amount=st_game_encounter_blackmail(g);
        charge_or_debt(g,amount);
        outcome=ST_ENC_OUTCOME_BLACKMAIL;
    }else{
        bays=opponent_free_bays(&g->encounter.session.opponent);
        if(bays>=total){
            memset(g->cargo,0,sizeof(g->cargo));
            memset(g->cost_basis,0,sizeof(g->cost_basis));
        }else while(bays){
            i=(uint8_t)st_random(&g->galaxy,ST_GOODS);
            old=g->cargo[i];
            if(!old)continue;
            g->cost_basis[i]=g->cost_basis[i]*(old-1u)/old;
            --g->cargo[i];--bays;
        }
        if(!g->cargo[ST_GOOD_CRYSTALS])g->marie_pending=0u;
    }
    /* Original Encounter.c: Wild can leave after ransom or plunder. */
    if(st_game_surrender_loses_wild(g))g->wild.status=0u;
    g->encounter.raided=1u;
    (void)st_game_encounter_next(g);
    return outcome;
}
uint8_t st_game_encounter_action_status(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    uint16_t quote;
    if(!g || !g->encounter.active || g->game_over)return ST_ENC_UNAVAILABLE;
    if(action==ST_ENC_ACTION_ATTACK &&
       !st_enc_total_weapons(g->encounter.session.player.weapon,-1,-1))return ST_ENC_NO_WEAPONS;
    if(action==ST_ENC_ACTION_BRIBE){
        quote=st_game_encounter_bribe(g);
        if(!quote)return ST_ENC_UNAVAILABLE;
        /* Palm bribes use raw credits, including cash reserved for fees.
         * Do not substitute the ordinary purchase/spendable-cash rule. */
        if(g->credits<quote)return ST_ENC_NO_CREDITS;
    }
    return ST_ENC_READY;
}
#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
uint8_t st_game_encounter_action_evidence(STGame *g,uint8_t action,STEncounterEvidence *evidence) ST_ENC_GAME_BANKED {
#else
uint8_t st_game_encounter_action(STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
#endif
    uint16_t quote;
    STEncounterState *e;
    STEncounterTurn t;
    uint8_t phase,result;
    paid_bounty=0u;
#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
    if(evidence)memset(evidence,0,sizeof(*evidence));
#endif
    /* Palm Attack refuses a weaponless commander before provocation,
     * rare-contact side effects, or any combat RNG draw. */
    if(st_game_encounter_action_status(g,action)!=ST_ENC_READY)return ST_ENC_OUTCOME_INVALID;
    e=&g->encounter;
    if(e->kind>=ST_ENC_MARIE){
        result=st_rare_action(g,action);
        if(result!=ST_RARE_CONTINUE)return result;
    }
    if(e->session.phase==ST_ENC_WON){
        if(action==ST_ENC_ACTION_IGNORE){
            (void)st_game_encounter_next(g);
            return ST_ENC_OUTCOME_ADVANCED;
        }
        if(action!=ST_ENC_ACTION_SALVAGE || !contact_cargo(g,g->cargo))return ST_ENC_OUTCOME_INVALID;
        (void)st_game_encounter_next(g);
        return ST_ENC_OUTCOME_SALVAGED;
    }
    if(e->session.phase==ST_ENC_BOARDING){
        if(action!=ST_ENC_ACTION_IGNORE)return ST_ENC_OUTCOME_INVALID;
        (void)st_game_encounter_next(g);
        return ST_ENC_OUTCOME_ADVANCED;
    }
    if(action==ST_ENC_ACTION_BOARD){
        int16_t penalty=e->kind==ST_ENC_TRADER?2:1;
        if(!can_board(g))return ST_ENC_OUTCOME_INVALID;
        st_game_set_police_score(g,g->police_score>=INT16_MIN+penalty ?
            (int16_t)(g->police_score-penalty):INT16_MIN);
        e->session.police_record=g->police_score;
        e->session.phase=ST_ENC_BOARDING;
        return ST_ENC_OUTCOME_BOARDED;
    }
    if(e->kind==ST_ENC_POLICE){
        if(action==ST_ENC_ACTION_BRIBE){
            quote=st_game_encounter_bribe(g);
            g->credits-=quote;
            (void)st_game_encounter_next(g);
            return ST_ENC_OUTCOME_BRIBED;
        }
        if(!e->session.hostile && !e->session.opponent_fleeing && !e->session.police_pass){
            if(action==ST_ENC_ACTION_INSPECT || action==ST_ENC_ACTION_IGNORE){
                result=inspect(g);
                if(result!=ST_ENC_OUTCOME_ARRESTED)(void)st_game_encounter_next(g);
                if(action==ST_ENC_ACTION_IGNORE && result==ST_ENC_OUTCOME_CLEARED)
                    return ST_ENC_OUTCOME_ADVANCED;
                return result;
            }
            if(action==ST_ENC_ACTION_FLEE){
                int16_t score=g->police_score;
                score=score>-5 ? (g->difficulty<2u?-5:-6) :
                    score<INT16_MIN+2?INT16_MIN:(int16_t)(score-2);
                st_game_set_police_score(g,score);
                e->session.police_record=score;e->session.hostile=1u;
            }
        }
    }
    if(action==ST_ENC_ACTION_YIELD){
        if(e->kind!=ST_ENC_POLICE || !e->session.hostile ||
           e->session.opponent_fleeing || g->police_score<=-70)return ST_ENC_OUTCOME_INVALID;
        st_campaign_wild_arrest(g);return ST_ENC_OUTCOME_ARRESTED;
    }
    if(action==ST_ENC_ACTION_GIVE_ARTIFACT){
        if(e->kind!=ST_ENC_MANTIS || !g->campaign.artifact)return ST_ENC_OUTCOME_INVALID;
        g->campaign.artifact=0u;
        (void)st_game_encounter_next(g);
        return ST_ENC_OUTCOME_ARTIFACT_LOST;
    }
    if(action==ST_ENC_ACTION_SURRENDER){
        if(!st_game_encounter_can_surrender(g))return ST_ENC_OUTCOME_INVALID;
        return surrender_to_pirate(g);
    }
    step_with_gadgets(g,action,&t);
    if(!t.accepted)return ST_ENC_OUTCOME_INVALID;
    sync_player(g);
    phase=t.phase;
#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
    if(evidence)evidence->opponent_destroyed=(uint8_t)(phase==ST_ENC_WON || phase==ST_ENC_BOTH_LOST);
#endif
    if(phase==ST_ENC_ACTIVE)return ST_ENC_OUTCOME_STILL_FIGHTING;
    if(phase==ST_ENC_LOST || phase==ST_ENC_BOTH_LOST){
        if(st_recovery_on_loss(g))return ST_ENC_OUTCOME_RESCUED;
        g->game_over=1u;e->active=0u;e->ticks_left=0u;
        return ST_ENC_OUTCOME_DESTROYED;
    }
    if(phase==ST_ENC_WON){
        /* Palm's commander status totals only the ordinary three kill
         * categories, including Mantis and quest bosses in pirate kills. */
        if(e->kind>=ST_ENC_PIRATE && e->kind<=ST_ENC_SCARAB && g->kills<UINT32_MAX)++g->kills;
        st_boss_won(g,e->kind);
        st_rare_victory(g);
        /* Capture this payment before advancing the route can charge
         * wages/service or apply another arrival effect. */
        if(t.reward_credits>ST_MAX_CREDITS-g->credits){
            paid_bounty=(uint16_t)(ST_MAX_CREDITS-g->credits);
            g->credits=ST_MAX_CREDITS;
        }else{
            paid_bounty=t.reward_credits;
            g->credits+=(uint32_t)t.reward_credits;
        }
        g->reputation=(uint32_t)g->reputation+e->session.reputation_gain>UINT16_MAX ? UINT16_MAX :
            (uint16_t)(g->reputation+e->session.reputation_gain);
        roll_wreck(g);
        if(!recoverable_wreck(g))(void)st_game_encounter_next(g);
        return ST_ENC_OUTCOME_WON;
    }
    if(phase==ST_ENC_IGNORED || phase==ST_ENC_ESCAPED ||
       phase==ST_ENC_OPPONENT_ESCAPED){
#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
        if(evidence && phase==ST_ENC_ESCAPED){
            evidence->escape_hull=g->hull;
            evidence->escape_max_hull=st_game_hull_max(g);
            evidence->hostile_escape=(uint8_t)(e->session.hostile && !e->session.opponent_fleeing);
        }
#endif
        if(phase==ST_ENC_ESCAPED && e->kind==ST_ENC_MONSTER)
            st_boss_set_monster_hull(g,e->session.opponent.ship.hull);
        (void)st_game_encounter_next(g);
        return phase==ST_ENC_ESCAPED?ST_ENC_OUTCOME_ESCAPED:ST_ENC_OUTCOME_ADVANCED;
    }
    return ST_ENC_OUTCOME_INVALID;
}

#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
uint8_t st_game_encounter_action(STGame *g,uint8_t action) ST_ENC_GAME_BANKED {
    return st_game_encounter_action_evidence(g,action,0);
}
#endif

/* Shared host-testable encounter menu; keep this out of the nearly full UI bank. */
uint8_t st_game_encounter_select_good(const STGame *game,uint8_t action,uint8_t direction,uint8_t next,uint8_t *selected) ST_ENC_GAME_BANKED {
    uint8_t i,g=*selected;
    if(action==ST_ENC_ACTION_BUY || action==ST_ENC_ACTION_SELL){
        if(action!=st_game_encounter_trade_direction(game))return 0u;
        i=orbit_good(game,action);
        if(i>=ST_GOODS)return 0u;
        *selected=i;return 1u;
    }
    for(i=0u;i<ST_GOODS;i++){
        if(i || next)g=direction ? (uint8_t)((g+1u)%ST_GOODS) : (g ? g-1u : ST_GOODS-1u);
        if(action==ST_ENC_ACTION_JETTISON ? game->cargo[g]!=0u :
           action==ST_ENC_ACTION_PLUNDER ? st_game_encounter_plunder_limit(game,g)!=0u :
           st_game_encounter_quote(game,action,g)!=0u){*selected=g;return 1u;}
    }
    return 0u;
}
uint8_t st_game_encounter_options(const STGame *g,uint8_t actions[4],uint8_t *selected) ST_ENC_GAME_BANKED {
    const STEncounterState *e=&g->encounter;
    uint8_t offer;
    if(e->kind>=ST_ENC_MARIE){offer=st_rare_options(g,actions);if(offer)return offer;}
    if(e->session.phase==ST_ENC_BOARDING){
        uint8_t n=1u;
        actions[0]=ST_ENC_ACTION_IGNORE;
        /* Checking the other hold must not move the jettison cursor. */
        if(st_game_encounter_boarding_yield(g))actions[n++]=ST_ENC_ACTION_PLUNDER;
        if(st_game_encounter_can_jettison(g))actions[n++]=ST_ENC_ACTION_JETTISON;
        return n;
    }
    if(e->session.phase==ST_ENC_WON){
        actions[0]=ST_ENC_ACTION_IGNORE;
        actions[1]=ST_ENC_ACTION_SALVAGE;
        if(st_game_encounter_can_jettison(g)){actions[2]=ST_ENC_ACTION_JETTISON;return 3u;}
        return 2u;
    }
    if(can_board(g)){
        actions[0]=ST_ENC_ACTION_BOARD;actions[1]=ST_ENC_ACTION_ATTACK;
        return 2u;
    }
    if(e->session.opponent_fleeing){
        actions[0]=ST_ENC_ACTION_IGNORE;actions[1]=ST_ENC_ACTION_ATTACK;
        return 2u;
    }
    if(e->session.hostile){
        actions[0]=ST_ENC_ACTION_ATTACK;
        actions[1]=ST_ENC_ACTION_FLEE;
        if(e->kind==ST_ENC_MANTIS && g->campaign.artifact){actions[2]=ST_ENC_ACTION_GIVE_ARTIFACT;return 3u;}
        if((e->kind==ST_ENC_POLICE || e->kind==ST_ENC_CUSTOMS) && !e->session.opponent_fleeing){
            uint8_t n=2u;
            if(g->police_score>-70)actions[n++]=ST_ENC_ACTION_YIELD;
            return n;
        }
        if(st_game_encounter_can_surrender(g)){
            actions[2]=ST_ENC_ACTION_SURRENDER;
            return 3u;
        }
        return 2u;
    }
    actions[1]=ST_ENC_ACTION_ATTACK;
    if(e->kind==ST_ENC_POLICE){
        if(e->session.police_pass || e->session.opponent_fleeing){actions[0]=ST_ENC_ACTION_IGNORE;return 2u;}
        actions[0]=ST_ENC_ACTION_INSPECT;
        actions[2]=ST_ENC_ACTION_FLEE;
        if(st_game_encounter_bribe(g)){
            actions[3]=ST_ENC_ACTION_BRIBE;
            return 4u;
        }
        return 3u;
    }
    actions[0]=ST_ENC_ACTION_IGNORE;
    offer=st_game_encounter_trade_direction(g);
    if(offer==ST_ENC_ACTION_IGNORE || !st_game_encounter_select_good(g,offer,1u,0u,selected))return 2u;
    actions[2]=offer;
    return 3u;
}
