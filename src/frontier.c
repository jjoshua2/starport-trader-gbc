/* The Broken Relay, controller-independent expedition rules.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 96
#endif
#include "frontier.h"
#include "scenario_rules.h"
#include "lifetime.h"
#include "campaign.h"
#include "experiment.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include <string.h>

/* Edges are directed bitsets. Zero is the original side of the portal,
 * never an index in the array of 120 home systems. */
#define H F_BIT(F_HAVEN)
#define V F_BIT(F_VALE)
#define C F_BIT(F_CAIRN)
#define E F_BIT(F_EMBER)
#define S F_BIT(F_SPIRE)
#define D F_BIT(F_DAWN)
static const STFrontierPort st_front_ports[F_PORTS]={
    {0,0,0,H,0},{2,2,5,V|C,0},{6,1,2,H|C|E,2},{9,3,6,H|V|E|S,3},
    {12,1,3,V|C,6},{14,3,7,C|D,7},{17,1,4,S,1}
};
void st_front_info(uint8_t port,STFrontierPort *out) ST_GAME_BANKED {
    *out=st_front_ports[port<F_PORTS?port:0u];
}
static uint8_t landed(const STGame *g){
    return g->frontier.charter && g->hull && !g->game_over &&
        !g->encounter.active && !g->encounter.arrival_pending;
}
uint8_t st_front_allowed(const STFrontierRecord *p,uint8_t c) ST_GAME_BANKED {
    uint8_t mask=p->clears&15u;
    if(c==F_PATH || c==F_LIFE)return 1u;
    if(c==F_SILENT)return mask!=0u;
    return c==F_SHIELD && (mask&(mask-1u));
}
uint8_t st_front_license(const STFrontierRecord *r,uint8_t item) ST_GAME_BANKED {
    if(item==F_SURVEY)return r->clears&1u;
    if(item==F_CRADLE)return r->clears&2u;
    return item==F_RIG && (r->clears&4u);
}
uint8_t st_front_valid(const STGame *g,uint16_t wins) ST_GAME_BANKED {
    const STFrontier *f=&g->frontier;
    uint8_t i,item;
    for(i=0;i<ST_SLOTS;i++)if(g->gadget[i]>=F_SURVEY){
        item=(uint8_t)g->gadget[i];
        if(!f->charter || i>=st_shiptypes[g->ship_type].gadget_slots ||
           !st_front_license(&f->record,item))return 0u;
    }
    for(i=0;i<4u;i++){
        if(!!(f->record.stories&(3u<<(2u*i)))!=!!(f->record.clears&(1u<<i)))return 0u;
    }
    if((f->record.results&~f->record.attempted) || f->record.explored>63u)return 0u;
    if((f->record.clears&~f->record.attempted) || f->record.attempted>15u ||
       (f->record.attempted && !wins))return 0u;
    if(!f->charter)return !f->here && !f->passengers && !f->stage;
    if(!wins || f->charter>F_SHIELD || !st_front_allowed(&f->record,f->charter) ||
       !(f->record.attempted&F_BIT(f->charter)) || f->origin>=ST_SYSTEMS ||
       f->gate>=ST_SYSTEMS || f->gate==f->origin || f->stage>F_FAILED ||
       f->here>=F_PORTS || f->job>2u || f->issuer>2u || f->receipt>3u ||
       f->relation>F_DEAD || f->patron>2u || f->ember>F_LOST || f->passengers>4u ||
       f->loss>F_DAMAGE || f->finish>2u || f->turns>8u || f->hops>5u || f->race>3u || f->rival>1u || f->control>2u ||
       (f->manifest && (f->charter!=F_SILENT || !g->cargo[ST_GOOD_CRYSTALS])) ||
       (f->stage==F_WON && !(f->record.clears&F_BIT(f->charter))))return 0u;
    if(f->manifest>2u || f->proof>2u || f->compact>1u || f->relay>2u ||
       f->restock>2u || f->rotation>1u || f->scan>1u || f->known>63u ||
       (f->visited&~f->known) || (f->visited&~f->record.explored) ||
       (f->passengers && f->ember!=F_RESCUE) || (f->ember && f->turns) ||
       (f->foe && (f->charter!=F_SHIELD || f->here!=F_SPIRE ||
                   f->stage!=F_COUNCIL || f->relation!=F_HOSTILE || f->foe>90u)) ||
       (f->relation==F_DEAD && (f->charter!=F_SHIELD || !(f->known&D))) ||
       (f->finish && f->stage!=F_WON) || (f->stage==F_FAILED)!=!!f->loss)return 0u;
    for(i=0;i<3u;i++)if(f->standing[i]>3u)return 0u;
    if(f->stage==F_WON && (!f->proof || !f->compact || !f->control || !f->relay ||
       !(f->visited&D) || (f->charter==F_SHIELD && f->relation!=F_DEAD) ||
       (f->charter==F_LIFE && f->ember!=F_RESCUE) ||
       !(f->record.stories&F_BIT(f->control+2u*(f->charter-1u)))))return 0u;
    if(f->here)return g->current==f->gate && (f->known&F_BIT(f->here)) &&
        !g->encounter.active && !g->encounter.arrival_pending && f->stage>=F_WARNING &&
        (f->here!=F_EMBER || !f->ember);
    return !f->passengers && !f->manifest && f->stage!=F_CUT && f->stage!=F_RELAY;
}
uint8_t st_front_begin(STGame *g,uint8_t charter,uint16_t wins) ST_GAME_BANKED {
    STFrontier *f=&g->frontier;
    uint8_t i,d,nearest=255u,target=ST_SYSTEMS;
    if(!wins || f->charter || g->days || g->galaxy.scenario || !st_front_allowed(&f->record,charter))
        return F_LOCKED;
    for(i=0;i<ST_SYSTEMS;i++)if(i!=g->current){
        d=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]);
        if(d && d<=g->fuel && d<nearest && !st_is_wormhole_route(&g->galaxy,g->current,i)){
            nearest=d;target=i;
        }
    }
    if(target==ST_SYSTEMS)return F_ROUTE;
    f->charter=charter;f->origin=g->current;f->gate=target;
    f->record.attempted|=F_BIT(charter);
    f->rival=target&1u;
    memset(f->stock,4,sizeof(f->stock));
    for(i=1;i<F_PORTS;i++)f->stock[i-1u][st_front_ports[i].export_good]=12u;
    if(charter==F_SILENT){
        g->galaxy.scenario=ST_RULE_POLICE;
        g->career_extension[ST_NG_CAREER_BYTE]=1u;
    }
    return F_OK;
}
static void support(STFrontier *f,uint8_t faction){
    if(f->standing[faction]<3u)++f->standing[faction];
}
static void fail(STFrontier *f,uint8_t why){
    f->loss=why;f->stage=F_FAILED;f->manifest=0u;f->foe=0u;
}
/* Even a singularity consumes a voyage. No UI path owns a countdown. */
void st_front_clock(STGame *g) ST_GAME_BANKED {
    STFrontier *f=&g->frontier;
    uint8_t p,k;
    if(f->race && !--f->race && f->relation==F_RACE)f->relation=F_BEATEN;
    if(f->job && !f->hops){f->job=0u;f->receipt=3u;}
    else if(f->job)--f->hops;
    if(f->turns && !--f->turns && !f->ember){
        f->ember=F_LOST;
        if(f->charter==F_LIFE && f->stage==F_CUT)fail(f,F_TIME);
    }
    if(++f->restock==3u){
        f->restock=0u;f->rotation^=1u;
        for(p=1u;p<F_PORTS;p++){
            if(p==F_EMBER && f->ember)continue;
            for(k=0;k<ST_GOODS;k++){
                uint8_t *q=&f->stock[p-1u][k];
                if(*q<(st_front_ports[p].export_good==k?12u:4u))++*q;
            }
        }
    }
}
static uint8_t isolated(const STFrontier *f){
    return f->stage==F_CUT || f->stage==F_RELAY || (f->stage==F_FAILED && !f->relay);
}
uint8_t st_front_route(const STGame *g,uint8_t to) ST_GAME_BANKED {
    const STFrontier *f=&g->frontier;
    if(!landed(g) || to>=F_PORTS || g->current!=f->gate || f->stage<F_GATE ||
       f->here==to || f->foe)return F_ROUTE;
    if(!to){
        if(f->here!=F_HAVEN || isolated(f) || f->passengers || f->job)return F_CLOSED;
        return F_OK;
    }
    if(!f->here && (st_reactor_active(g) || st_tribbles(g) || g->wild.status==1u))return F_BUSY;
    if(!(f->known&F_BIT(to)) || !(st_front_ports[f->here].edges&F_BIT(to)))return F_ROUTE;
    if(to==F_EMBER && (f->ember || f->turns==1u))return F_CLOSED;
    return F_OK;
}
static void remove_goods(STGame *g,uint8_t k,uint8_t n){
    uint16_t old=g->cargo[k];
    g->cargo[k]-=n;
    g->cost_basis[k]=g->cost_basis[k]*g->cargo[k]/old;
}
uint8_t st_front_seizure(const STGame *g,uint8_t to) ST_GAME_BANKED {
    return to==F_CAIRN && g->frontier.manifest==1u &&
           !st_game_has_gadget(g,ST_GADGET_SMUGGLER);
}
uint8_t st_front_fly(STGame *g,uint8_t to) ST_GAME_BANKED {
    STFrontier *f=&g->frontier;
    uint8_t rc=st_front_route(g,to),from=f->here;
    if(rc)return rc;
    /* Relay ferries supply propellant and cover operating costs. Clocks,
     * markets and the same ship/hold follow the captain. */
    if(g->days<65535u)++g->days;
    st_lifetime_increment(g,ST_VOYAGES);
    st_campaign_advance(g);st_experiment_advance(g,1u);st_boss_advance(g);
    st_advance_worlds(&g->galaxy,g->difficulty);
    st_front_clock(g);
    f->here=to;
    if(!to){st_game_quotes(g);return F_OK;}
    if(f->stage==F_GATE)f->stage=F_WARNING;
    f->visited|=F_BIT(to);f->record.explored|=F_BIT(to);
    if(f->here==F_HAVEN && f->passengers){
        f->passengers=0u;support(f,F_WARDENS);
    }
    if(f->manifest){
        if(to==F_EMBER)f->manifest=2u;
        if(st_front_seizure(g,to)){
            remove_goods(g,ST_GOOD_CRYSTALS,1u);fail(f,F_SEIZED);return F_SEIZED;
        }
    }
    if(from==F_EMBER && f->ember && f->turns)f->turns=0u;
    return F_OK;
}
static void pay(STGame *g,uint16_t cash){
    if(g->credits>ST_MAX_CREDITS-cash)g->credits=ST_MAX_CREDITS;
    else g->credits+=cash;
}
uint8_t st_front_job(STGame *g,uint8_t job) ST_GAME_BANKED {
    STFrontier *f=&g->frontier;
    if(!landed(g) || !f->here || f->foe || job>2u)return F_ROUTE;
    if(!job && f->job){f->receipt=3u;f->job=0u;return F_OK;}
    if(!job)return F_ROUTE;
    if(!f->job){
        if(f->here!=F_HAVEN || f->stage<F_CUT)return F_ROUTE;
        f->job=job;f->hops=5u;f->scan=0u;f->receipt=0u;
        f->issuer=job==1u?F_LEAGUE:(f->rotation?F_WARDENS:F_FREE);
        return F_OK;
    }
    if(f->job!=job)return F_BUSY;
    if(job==F_SUPPLY){
        if(f->here!=F_CAIRN)return F_ROUTE;
        if(g->cargo[0]<2u)return F_NEED;
        remove_goods(g,0u,2u);
    }else{
        if(!f->scan && f->here==F_VALE){f->scan=1u;return F_OK;}
        if(!f->scan || f->here!=F_CAIRN)return F_ROUTE;
    }
    /* A paid League delivery creates a local relief corridor. This opens
     * Cairn's exports while the other ports still need the relay. */
    pay(g,job==F_SUPPLY?240u:180u);
    support(f,f->issuer);f->receipt=f->job;f->job=0u;
    return F_OK;
}
uint8_t st_front_embargo(const STFrontier *f,uint8_t port) ST_GAME_BANKED {
    return isolated(f) && port>=F_VALE && port<=F_SPIRE &&
        !(port==F_CAIRN && f->standing[F_LEAGUE]>(f->patron==F_LEAGUE));
}
uint16_t st_front_quote(const STGame *g,uint8_t k,uint8_t sell) ST_GAME_BANKED {
    static const uint16_t base[]={32,245,92,325,265,1120,645,810,3000,5100};
    const STFrontier *f=&g->frontier;
    uint16_t price;
    if(!f->here || k>=ST_GOODS || (f->here==F_EMBER && f->ember))return 0u;
    if(!sell && st_front_embargo(f,f->here) && k==(f->charter==F_SHIELD?3u:6u))return 0u;
    price=base[k];
    if(st_front_ports[f->here].export_good==k)price-=price/4u;
    if(f->here==F_CAIRN && (k==0u || k==2u))price+=price/3u;
    if(f->here==F_DAWN && f->stage==F_WON && k==(f->control==1u?6u:7u))price/=2u;
    if(!sell && f->here==F_DAWN && f->relation==F_ALLY)price-=price/10u;
    if(!sell && f->standing[F_LEAGUE]>=2u)price-=price/20u;
    return sell?price-price/6u:price;
}
/* The quote is constant within an order. Validate the entire quantity
 * before moving any credits, stock or cargo. Seals expire with the stage. */
