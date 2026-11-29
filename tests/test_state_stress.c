/* Deterministic controller-neutral play and SRAM stress checks.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "game.h"
#include "crew.h"
#include "recovery.h"
#include "save_codec.h"
#include "rare_encounters.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SEEDS 120u
#define TURNS 420u

enum {
    BUY, SELL, REFUEL, REPAIR, BORROW, REPAY, SHIP, FIT, REMOVE,
    WARP, HIRE, DISMISS, POD, COVERAGE, ORBIT_ACTION, ORBIT_TRADE
};
typedef struct {
    uint8_t action, item, extra;
    uint16_t amount;
} Command;

static STGame game, replay, before, previous_save, recovered;
static STHighScores scores, previous_scores, restored_scores;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint32_t seed, random_state;
static unsigned turn, total_turns, warps, contacts, saves, rollbacks, refusals;
static unsigned policies, paid_warps;
static Command current;

static void require(int condition, const char *description){
    if(condition)return;
    fprintf(stderr,"seed=%" PRIu32 " turn=%u action=%u parameters=%u,%u,%u: %s\n",
            seed,turn,current.action,current.item,current.extra,current.amount,description);
    abort();
}

/* Separate RNG so selecting controller inputs never changes the game RNG. */
static uint16_t draw(uint16_t bound){
    random_state^=random_state<<13;
    random_state^=random_state>>17;
    random_state^=random_state<<5;
    return (uint16_t)(random_state%bound);
}

static uint8_t choose_destination(void){
    uint8_t step,start=(uint8_t)draw(ST_SYSTEMS);
    if(draw(4u)==0u)return (uint8_t)draw(ST_SYSTEMS+3u);
    for(step=0;step<ST_SYSTEMS;step++){
        uint8_t to=(uint8_t)((start+step)%ST_SYSTEMS);
        if(to==game.current)continue;
        if(st_is_wormhole_route(&game.galaxy,game.current,to) ||
           st_travel_distance(&game.galaxy.systems[game.current],
                               &game.galaxy.systems[to])<=game.fuel)return to;
    }
    return start;
}

static void choose_command(void){
    static const uint8_t choices[]={
        BUY, BUY, SELL, SELL, REFUEL, REPAIR, BORROW, REPAY, SHIP, FIT, REMOVE,
        WARP, WARP, WARP, HIRE, DISMISS, POD, COVERAGE
    };
    static const uint8_t contacts_choices[]={
        ST_ENC_ACTION_ATTACK, ST_ENC_ACTION_FLEE, ST_ENC_ACTION_FLEE, ST_ENC_ACTION_IGNORE,
        ST_ENC_ACTION_INSPECT, ST_ENC_ACTION_BRIBE, ST_ENC_ACTION_SURRENDER, ST_ENC_ACTION_SALVAGE,
        ST_ENC_ACTION_BOARD,
        255u
    };
    static const uint8_t rare_choices[]={
        ST_ENC_ACTION_MEET, ST_ENC_ACTION_DRINK, ST_ENC_ACTION_LOOT, ST_ENC_ACTION_YIELD,
        ST_ENC_ACTION_ATTACK, ST_ENC_ACTION_FLEE, ST_ENC_ACTION_IGNORE, 255u
    };
    if(game.encounter.active){
        if(draw(5u)==0u){
            current.action=ORBIT_TRADE;
            current.item=draw(2u)==0u ? ST_ENC_ACTION_BUY : ST_ENC_ACTION_SELL;
            current.extra=(uint8_t)draw(ST_GOODS+1u);
        }else{
            current.action=ORBIT_ACTION;
            current.item=game.encounter.kind>=ST_ENC_MARIE ?
                rare_choices[draw(sizeof(rare_choices))] : contacts_choices[draw(sizeof(contacts_choices))];
        }
        return;
    }
    current.action=choices[draw(sizeof(choices))];
    current.item=(uint8_t)draw(ST_GOODS+2u);
    current.extra=(uint8_t)draw(ST_SLOTS+1u);
    current.amount=draw(5u)==0u ? UINT16_MAX : draw(31u);
    switch(current.action){
        case WARP: current.item=choose_destination(); break;
        case SHIP: current.item=(uint8_t)draw(ST_SHIPS+1u); break;
        case FIT:
        case REMOVE: current.item=(uint8_t)draw(ST_EQUIP_GADGET+2u); break;
        case HIRE:
        case DISMISS: current.item=(uint8_t)draw(ST_CREW_ROLES+1u); break;
        case BORROW:
        case REPAY: current.amount=draw(2001u); break;
        default: break;
    }
}

