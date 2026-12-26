/* Emergency recovery and insurance for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 9
#endif

#include "recovery.h"
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#endif
#include "bank_rules.h"
#include "crew.h"
#include "campaign.h"
#include "boss_quests.h"
#include "experiment.h"
#include "cargo_quests.h"
#include <string.h>
#if defined(__SDCC) && defined(ST_ACHIEVEMENT_REVIEW)
/* Visual identity only. Read on a committed rescue, never on load. */
uint8_t st_lost_hull;
#endif

int32_t st_recovery_ship_value(const STGame *game) ST_GAME_BANKED {
    return st_game_ship_without_cargo(game,1u);
}

uint32_t st_recovery_premium(const STGame *game) ST_GAME_BANKED {
    STBank bank={0};
    bank.insurance=game->services.insurance;
    bank.no_claim=game->services.no_claim;
    return st_bank_insurance_daily(&bank,st_recovery_ship_value(game));
}

uint8_t st_recovery_pod_status(const STGame *game) ST_GAME_BANKED {
    if(game->encounter.active || game->game_over || game->services.escape_pod)
        return ST_TRADE_UNAVAILABLE;
    if(game->galaxy.systems[game->current].market.tech<st_shiptypes[0].min_tech)
        return ST_TRADE_UNAVAILABLE;
    if(st_game_spendable(game)<ST_ESCAPE_POD_COST)return ST_TRADE_NO_FUNDS;
    return ST_TRADE_OK;
}

uint8_t st_recovery_buy_pod(STGame *game) ST_GAME_BANKED {
    uint8_t status=st_recovery_pod_status(game);
    if(status!=ST_TRADE_OK)return status;
    game->credits-=ST_ESCAPE_POD_COST;
    game->services.escape_pod=1u;
    return ST_TRADE_OK;
}

uint8_t st_recovery_toggle_insurance(STGame *game) ST_GAME_BANKED {
    STBank bank={0};
    if(game->encounter.active || game->game_over)return ST_TRADE_UNAVAILABLE;
    bank.escape_pod=game->services.escape_pod;
    bank.insurance=game->services.insurance;
    bank.no_claim=game->services.no_claim;
    if(st_bank_set_insurance(&bank,(uint8_t)!bank.insurance)!=ST_BANK_OK)
        return ST_TRADE_UNAVAILABLE;
    game->services.insurance=bank.insurance;
    game->services.no_claim=bank.no_claim;
    return ST_TRADE_OK;
}

static uint8_t recover_ship(STGame *game){
    uint8_t i,refresh_market;
    int32_t payout;
    uint32_t shortage;
#ifdef ST_CHALLENGE_LAB
    uint16_t fee=st_lab_recovery_fee();
#else
    const uint16_t fee=500u;
#endif
    if(!game->services.escape_pod || game->game_over)return 0u;
    refresh_market=(uint8_t)(game->current==ST_EVENT_GEMULON &&
        game->campaign_extra.invasion>=1u && game->campaign_extra.invasion<ST_INVASION_FAILED &&
        (game->galaxy.systems[game->current].market.tech || game->galaxy.systems[game->current].market.politics));
    /* Encounter.c EscapeWithPod: lose the old hull, receive its insurance
     * valuation without cargo, pay 500 for a new Flea, and lose three days. */
    /* Value the lost hull against its own maximum, including Scarab. */
    if(game->services.insurance){
        payout=st_recovery_ship_value(game);
        if(payout>0)game->credits=(uint32_t)payout>ST_MAX_CREDITS-game->credits ?
            ST_MAX_CREDITS:game->credits+(uint32_t)payout;
    }
    if(game->credits>=fee)game->credits-=fee;
    else{
        shortage=fee-game->credits;
        game->debt=shortage>ST_MAX_CREDITS-game->debt?ST_MAX_CREDITS:game->debt+shortage;
        game->credits=0u;
    }
    game->days=game->days>65532u?65535u:(uint16_t)(game->days+3u);
    for(i=0u;i<3u;i++)st_campaign_advance(game);
    st_experiment_advance(game,3u);
    st_scarab_ship_replaced(game);
#if defined(__SDCC) && defined(ST_ACHIEVEMENT_REVIEW)
    st_lost_hull=game->ship_type;
#endif
    game->ship_type=0u;
    game->hull=st_shiptypes[game->ship_type].hull_strength;
    game->fuel=st_shiptypes[game->ship_type].fuel_tanks;
    memset(game->cargo,0,sizeof(game->cargo));
    memset(game->cost_basis,0,sizeof(game->cost_basis));
    for(i=0u;i<ST_SLOTS;i++){
        game->weapon[i]=-1;
        game->shield[i]=-1;
        game->shield_strength[i]=0u;
        game->gadget[i]=-1;
    }
    memset(&game->encounter,0,sizeof(game->encounter));
    game->services.escape_pod=0u;
    game->services.insurance=0u;
    game->services.no_claim=0u;
    game->services.crew_roles=0u;
    game->mercenaries.aboard[0]=game->mercenaries.aboard[1]=0u;
    st_campaign_lost_cargo(game);
    st_crew_refresh(game);
    /* Rescue's three days can finish the invasion after quotes were set
     * for arrival. Reprice only the locally changed market, after crew
     * and police-record adjustments; do not reroll unaffected ports. */
    if(refresh_market && game->campaign_extra.invasion==ST_INVASION_FAILED)
        st_game_quotes(game);
    return 1u;
}

/* Combat loss requires a genuinely destroyed hull. A reactor meltdown
 * destroys the ship independently of damage: Palm Travel() preserves the
 * actual hull for the insurance valuation and terminal score. */
uint8_t st_recovery_on_loss(STGame *game) ST_GAME_BANKED {
    if(game->hull)return 0u;
    return recover_ship(game);
}
uint8_t st_recovery_on_meltdown(STGame *game) ST_GAME_BANKED {
    if(game->cargo_quests.reactor!=ST_REACTOR_MELTDOWN ||
       game->encounter.active || game->game_over)return 0u;
    game->cargo_quests.reactor=0u;
    return recover_ship(game);
}