uint8_t st_front_limit(const STGame *g,uint8_t k,uint8_t sell,uint8_t *limit) ST_GAME_BANKED {
    const STFrontier *f=&g->frontier;
    uint16_t q=st_front_quote(g,k,sell);
    uint8_t n;
    *limit=0u;
    if(!landed(g) || f->foe || !q)return F_BLOCKED;
    if(sell){
        uint8_t sealed=k==ST_GOOD_CRYSTALS && f->manifest?1u:
            k==ST_GOOD_FOOD && f->charter==F_LIFE && f->stage==F_CUT && f->proof?3u:0u;
        if(g->cargo[k]<=sealed)return sealed?F_LOCKED:F_NEED;
        n=g->cargo[k]-sealed;
    }else{
        uint32_t cash=st_game_spendable(g);
        uint8_t space=st_game_market_buy_space(g);
        n=f->stock[f->here-1u][k];
        if(!n)return F_SOLD;
        if(!space)return F_SPACE;
        if(space<n)n=space;
        if(cash<q)return F_FUNDS;
        if(cash<(uint32_t)n*q)n=(uint8_t)(cash/q);
    }
    *limit=n;
    return F_OK;
}
uint8_t st_front_order(STGame *g,uint8_t k,uint8_t sell,uint8_t units) ST_GAME_BANKED {
    uint8_t max,rc=st_front_limit(g,k,sell,&max);
    uint16_t q;
    if(rc)return rc;
    if(!units || units>max)return F_NEED;
    q=st_front_quote(g,k,sell);
    if(sell){
        /* Preserve the existing per-unit cost basis rounding and ledger. */
        while(units--){
            uint32_t balance=g->credits,basis=g->cost_basis[k];
            remove_goods(g,k,1u);pay(g,q);
            st_lifetime_sale(g,g->credits-balance,basis-g->cost_basis[k]);
        }
    }else{
        uint32_t total=(uint32_t)q*units;
        g->credits-=total;g->frontier.stock[g->frontier.here-1u][k]-=units;
        g->cargo[k]+=units;g->cost_basis[k]+=total;
    }
    return F_OK;
}
uint8_t st_front_trade(STGame *g,uint8_t k,uint8_t sell) ST_GAME_BANKED {
    return st_front_order(g,k,sell,1u);
}
uint8_t st_front_fit(STGame *g,uint8_t item,uint8_t buy) ST_GAME_BANKED {
    uint8_t i,slot=ST_SLOTS;
    uint32_t cost;
    if(!landed(g) || g->frontier.here!=F_HAVEN || !st_front_license(&g->frontier.record,item))return F_LOCKED;
    for(i=0u;i<st_shiptypes[g->ship_type].gadget_slots;i++){
        if(g->gadget[i]==(int8_t)item)return F_SLOT;
        if(g->gadget[i]<0)slot=i;
    }
    if(slot==ST_SLOTS)return F_SLOT;
    if(item==F_CRADLE && st_game_hold(g)+2u>st_game_cargo_bays(g))return F_SPACE;
    cost=st_gadgets[item].price;
    if(g->debt || st_game_spendable(g)<cost)return F_FUNDS;
    if(buy){g->credits-=cost;g->gadget[slot]=(int8_t)item;}
    return F_OK;
}