static uint32_t run_command(STGame *g){
    switch(current.action){
        case BUY: return st_game_buy(g,current.item,current.amount);
        case SELL: return st_game_sell(g,current.item,current.amount);
        case REFUEL: return st_game_refuel(g,(uint8_t)current.amount);
        case REPAIR: return st_game_repair(g,current.amount);
        case BORROW: return st_game_borrow(g,current.amount);
        case REPAY: return st_game_repay(g,current.amount);
        case SHIP: return st_game_purchase_ship(g,current.item);
        case FIT: return st_game_buy_equipment(g,current.item,current.extra);
        case REMOVE: return st_game_sell_equipment(g,current.item,current.extra);
        case WARP: return st_game_travel(g,current.item);
        case HIRE: return st_crew_hire(g,current.item);
        case DISMISS: return st_crew_dismiss(g,current.item);
        case POD: return st_recovery_buy_pod(g);
        case COVERAGE: return st_recovery_toggle_insurance(g);
        case ORBIT_ACTION: return st_game_encounter_action(g,current.item);
        case ORBIT_TRADE: return st_game_encounter_trade(g,current.item,current.extra);
        default: abort();
    }
}

static int failed(uint32_t result){
    if(current.action==ORBIT_ACTION || current.action==ORBIT_TRADE)
        return result==ST_ENC_OUTCOME_INVALID;
    if(current.action==BORROW || current.action==REPAY)return result==0u;
    return result!=ST_TRADE_OK;
}

static void check_invariants(void){
    uint8_t item;
    require(game.current<ST_SYSTEMS,"current world outside the generated galaxy");
    require(game.ship_type<ST_BUYABLE_SHIPS,"invalid player ship");
    require(game.credits<=ST_MAX_CREDITS && game.debt<=ST_MAX_CREDITS,"credit or debt overflow");
    require(game.fuel<=st_game_fuel_tanks(&game),"fuel above tank capacity");
    require(game.hull<=st_game_hull_max(&game),"hull above capacity");
    require(game.hull>0u || game.game_over,"live commander has destroyed ship");
    require(st_game_hold(&game)<=st_game_cargo_bays(&game),"cargo above hold capacity");
    require(st_crew_valid(&game),"crew outgrew ship berths");
    require(game.trader_skill==st_game_effective_skill(&game,ST_SKILL_TRADER),
            "crew changes left a stale trader skill");
    require(!game.services.insurance || game.services.escape_pod,"insurance without a pod");
    for(item=0;item<ST_GOODS;item++){
        require(game.cargo[item] || !game.cost_basis[item],"empty cargo lot retained acquisition cost");
        require(!game.buy_price[item] || game.buy_price[item]>game.sell_price[item],
                "market bid at or above ask");
    }
    require(st_rare_valid(&game),"invalid rare encounter state");
    if(game.encounter.active){
        const STEncounterState *encounter=&game.encounter;
        require(!game.game_over && encounter->ticks_left<=ST_ROUTE_ROLLS,"invalid active encounter");
        require(encounter->kind>=ST_ENC_PIRATE && encounter->kind<=ST_ENC_CUSTOMS,"unknown opponent kind");
        require(encounter->session.player.hull==game.hull,"encounter and ship hulls diverged");
    }
}

static void check_transaction(uint32_t result){
    if(current.action==BUY){
        uint8_t item=current.item;
        require(item<ST_GOODS,"bought an unknown commodity");
        uint16_t bought=(uint16_t)(game.cargo[item]-before.cargo[item]);
        uint32_t price=(uint32_t)bought*before.buy_price[item];
        require(bought>0u && game.cargo[item]>before.cargo[item] && bought<=current.amount,
                "buying transferred the wrong cargo quantity");
        require(game.credits+price==before.credits && game.cost_basis[item]==before.cost_basis[item]+price,
                "buying did not charge the stock price");
        require(game.galaxy.systems[game.current].stock[item]+bought==
                before.galaxy.systems[before.current].stock[item],"buying did not consume stock");
    }else if(current.action==SELL){
        uint8_t item=current.item;
        require(item<ST_GOODS,"sold an unknown commodity");
        uint16_t sold=(uint16_t)(before.cargo[item]-game.cargo[item]);
        uint32_t balance=before.credits+(uint32_t)sold*before.sell_price[item];
        if(balance>ST_MAX_CREDITS)balance=ST_MAX_CREDITS;
        require(sold>0u && before.cargo[item]>game.cargo[item] && sold<=current.amount,
                "selling transferred the wrong cargo quantity");
        require(game.credits==balance,"selling did not pay the quoted price");
        require(game.galaxy.systems[game.current].stock[item]==before.galaxy.systems[before.current].stock[item],
                "selling changed local stock immediately");
    }else if(current.action==BORROW){
        require(game.credits==before.credits+result && game.debt==before.debt+result,
                "borrowing did not update cash and debt equally");
    }else if(current.action==REPAY){
        require(game.credits+result==before.credits && game.debt+result==before.debt,
                "repayment did not update cash and debt equally");
    }else if(current.action==HIRE){
        require(0,"hiring created a new preview contract");
    }else if(current.action==DISMISS){
        require(st_crew_count(&game)+1u==st_crew_count(&before),"dismissing did not free a berth");
    }else if(current.action==POD){
        require(game.services.escape_pod && before.credits==game.credits+ST_ESCAPE_POD_COST,
                "escape pod sale did not install and charge for the pod");
    }else if(current.action==COVERAGE){
        require(game.services.insurance!=before.services.insurance,"coverage status did not change");
        policies+=game.services.insurance;
    }else if(current.action==WARP){
        uint32_t fees=st_game_next_service_cost(&before);
        require(game.current==current.item && game.days==before.days+1u,
                "successful warp did not advance one day to the requested world");
        require(game.services.fees_paid==before.services.fees_paid+fees,"warp service fees were not recorded");
        warps++;
        contacts+=game.encounter.active;
        if(fees)paid_warps++;
    }
}