/* The rival's cutter has a fixed 75 hull. Missed claim races add one
 * armour plate. A broken defence ends the charter, never the base save. */
static uint8_t duel(STGame *g,uint8_t act){
    STFrontier *f=&g->frontier;
    uint16_t strike=0u;
    uint8_t i,damage=14u;
    if(act==F_RETREAT && f->foe){
        f->foe=0u;f->relation=F_FLED;fail(f,F_WITHDRAW);return F_OK;
    }
    if(act!=F_FIGHT && !(act==F_SPECIAL && f->foe))return F_ROUTE;
    /* The mid-fight broadside is announced before choosing a response. */
    if(f->foe==45u)damage=28u;
    for(i=0u;i<ST_SLOTS;i++)if(g->weapon[i]>=0)strike+=st_weapons[(uint8_t)g->weapon[i]].power;
    if(!strike)return F_WEAPON;
    if(act==F_SPECIAL){strike=(strike+1u)/2u;damage=7u;}
    if(!f->foe){
        f->foe=f->relation==F_BEATEN?90u:75u;f->relation=F_HOSTILE;
    }
    if(strike>=f->foe){
        f->foe=0u;f->relation=F_DEAD;f->compact=1u;f->known|=D;
        if(g->kills<UINT32_MAX)++g->kills;
        support(f,F_WARDENS);return F_OK;
    }
    f->foe-=(uint8_t)strike;
    for(i=0;i<ST_SLOTS && damage;i++){
        if(g->shield_strength[i]>=damage){g->shield_strength[i]-=damage;damage=0u;}
        else{damage-=(uint8_t)g->shield_strength[i];g->shield_strength[i]=0u;}
    }
    if(g->hull<=damage){g->hull=1u;f->relation=F_FLED;fail(f,F_DAMAGE);}
    else g->hull-=damage;
    return F_OK;
}
static uint8_t evacuate(STGame *g,uint8_t act){
    STFrontier *f=&g->frontier;
    uint8_t seats=act==F_SPECIAL?1u:4u,rc;
    if(f->ember || !f->turns)return F_TIME;
    if(act!=F_SITE && act!=F_SPECIAL && act!=F_ALT)return F_ROUTE;
    if(act==F_SPECIAL && !st_game_has_gadget(g,F_CRADLE))return F_SLOT;
    if(act!=F_ALT && st_game_hold(g)+seats>st_game_cargo_bays(g))return F_SPACE;
    if(act==F_ALT && f->charter==F_LIFE)return F_LOCKED;
    /* Resolve Ember at departure, before the last ferry ticks the loss
     * clock. A rejected route must leave the settlement available. */
    f->ember=act==F_ALT?F_SALVAGE:F_RESCUE;
    rc=st_front_fly(g,F_CAIRN);
    if(rc){f->ember=0u;return rc;}
    if(act==F_ALT){pay(g,450u);support(f,F_LEAGUE);}
    else f->passengers=seats;
    return F_OK;
}
static uint8_t at_vale(STGame *g,uint8_t act){
    STFrontier *f=&g->frontier;
    if(f->proof || f->manifest || (act!=F_SITE && act!=F_SPECIAL))return F_ROUTE;
    if(act==F_SPECIAL && (f->charter!=F_PATH || !st_game_has_gadget(g,F_SURVEY)))return F_SLOT;
    if(f->charter==F_SILENT){
        if(st_game_hold(g)>=st_game_cargo_bays(g))return F_SPACE;
        ++g->cargo[ST_GOOD_CRYSTALS];f->manifest=1u;
    }else if(f->charter==F_LIFE){
        if(g->cargo[ST_GOOD_FOOD]<3u)return F_NEED;
        f->proof=1u;
    }else{
        f->proof=act==F_SPECIAL?2u:1u;
        if(f->charter==F_PATH && f->patron==F_FREE)f->compact=1u;
    }
    return F_OK;
}
static uint8_t at_cairn(STGame *g,uint8_t act){
    STFrontier *f=&g->frontier;
    if(f->stage==F_FAILED && !f->relay && act==F_SITE){
        f->relay=1u;return F_OK; /* manual exit, no campaign credit */
    }
    if(f->stage==F_CUT && act==F_SITE){
        if(f->charter==F_SILENT){
            if(!f->manifest || !g->cargo[ST_GOOD_CRYSTALS])return F_NEED;
            remove_goods(g,ST_GOOD_CRYSTALS,1u);f->manifest=0u;f->proof=1u;
        }else if(!f->proof)return F_NEED;
        if(f->charter==F_LIFE){
            if(g->cargo[ST_GOOD_FOOD]<3u || f->ember!=F_RESCUE || f->passengers)return F_NEED;
            remove_goods(g,ST_GOOD_FOOD,3u);
        }
        f->stage=F_RELAY;return F_OK;
    }
    if(f->stage!=F_RELAY || (act!=F_SITE && act!=F_ALT && act!=F_SPECIAL))return F_ROUTE;
    if(act==F_SPECIAL){
        if(!st_game_has_gadget(g,F_RIG))return F_SLOT;
        if(st_game_spendable(g)<150u)return F_FUNDS;
        g->credits-=150u;pay(g,650u);
    }
    if(act==F_ALT){pay(g,300u);support(f,F_LEAGUE);}
    else support(f,F_WARDENS);
    f->relay=act==F_ALT?2u:1u;f->known|=S;f->stage=F_COUNCIL;
    return F_OK;
}
uint8_t st_front_act(STGame *g,uint8_t act) ST_GAME_BANKED {
    STFrontier *f=&g->frontier;
    if(!landed(g) || (f->stage==F_WON && f->here!=F_EMBER))return F_ROUTE;
    if(f->foe)return duel(g,act);
    if(act==F_ABORT && f->stage>=F_CUT && f->stage<=F_COUNCIL){
        if(f->manifest)remove_goods(g,ST_GOOD_CRYSTALS,1u);
        fail(f,F_WITHDRAW);return F_OK;
    }
    if(!f->here){
        if(f->stage==F_LEAD && g->current==f->origin && act==F_INVESTIGATE){
            f->stage=F_SCAN;f->race=3u;return F_OK;
        }
        if(f->stage==F_SCAN && g->current==f->gate && (act==F_PUBLISH || act==F_RESERVE)){
            f->patron=act==F_PUBLISH?F_FREE:F_LEAGUE;support(f,f->patron);
            if(f->race && act==F_PUBLISH && f->charter!=F_SHIELD)f->relation=F_ALLY;
            if(f->relation==F_RACE)f->relation=F_HOSTILE;
            f->race=0u;f->stage=F_GATE;f->known=H;return F_OK;
        }
        return F_ROUTE;
    }
    if(f->here==F_HAVEN && f->stage==F_WARNING && act==F_COMMIT){
        if(f->charter==F_SHIELD && g->weapon[0]<0 && g->weapon[1]<0 && g->weapon[2]<0)return F_WEAPON;
        f->stage=F_CUT;f->known|=V|C|E;f->turns=8u;
        if(f->relation==F_RACE)f->relation=F_HOSTILE;
        return F_OK;
    }
    if(f->here==F_EMBER)return evacuate(g,act);
    if(f->here==F_VALE && f->stage==F_CUT)return at_vale(g,act);
    if(f->here==F_CAIRN)return at_cairn(g,act);
    if(f->stage!=F_COUNCIL)return F_ROUTE;
    if(f->here==F_SPIRE && !(f->known&D)){
        if(f->charter==F_SHIELD)return duel(g,act);
        {
            if(act!=F_TREATY && act!=F_ALT)return F_ROUTE;
            if(act==F_ALT && f->standing[F_FREE]<2u && f->relation!=F_ALLY && f->proof!=2u)return F_LOCKED;
            if(f->patron==F_LEAGUE && f->charter==F_PATH && !f->compact)return F_NEED;
            f->relation=act==F_ALT?F_ALLY:F_SPARED;
            f->compact=1u;
        }
        f->known|=D;return F_OK;
    }
    if(f->here==F_VALE && f->charter==F_PATH && !f->compact && act==F_TREATY){
        f->compact=1u;return F_OK;
    }
    if(f->here!=F_DAWN || !f->compact || !f->proof || !f->relay ||
       (act!=F_DECIDE && act!=F_GRANT) || (f->charter==F_SHIELD && f->relation!=F_DEAD))return F_ROUTE;
    f->control=act==F_DECIDE?1u:2u;
    f->stage=F_WON;f->record.clears|=F_BIT(f->charter);
    f->record.stories|=F_BIT(f->control+2u*(f->charter-1u));
    return F_OK;
}