static void checkpoint(unsigned index){
    unsigned slot=index%2u;
    uint16_t offset;
    uint8_t bit=(uint8_t)(1u<<draw(8u));
    if(index%3u==0u)
        offset=(uint16_t)(2u*ST_SAVE_SLOT_BYTES+slot*ST_SAVE_SCORE_BYTES+draw(ST_SAVE_SCORE_BYTES));
    else if(index%3u==1u)
        offset=(uint16_t)(ST_SAVE_SERVICES_OFFSET+slot*ST_SAVE_SERVICE_BYTES+draw(ST_SAVE_SERVICE_BYTES));
    else
        offset=(uint16_t)(slot*ST_SAVE_SLOT_BYTES+draw(ST_SAVE_SLOT_BYTES));
    memset(&scores,0,sizeof(scores));
    snprintf(scores.entries[0].name,sizeof(scores.entries[0].name),"Stress career %u",index);
    scores.entries[0].ending=ST_SCORE_RETIRED;
    scores.entries[0].difficulty=game.difficulty;
    scores.entries[0].days=game.days;
    scores.entries[0].worth=(int32_t)game.credits-(int32_t)game.debt;
    st_save_store_profile_slots(ram,&game,&scores);
    memset(&replay,0xff,sizeof(replay));
    require(st_save_load_slots(&replay,ram),"published game did not load");
    require(memcmp(&replay,&game,sizeof(game))==0,"game changed across restart");
    require(st_save_load_scores_slots(&restored_scores,ram),"published rankings did not load");
    require(memcmp(&restored_scores,&scores,sizeof(scores))==0,"rankings changed across restart");
    saves++;

    ram[offset]^=bit;
    if(index==0u){
        require(!st_save_load_slots(&recovered,ram),"accepted a corrupt single copy");
    }else{
        require(st_save_load_slots(&recovered,ram),"corrupt latest save hid the intact copy");
        require(memcmp(&recovered,&previous_save,sizeof(recovered))==0,"rollback loaded the wrong game");
        require(st_save_load_scores_slots(&restored_scores,ram),"rollback lost intact rankings");
        require(memcmp(&restored_scores,&previous_scores,sizeof(scores))==0,
                "rollback paired the intact game with the wrong rankings");
        rollbacks++;
    }
    ram[offset]^=bit;
    memcpy(&previous_save,&game,sizeof(game));
    memcpy(&previous_scores,&scores,sizeof(scores));
}

int main(void){
    unsigned campaign;
    for(campaign=0;campaign<SEEDS;campaign++){
        unsigned save_index=0u;
        seed=UINT32_C(123123)+campaign*UINT32_C(7919);
        random_state=UINT32_C(0x459b812d)^seed;
        turn=0u;
        require(st_game_new(&game,seed,(uint8_t)(campaign%ST_DIFFICULTIES)),"galaxy generation failed");
        /* Include both ordinary starts and established careers with upgraded ships. */
        if(campaign%3u==0u)game.credits=400000u;
        memset(ram,0,sizeof(ram));
        checkpoint(save_index++);
        for(turn=1u;turn<=TURNS && !game.game_over;turn++){
            uint32_t result;
            memset(&current,0,sizeof(current));
            choose_command();
            memcpy(&before,&game,sizeof(game));
            result=run_command(&game);
            require(run_command(&replay)==result,"command replay returned a different outcome");
            require(memcmp(&replay,&game,sizeof(game))==0,"command replay diverged after restore");
            check_invariants();
            if(failed(result)){
                require(memcmp(&before,&game,sizeof(game))==0,"failed action changed game state");
                refusals++;
            }else check_transaction(result);
            if(turn%19u==0u || (game.encounter.active && !before.encounter.active) || game.game_over)
                checkpoint(save_index++);
            total_turns++;
        }
    }
    require(total_turns>=12000u && warps>=400u && contacts>=200u && saves>=500u &&
            rollbacks>=400u && refusals>=2000u && policies && paid_warps,
            "stress run did not reach its coverage minimums");
    printf("PASS: %u deterministic careers, %u commands (%u rejected), %u warps, "
           "%u encounters, %u SRAM restarts and %u rollbacks\n",
           SEEDS,total_turns,refusals,warps,contacts,saves,rollbacks);
    printf("PASS: %u insurance activations and %u warps charging service fees\n",
           policies,paid_warps);
    return 0;
}
