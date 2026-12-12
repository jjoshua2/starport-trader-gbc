/* Host-only, deterministic long-career playtesting of the production engine.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * No fixture credits, forced wins, or game RNG lookahead.
 */
#include "game.h"
#ifdef ST_ACHIEVEMENT_LAB
#include "achievement_lab.h"
#endif
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#define ST_BOT_REPAIR_PRICE(n) st_lab_cost(n)
#else
#define ST_BOT_REPAIR_PRICE(n) (n)
#endif
#include "career.h"
#include "bank_rules.h"
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "crew.h"
#include "experiment.h"
#include "mercenary.h"
#include "news.h"
#include "rare_encounters.h"
#include "recovery.h"
#include "save_codec.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MERCHANT, PIRATE, NAVY, EXPLORER, POLICIES };
enum { STANDARD, HUNTER, RAIDER, SMUGGLER, QUEST_RUNNER };
static const char *const specialties[]={"","--bounty-hunter","--raider","--smuggler","--quest-runner"};
enum { HORNET=6 }; /* Ship catalog index for the patrol policy. */
static const char *const names[]={"merchant","pirate","navy","explorer"};
static const uint8_t skills[POLICIES][4]={{7,2,8,3},{7,7,3,3},{7,7,2,4},{7,4,4,5}};
enum { BUY, SELL, FUEL, REPAIR, BORROW, REPAY, SHIP, EQUIP, HIRE, DISMISS,
       POD, INSURANCE, NEWS, QUEST, WARP, JUMP, ACT, ORBIT, PLUNDER, JETTISON,
       FINISH, SELL_EQUIP, PREF, COMMANDS };
static const char *const commands[]={"buy","sell","fuel","repair","borrow","repay",
    "ship","equip","hire","dismiss","pod","insurance","news","quest","warp",
    "jump","encounter","orbit","plunder","jettison","finish","sell_equipment","preferences"};
#define EVENTS (ST_EVENT_EXPERIMENT_FAILED+1u)
#define KINDS (ST_ENC_CUSTOMS+1u)
#define ACTIONS (ST_ENC_ACTION_PLUNDER+1u)
#define OUTCOMES (ST_ENC_OUTCOME_BLACKMAIL+1u)
typedef struct { unsigned op,a,b; uint32_t qty; } Command;
typedef struct {
    unsigned bounties,trader_boards,trader_loot,controlled_sales,controlled_units;
    int64_t controlled_margin;
    unsigned monster_visits;
    /* Per-career observations. Stored worlds use index + 1 so zero is unknown. */
    uint8_t artifact_checked[ST_SYSTEMS],wormhole_checked[ST_SYSTEMS];
    uint8_t seen_scarab,offer_at[EVENTS];
    unsigned completed_jobs,missed_deadlines;
    uint64_t bounty_credits;
    unsigned attempted,accepted,rejected,voyages,contacts,saves,rollbacks,torn_writes,headlines;
    unsigned stock_checks,overflow_saves,peak_stock,peak_countdown_worlds,peak_overflow_worlds;
    unsigned ops[COMMANDS],refused[COMMANDS],offers[EVENTS],quests[EVENTS];
    unsigned kinds[KINDS],actions[ACTIONS],outcomes[OUTCOMES],worlds,defeat_kind,flea_start_applied;
    int32_t peak_port_worth;
    unsigned recovery_sales,recovery_ships,recovery_loans,mixed_loads,unfiltered_departures;
    unsigned planned_flea,cheap_surrenders,growth_upgrades,growth_legs,observed_legs;
    unsigned market_news,moon_trade_downs,artifact_contracts;
    unsigned moon_offer_visits,moon_offer_blocked,moon_finance_legs,risk_limited_legs;
    uint64_t risk_reserved;
    unsigned cash_milestone[5]; /* voyage index plus one; zero = not reached */
    uint64_t fuel_spend,repair_spend,ransom_quotes,surrender_basis;
} Stats;
typedef struct {
    uint32_t seed,seeds,max_voyages,max_days,max_commands,save_every,corrupt_every;
    unsigned policy,difficulty,trace,retire,smoke,coverage,competitive,flea_start,resilient,diagnose,capital,adaptive,informed,focused,specialty;
} Config;
static Config cfg={83837u,1u,100u,200u,12000u,53u,3u,POLICIES,ST_DIFFICULTIES,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u};
static STGame g,twin,before,prior,loaded;
static STHighScores scores,twin_scores,prior_scores,loaded_scores;
static uint8_t ram[ST_SAVE_RAM_BYTES],ram_before[ST_SAVE_RAM_BYTES],torn[ST_SAVE_RAM_BANK_BYTES];
static unsigned moon_hint,hire_day,deliberate_departure;
static uint16_t visits[ST_SYSTEMS],remembered[ST_SYSTEMS][ST_GOODS];
static Stats stats;
static const uint32_t cash_targets[5]={10000u,50000u,100000u,250000u,500000u};
/* Policy memory only, not game state or any hidden market data. */
static int32_t route_return[ST_SYSTEMS][ST_SYSTEMS];
static uint8_t route_samples[ST_SYSTEMS][ST_SYSTEMS];
static unsigned route_last_seen[ST_SYSTEMS];
static uint8_t reported_status[ST_SYSTEMS];
static unsigned reported_at[ST_SYSTEMS],price_seen_at[ST_SYSTEMS];
static uint8_t known_moon_seller[ST_SYSTEMS];
enum { FOCUS_FINANCE=1u, FOCUS_NEWS=2u, FOCUS_HULLS=4u, FOCUS_ARTIFACT=8u, FOCUS_RISK_BUDGET=16u,
       FOCUS_TRADE_LANE=64u, FOCUS_EXPLORE=128u }; /* 32 was used by the archived forward-market experiment. */
static uint8_t journey_pending,journey_origin,journey_target,journey_ship;
static int64_t journey_cash;
static void reset_trade_memory(void){
    memset(route_return,0,sizeof(route_return));
    memset(route_samples,0,sizeof(route_samples));
    memset(route_last_seen,0,sizeof(route_last_seen));
    journey_pending=0u;
}
static uint32_t seed,policy_rng;
static unsigned policy,difficulty,career_number;
static Command last;
static uint8_t skill_override[4];
#ifdef ST_ACHIEVEMENT_LAB
static STAchievementState achievement[POLICIES];
static unsigned destroyed_opponents;
#endif
static const uint8_t *starting_skills(void){return skill_override[0]?skill_override:skills[policy];}
static unsigned initial_budget(void){
#ifdef ST_CHALLENGE_LAB
    return st_lab_skill_budget;
#else
    return 20u;
#endif
}
static const char *challenge_name(void){
#ifdef ST_CHALLENGE_LAB
    return st_lab_requested_name();
#else
    return "classic";
#endif
}

static int capital_style(void);
static int focused_option(unsigned flag);
static void require(int ok,const char *why){
    if(ok)return;
    fprintf(stderr,"FAIL career=%u seed=%" PRIu32 " policy=%s difficulty=%u command=%u %s(%u,%u,%" PRIu32 ")"
        " world=%u day=%u cash=%" PRIu32 " debt=%" PRIu32 " fuel=%u hull=%u rng=%" PRIu32 " policy_rng=%" PRIu32 ": %s\n",
        career_number,seed,names[policy],difficulty,stats.attempted,commands[last.op],last.a,last.b,last.qty,
        g.current,g.days,g.credits,g.debt,g.fuel,g.hull,g.galaxy.rng_state,policy_rng,why);
    fprintf(stderr,"Replay gameplay: build/test_playthrough --seed %" PRIu32 " --policy %s --difficulty %u"
        " --max-voyages %" PRIu32 " --max-days %" PRIu32 " --max-commands %" PRIu32
        " --save-every %" PRIu32 " --corrupt-every %" PRIu32 "%s%s%s --trace\n",
        seed,names[policy],difficulty,cfg.max_voyages,cfg.max_days,cfg.max_commands,
        cfg.save_every,cfg.corrupt_every,cfg.retire?" --retire-at-budget":"",cfg.coverage?" --coverage":"",
        cfg.competitive?" --competitive":"");
    if(skill_override[0])fprintf(stderr,"Additional replay option: --skills %u,%u,%u,%u\n",
        skill_override[0],skill_override[1],skill_override[2],skill_override[3]);
    if(cfg.flea_start)fputs("Additional replay option: --flea-start\n",stderr);
    if(cfg.resilient && !cfg.specialty)fputs("Additional replay option: --resilient\n",stderr);
    if(cfg.diagnose)fputs("Additional replay option: --diagnose-stalls\n",stderr);
    if(cfg.capital && !cfg.specialty)fputs("Additional replay option: --capital-first\n",stderr);
    if(cfg.adaptive && !cfg.specialty)fputs("Additional replay option: --adaptive-growth\n",stderr);
    if(cfg.informed)fputs("Additional replay option: --informed-growth\n",stderr);
    if(cfg.specialty)fprintf(stderr,"Additional replay option: %s\n",specialties[cfg.specialty]);
    else if(cfg.focused)fprintf(stderr,"Additional replay option: --focus-growth %u\n",cfg.focused);
#ifdef ST_CHALLENGE_LAB
    fprintf(stderr,"Experimental binary: build/test_playthrough-lab --challenge %s --skill-budget %u\n",challenge_name(),initial_budget());
    if(!strcmp(challenge_name(),"custom"))fprintf(stderr,"Use --modifiers %u instead of --challenge custom\n",st_lab_mask());
#endif
    fprintf(stderr,"For persistent bank-history failures rerun original matrix: --seed %" PRIu32
        " --seeds %" PRIu32 " (same other options)\n",cfg.seed,cfg.seeds);
    exit(1);
}
static uint32_t draw(unsigned bound){
    policy_rng^=policy_rng<<13;policy_rng^=policy_rng>>17;policy_rng^=policy_rng<<5;
    return policy_rng%bound;
}
static uint32_t min32(uint32_t a,uint32_t b){return a<b?a:b;}
static int scores_equal(const STHighScores *a,const STHighScores *b){
    unsigned i;
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *x=&a->entries[i],*y=&b->entries[i];
        if(strcmp(x->name,y->name) || x->ending!=y->ending || x->difficulty!=y->difficulty ||
           x->days!=y->days || x->worth!=y->worth)return 0;
    }
    return 1;
}
static void invariants(void){
    unsigned i;
    require(g.current<ST_SYSTEMS && g.ship_type<ST_BUYABLE_SHIPS,"invalid world or ship");
    require(g.credits<=ST_MAX_CREDITS && g.debt<=ST_MAX_CREDITS,"cash/debt overflow");
    require(g.fuel<=st_game_fuel_tanks(&g) && g.hull<=st_game_hull_max(&g),"fuel/hull exceeds capacity");
    require(g.leave_empty<=ST_LEAVE_EMPTY_MAX && !(g.preferences&~ST_PREF_MASK),"invalid preferences");
    require(g.hull || g.game_over,"destroyed live ship");
    require(st_game_hold(&g)<=st_game_cargo_bays(&g),"hold exceeds capacity");
    require(st_crew_valid(&g) && g.trader_skill==st_game_effective_skill(&g,ST_SKILL_TRADER),"invalid crew/skill");
    require(!g.services.insurance || g.services.escape_pod,"insurance without pod");
    require(st_campaign_valid(&g) && st_campaign_wild_valid(&g) && st_cargo_quests_valid(&g) &&
        st_boss_valid(&g) && st_scarab_valid(&g) && st_experiment_valid(&g) && st_rare_valid(&g),"invalid quest/rare state");
    for(i=0;i<ST_GOODS;i++){
        require(g.cargo[i] || !g.cost_basis[i],"empty cargo with nonzero cost basis");
        require(!g.buy_price[i] || g.buy_price[i]>g.sell_price[i],"crossed market");
    }
    if(g.encounter.active){
        require(!g.game_over && g.encounter.kind>0 && g.encounter.kind<KINDS &&
            g.encounter.ticks_left<=ST_ROUTE_ROLLS,"invalid active contact");
        require(g.encounter.session.player.hull==g.hull,"player/encounter hull mismatch");
    }
}
/* Independently inspect the canonical sparse high-byte rows in each actual
 * committed record. No encoder/decoder helper is reused. Count active worlds
 * and enforce the proven stock bound only on genuine long-career states. */
static void check_stock_encoding(const uint8_t *slot){
    const uint8_t *payload=slot+ST_SAVE_HEADER_BYTES;
    const uint8_t *ext=payload+ST_SAVE_WORLD_BLOCK_BYTES;
    unsigned i,j,row=0,active=0;
    for(i=0;i<ST_SYSTEMS;i++){
        const STSystem *w=&g.galaxy.systems[i];
        unsigned high=0;
        const uint8_t *low=payload+i*ST_SAVE_WORLD_BYTES+ST_SAVE_WORLD_PREFIX_BYTES;
        if(w->countdown)++active;
        for(j=0;j<ST_GOODS;j++){
            unsigned q=w->stock[j];
            require(low[j]==(uint8_t)q,"encoded stock low byte mismatch");
            if(q>stats.peak_stock)stats.peak_stock=q;
            high|=q>>8;
        }
        if(high){
            require(w->countdown!=0u,"overflow stock on inactive world");
            require(row<ST_SAVE_STOCK_OVERFLOW_ROWS,"overflow world capacity exceeded");
            require(ext[row*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES]==i,"noncanonical overflow row index");
            for(j=0;j<ST_GOODS;j++)
                require(ext[row*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES+1u+j]==(uint8_t)(w->stock[j]>>8),
                    "encoded stock high byte mismatch");
            ++row;
        }
    }
    require(active<=2u+g.difficulty,"too many simultaneously restocking worlds");
    if(active>stats.peak_countdown_worlds)stats.peak_countdown_worlds=active;
    if(row>stats.peak_overflow_worlds)stats.peak_overflow_worlds=row;
    if(row)++stats.overflow_saves;
    stats.stock_checks+=ST_SYSTEMS*ST_GOODS;
    for(;row<ST_SAVE_STOCK_OVERFLOW_ROWS;row++){
        require(ext[row*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES]==ST_SYSTEMS,"missing unused overflow sentinel");
        for(j=0;j<ST_GOODS;j++)require(!ext[row*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES+1u+j],"nonzero unused overflow row");
    }
}
static void checkpoint(void){
    uint8_t *bank=ram+policy*ST_SAVE_RAM_BANK_BYTES;
    uint32_t a=0,b=0,prior_seq=0,new_seq=0;
    unsigned i,latest,have_prior,valid_a,valid_b,previous,target;
    STProfileProgress progress,prior_progress,rollback_progress;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState prior_ach,restored_ach;
#endif
    memcpy(ram_before,ram,sizeof(ram));
    have_prior=st_save_load_slots(&prior,bank);
    if(have_prior){
        require(st_save_load_scores_slots(&prior_scores,bank),"prior rankings lost");
        require(st_save_load_progress_slots(&prior_progress,bank),"prior progress lost");
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        require(st_save_load_achievements(&prior_ach,bank),"prior achievement data lost");
#endif
    }
    valid_a=st_save_slot_valid(bank,&a);
    valid_b=st_save_slot_valid(bank+ST_SAVE_SLOT_BYTES,&b);
    previous=valid_b && (!valid_a || (int32_t)(b-a)>0);
    if(valid_a || valid_b)prior_seq=previous?b:a;
    target=(valid_a || valid_b)?1u-previous:0u;
 #ifdef ST_ACHIEVEMENT_SAVE_LAB
    st_save_store_achievement_slots(bank,&g,&scores,&achievement[policy]);
 #else
    st_save_store_profile_slots(bank,&g,&scores);
 #endif
    require(st_save_slot_valid(bank+target*ST_SAVE_SLOT_BYTES,&new_seq) && new_seq==prior_seq+1u,
        "save silently failed to publish next record");
    if(valid_a || valid_b)
        require(!memcmp(bank+previous*ST_SAVE_SLOT_BYTES,
            ram_before+policy*ST_SAVE_RAM_BANK_BYTES+previous*ST_SAVE_SLOT_BYTES,ST_SAVE_SLOT_BYTES),
            "commit changed previous record");
    check_stock_encoding(bank+target*ST_SAVE_SLOT_BYTES);
    /* Lossless payload round trip within the same executable ABI, including
     * padding. This is not a GCC/Clang/GBDK binary layout comparison. */
    require(st_save_load_slots(&loaded,bank),"fresh save rejected");
    require(!memcmp(&loaded,&g,sizeof(g)),"SRAM changed game payload");
    require(st_save_load_scores_slots(&loaded_scores,bank) && scores_equal(&loaded_scores,&scores),
        "SRAM changed rankings");
    require(st_save_load_progress_slots(&progress,bank),"fresh profile progress rejected");
#if defined(ST_ACHIEVEMENT_LAB) && !defined(ST_ACHIEVEMENT_SAVE_LAB)
    st_ach_sync_progress(&achievement[policy],progress.moon_victories);
#endif
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    require(st_save_load_achievements(&restored_ach,bank) && st_ach_equal(&restored_ach,&achievement[policy]),"achievement round trip changed evidence");
    achievement[policy]=restored_ach;
#endif
    memcpy(&twin,&loaded,sizeof(twin));
    twin_scores=loaded_scores;
    ++stats.saves;
    if(cfg.corrupt_every && stats.saves%cfg.corrupt_every==0u){
        size_t offset;
        valid_a=st_save_slot_valid(bank,&a);
        valid_b=st_save_slot_valid(bank+ST_SAVE_SLOT_BYTES,&b);
        require(valid_a || valid_b,"no valid copy after commit");
        latest=valid_b && (!valid_a || (int32_t)(b-a)>0);
        /* Alternate header/record/progress corruption; restore the flipped
         * byte after proving fallback, so the live career is uninterrupted. */
        offset=stats.rollbacks%3u==0u ? latest*ST_SAVE_SLOT_BYTES :
            stats.rollbacks%3u==1u ? ST_SAVE_FIELD_OFFSET(latest,cargo) :
            ST_SAVE_PROGRESS_OFFSET(latest);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(stats.rollbacks%3u==2u)offset=ST_SAVE_ACH_OFFSET(latest);
#endif
        bank[offset]^=1u;
        if(have_prior){
            require(st_save_load_slots(&loaded,bank) && !memcmp(&loaded,&prior,sizeof(prior)),"rollback changed prior game");
            require(st_save_load_scores_slots(&loaded_scores,bank) && scores_equal(&loaded_scores,&prior_scores),
                "rollback changed prior rankings");
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            require(st_save_load_achievements(&restored_ach,bank) && st_ach_equal(&restored_ach,&prior_ach),"rollback changed prior achievements");
#endif
        }else require(!st_save_load_slots(&loaded,bank),"accepted corrupt sole save");
        bank[offset]^=1u;
        if(have_prior){
            /* Reconstruct three interruption points: invalidated marker,
             * mid-payload, and complete payload with partial commit magic. */
            size_t start=latest*ST_SAVE_SLOT_BYTES;
            unsigned stage=stats.rollbacks%3u;
            memcpy(torn,ram_before+policy*ST_SAVE_RAM_BANK_BYTES,sizeof(torn));
            memset(torn+start,0,4);
            if(stage==1u)memcpy(torn+start+4u,bank+start+4u,ST_SAVE_SLOT_BYTES/2u-4u);
            if(stage==2u){
                memcpy(torn+start+4u,bank+start+4u,ST_SAVE_SLOT_BYTES-4u);
                memcpy(torn+start,bank+start,3u);
            }
            require(st_save_load_slots(&loaded,torn) && !memcmp(&loaded,&prior,sizeof(prior)),
                "interrupted commit hid previous career");
            require(st_save_load_scores_slots(&loaded_scores,torn) && scores_equal(&loaded_scores,&prior_scores),
                "interrupted commit changed rankings");
            require(st_save_load_progress_slots(&rollback_progress,torn) &&
                rollback_progress.completed==prior_progress.completed &&
                rollback_progress.endings==prior_progress.endings &&
                rollback_progress.moon_victories==prior_progress.moon_victories &&
                rollback_progress.legacy_count==prior_progress.legacy_count,
                "interrupted commit changed career history");
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            require(st_save_load_achievements(&restored_ach,torn) && st_ach_equal(&restored_ach,&prior_ach),"torn record changed achievements");
#endif
            ++stats.torn_writes;
            /* Corrupt the older copy as well: latest must still restore. */
            offset=(1u-latest)*ST_SAVE_SLOT_BYTES;
            bank[offset]^=1u;
            require(st_save_load_slots(&loaded,bank) && !memcmp(&loaded,&g,sizeof(g)),
                "older copy corruption hid current career");
            bank[offset]^=1u;
        }
        ++stats.rollbacks;
    }
    for(i=0;i<ST_SAVE_RAM_BANKS;i++)if(i!=policy)
        require(!memcmp(ram+i*ST_SAVE_RAM_BANK_BYTES,ram_before+i*ST_SAVE_RAM_BANK_BYTES,ST_SAVE_RAM_BANK_BYTES),
            "save/corruption altered another player bank");
}
static uint32_t apply(STGame *s,STHighScores *rank,Command c){
    switch(c.op){
    case BUY:return st_game_buy(s,(uint8_t)c.a,(uint16_t)c.qty);
    case SELL:return st_game_sell(s,(uint8_t)c.a,(uint16_t)c.qty);
    case FUEL:return st_game_refuel(s,(uint8_t)c.qty);
    case REPAIR:return st_game_repair(s,(uint16_t)c.qty);
    case BORROW:return st_game_borrow(s,c.qty);
    case REPAY:return st_game_repay(s,c.qty);
    case SHIP:return st_game_purchase_ship(s,(uint8_t)c.a);
    case EQUIP:return st_game_buy_equipment(s,(uint8_t)c.a,(uint8_t)c.b);
    case HIRE:return st_mercenary_hire(s,(uint8_t)c.a);
    case DISMISS:return st_mercenary_dismiss(s,(uint8_t)c.a);
    case POD:return st_recovery_buy_pod(s);
    case INSURANCE:return st_recovery_toggle_insurance(s);
    case NEWS:return st_news_buy(s);
    case QUEST:return st_campaign_accept(s);
    case WARP:return st_game_travel(s,(uint8_t)c.a);
    case JUMP:return st_game_singularity(s,(uint8_t)c.a);
    case ACT:return st_game_encounter_action(s,(uint8_t)c.a);
    case ORBIT:return st_game_encounter_trade_amount(s,(uint8_t)c.a,(uint8_t)c.b,(uint16_t)c.qty);
    case PLUNDER:return st_game_encounter_plunder(s,(uint8_t)c.a,(uint16_t)c.qty);
    case JETTISON:return st_game_encounter_jettison(s,(uint8_t)c.a,(uint16_t)c.qty);
    case FINISH:return st_career_finish(s,rank,(uint8_t)c.a);
    case SELL_EQUIP:return st_game_sell_equipment(s,(uint8_t)c.a,(uint8_t)c.b);
    case PREF:s->leave_empty=(uint8_t)c.a;s->preferences=(uint16_t)c.b;return ST_TRADE_OK;
    default:abort();
    }
}
static int controlled(unsigned good);
static int job_finished(unsigned event){
    switch(event){
    case ST_EVENT_MEDICINE_DELIVERY:case ST_EVENT_JAREK_DELIVERY:case ST_EVENT_ARTIFACT_DELIVERY:
    case ST_EVENT_INVASION_RESCUED:case ST_EVENT_EXPERIMENT_STOP:case ST_EVENT_REACTOR_DELIVER:
    case ST_EVENT_WILD_DELIVERY:case ST_EVENT_MONSTER_REWARD:case ST_EVENT_DRAGONFLY_REWARD:
    case ST_EVENT_SCARAB_DESTROYED:return 1;
    default:return 0;
    }
}
static int run(unsigned op,unsigned a,unsigned b,uint32_t qty){
    uint32_t r;
    int ok;
#ifdef ST_ACHIEVEMENT_LAB
    STEncounterEvidence evidence={0},restored_evidence={0};
    STAchAction observed;
    uint8_t action=op==BUY?ST_ACH_ACT_BUY:op==SELL?ST_ACH_ACT_SELL:op==EQUIP?ST_ACH_ACT_EQUIP:
        op==SHIP?ST_ACH_ACT_SHIP:op==WARP?ST_ACH_ACT_WARP:op==JUMP?ST_ACH_ACT_JUMP:
        op==POD?ST_ACH_ACT_POD:op==NEWS?ST_ACH_ACT_NEWS:op==REPAY?ST_ACH_ACT_REPAY:
        op==QUEST?ST_ACH_ACT_QUEST:op>=ACT && op<=JETTISON?ST_ACH_ACT_ENCOUNTER:ST_ACH_ACT_OTHER;
#endif
    if(stats.attempted>=cfg.max_commands && op!=FINISH)return 0;
    last=(Command){op,a,b,qty};
    memcpy(&before,&g,sizeof(g));
#ifdef ST_ACHIEVEMENT_LAB
    st_ach_action_capture(&observed,&g,action,(uint8_t)a);
#endif
    ++stats.attempted;
    if(cfg.trace)fprintf(stderr,"TRACE seed=%" PRIu32 " %s d=%u #%u day=%u world=%u cash=%" PRIu32
        " hull=%u rng=%" PRIu32 " %s %u %u %" PRIu32 "\n",seed,names[policy],difficulty,
        stats.attempted,g.days,g.current,g.credits,g.hull,g.galaxy.rng_state,commands[op],a,b,qty);
#ifdef ST_ACHIEVEMENT_LAB
    if(op==ACT){
        r=st_game_encounter_action_evidence(&g,(uint8_t)a,&evidence);
        require(st_game_encounter_action_evidence(&twin,(uint8_t)a,&restored_evidence)==r,"restored twin returned another result");
        require(evidence.escape_hull==restored_evidence.escape_hull && evidence.escape_max_hull==restored_evidence.escape_max_hull &&
            evidence.hostile_escape==restored_evidence.hostile_escape && evidence.opponent_destroyed==restored_evidence.opponent_destroyed,"restored encounter evidence diverged");
    }else
#endif
    {
        r=apply(&g,&scores,last);
        require(apply(&twin,&twin_scores,last)==r,"restored twin returned another result");
    }
    require(!memcmp(&g,&twin,sizeof(g)) && scores_equal(&scores,&twin_scores),"restored twin diverged");
    ok=op==BORROW || op==REPAY || op==FINISH ? r!=0 :
        op>=ACT && op<=JETTISON ? r!=ST_ENC_OUTCOME_INVALID : r==ST_TRADE_OK;
    if(ok){
        ++stats.accepted;++stats.ops[op];
        /* A pirate victory pays immediately. Other enemies, later
         * salvage and unpaid victories do not count as bounties. */
        if(op==ACT && r==ST_ENC_OUTCOME_WON && before.encounter.kind==ST_ENC_PIRATE && g.credits>before.credits){
            ++stats.bounties;
            stats.bounty_credits+=g.credits-before.credits;
        }
        if((st_experiment_open(&before) && g.experiment_status==ST_EX_FAILED) ||
           (before.campaign_extra.invasion && before.campaign_extra.invasion<ST_INVASION_FAILED &&
            g.campaign_extra.invasion==ST_INVASION_FAILED))++stats.missed_deadlines;
        if(op==QUEST && job_finished(a))++stats.completed_jobs;
        if(op==ACT && before.encounter.kind==ST_ENC_TRADER && r==ST_ENC_OUTCOME_BOARDED)
            ++stats.trader_boards;
        if(op==PLUNDER && before.encounter.kind==ST_ENC_TRADER)
            stats.trader_loot+=g.cargo[a]-before.cargo[a];
        if(op==SELL && controlled(a) && before.cost_basis[a]){
            ++stats.controlled_sales;
            stats.controlled_units+=before.cargo[a]-g.cargo[a];
            stats.controlled_margin+=(int64_t)g.credits-before.credits-
                (before.cost_basis[a]-g.cost_basis[a]);
        }
        if(op==WARP && before.scarab_status==ST_SCARAB_HUNT &&
           st_is_wormhole_route(&before.galaxy,before.current,(uint8_t)a))
            stats.wormhole_checked[before.current]=1u;
        if(op==FUEL)stats.fuel_spend+=before.credits-g.credits;
        if(op==REPAIR)stats.repair_spend+=before.credits-g.credits;
        if(op==ACT && r==ST_ENC_OUTCOME_BLACKMAIL)
            stats.ransom_quotes+=st_game_encounter_blackmail(&before);
        if(op==ACT && r==ST_ENC_OUTCOME_SURRENDERED){
            uint64_t removed=0u;unsigned i;
            for(i=0u;i<ST_GOODS;i++)if(before.cost_basis[i]>g.cost_basis[i])removed+=before.cost_basis[i]-g.cost_basis[i];
            stats.surrender_basis+=removed;
        }
#ifdef ST_ACHIEVEMENT_LAB
        destroyed_opponents+=evidence.opponent_destroyed;
        st_ach_action_commit(&achievement[policy],&observed,&g,1u,(uint8_t)r,&evidence);
#endif
        if(op==BUY){
            uint32_t n=g.cargo[a]-before.cargo[a],cost=n*before.buy_price[a];
            unsigned used=st_game_hold(&before)+before.leave_empty,cap=st_game_cargo_bays(&before);
            uint32_t fees=(before.preferences&ST_PREF_RESERVE)?st_game_next_service_cost(&before):0u;
            uint32_t funds=before.credits>fees?before.credits-fees:0u;
            uint32_t expected=min32(qty,used>=cap?0u:cap-used);
            expected=min32(expected,before.galaxy.systems[before.current].stock[a]);
            expected=min32(expected,funds/before.buy_price[a]);
            require(n==expected,"purchase did not honor cargo or fee reserve");
            require(n && n<=qty && g.cargo[a]>before.cargo[a] && g.credits+cost==before.credits &&
                g.cost_basis[a]==before.cost_basis[a]+cost &&
                g.galaxy.systems[g.current].stock[a]+n==before.galaxy.systems[g.current].stock[a],"buy accounting");
        }else if(op==SELL){
            uint32_t n=before.cargo[a]-g.cargo[a];
            require(n && n<=qty && before.cargo[a]>g.cargo[a] &&
                g.credits==min32(ST_MAX_CREDITS,before.credits+n*before.sell_price[a]) &&
                g.cost_basis[a]==(uint64_t)before.cost_basis[a]*g.cargo[a]/before.cargo[a] &&
                g.galaxy.systems[g.current].stock[a]==before.galaxy.systems[g.current].stock[a],"sell accounting");
        }else if(op==FUEL){
            uint32_t n=g.fuel-before.fuel;
            require(g.fuel>before.fuel && n<=qty && g.credits+n*st_game_fuel_cost(&before)==before.credits,
                "refuel accounting");
        }else if(op==REPAIR){
            uint32_t n=g.hull-before.hull;
            require(g.hull>before.hull && n<=qty &&
                g.credits+n*ST_BOT_REPAIR_PRICE(st_shiptypes[before.ship_type].repair_cost)==before.credits,"repair accounting");
        }else if(op==SHIP){
            int64_t balance=(int64_t)before.credits-st_game_ship_delta(&before,(uint8_t)a);
            require(balance>=0 && g.credits==min32(ST_MAX_CREDITS,(uint32_t)balance) && g.ship_type==a,
                "ship trade-in accounting");
            if(cfg.adaptive)reset_trade_memory();
        }else if(op==HIRE){
            require(st_mercenary_count(&g)==st_mercenary_count(&before)+1u,"hire did not occupy berth");
        }else if(op==DISMISS){
            require(st_mercenary_count(&g)+1u==st_mercenary_count(&before),"dismissal did not free berth");
        }else if(op==BORROW){
            require(g.credits==before.credits+r && g.debt==before.debt+r &&
                r<=st_game_available_loan(&before),"loan accounting");
        }else if(op==REPAY){
            require(g.credits+r==before.credits && g.debt+r==before.debt,"repayment accounting");
        }else if(op==WARP || op==JUMP){
            ++stats.voyages; /* Special redirects/rescue need not arrive as requested. */
        }else if(op==QUEST && a<EVENTS)++stats.quests[a];
        if(op>=ACT && op<=JETTISON && r<OUTCOMES){
            ++stats.outcomes[r];
            if(r==ST_ENC_OUTCOME_DESTROYED)stats.defeat_kind=before.encounter.kind;
        }
        if(g.encounter.active && (!before.encounter.active ||
            g.encounter.ticks_left!=before.encounter.ticks_left || g.encounter.kind!=before.encounter.kind)){
            require(g.encounter.kind<KINDS,"unknown new encounter");
            ++stats.contacts;++stats.kinds[g.encounter.kind];
        }
    }else{
        ++stats.rejected;++stats.refused[op];
        /* Some special event failure paths intentionally update the news.
         * Only assert atomicity for preflight-checked economy/travel APIs. */
        if(op==BUY || op==SELL || op==WARP || op==JUMP || op==SELL_EQUIP || op==EQUIP || op==SHIP)
            require(!memcmp(&g,&before,sizeof(g)),"rejected transaction mutated state");
    }
    if(op==ACT && a<ACTIONS)++stats.actions[a];
    if(op==ORBIT && a<ACTIONS)++stats.actions[a];
    if(op==PLUNDER)++stats.actions[ST_ENC_ACTION_PLUNDER];
    if(op==JETTISON)++stats.actions[ST_ENC_ACTION_JETTISON];
    invariants();
    if(cfg.save_every && stats.attempted%cfg.save_every==0u)checkpoint();
    return ok;
}
static int can_warp(unsigned from,unsigned to,unsigned fuel){
    return from!=to && (st_is_wormhole_route(&g.galaxy,(uint8_t)from,(uint8_t)to) ||
        st_within_travel_range(&g.galaxy.systems[from],&g.galaxy.systems[to],(uint8_t)fuel));
}
/* Directed BFS: current tank on first leg, full tank after refueling at a
 * subsequent port. Connectivity is not a guarantee of financial feasibility. */
static unsigned timed_hop(unsigned target,unsigned limit){
    uint8_t queue[ST_SYSTEMS],first[ST_SYSTEMS],depth[ST_SYSTEMS];
    unsigned head=0,tail=0,i,from;
    if(target>=ST_SYSTEMS || target==g.current)return ST_SYSTEMS;
    memset(first,ST_SYSTEMS,sizeof(first));first[g.current]=g.current;
    queue[tail++]=g.current;depth[g.current]=0u;
    while(head<tail){
        from=queue[head++];
        if(depth[from]>=limit)break;
        for(i=0;i<ST_SYSTEMS;i++)if(first[i]==ST_SYSTEMS &&
            can_warp(from,i,from==g.current?g.fuel:st_game_fuel_tanks(&g))){
            first[i]=(uint8_t)(from==g.current?i:first[from]);
            if(i==target)return first[i];
            depth[i]=(uint8_t)(depth[from]+1u);
            queue[tail++]=(uint8_t)i;
        }
    }
    return ST_SYSTEMS;
}
static unsigned first_hop(unsigned target){return timed_hop(target,ST_SYSTEMS);}
/* Test bot heuristics, not game balance. Shields count toward survivability;
 * Scarab ignores beam and military lasers, so count only effective weapons. */
static uint32_t durability(const STGame *s){
    unsigned i;
    uint32_t total=s->hull;
    for(i=0;i<ST_SLOTS;i++)total+=s->shield_strength[i];
    return total;
}
static uint32_t scarab_power(void){
    return st_enc_total_weapons(g.weapon,0,0)+st_enc_total_weapons(g.weapon,3,3);
}
static int ready_for(unsigned kind){
    uint32_t power=st_enc_total_weapons(g.weapon,-1,-1);
    /* At port shields are replenished on departure; use installed capacity. */
    uint32_t defense=g.hull;
    unsigned i;
    for(i=0;i<ST_SLOTS;i++)if(g.shield[i]>=0)defense+=st_shields[(unsigned)g.shield[i]].power;
    if(kind==ST_ENC_SCARAB)return scarab_power()>=30u && defense>=350u;
    if(cfg.specialty==QUEST_RUNNER && kind==ST_ENC_MONSTER)return power>=100u && defense>=500u && g.services.escape_pod;
    return power>=60u && defense>=350u;
}
static int intentional_delay(void){
    return cfg.coverage && policy==EXPLORER && seed%4u==0u;
}
static int moon_finance_ready(void);
static unsigned focused_moon_target(void);
/* The log gives a clue. Remember only worlds checked
 * while carrying the artifact and actual Scarab encounters. */
static unsigned search_clue(int artifact){
    unsigned k,best=ST_SYSTEMS,dist=UINT_MAX;
    for(k=0;k<(artifact?ST_SYSTEMS:ST_WORMHOLES);k++){
        unsigned i=artifact?k:g.galaxy.wormholes[k],next;
        if(artifact){
            if(i==g.current || stats.artifact_checked[i] ||
               g.galaxy.systems[i].market.tech<ST_TECH_LEVELS-1u)continue;
        }else{
            unsigned exit;
            if(stats.wormhole_checked[i] && !stats.seen_scarab)continue;
            for(exit=0;exit<ST_SYSTEMS;exit++)if(st_is_wormhole_route(&g.galaxy,(uint8_t)i,(uint8_t)exit))break;
            if(exit==ST_SYSTEMS || (stats.seen_scarab && exit+1u!=stats.seen_scarab))continue;
            if(i==g.current)return exit;
        }
        next=st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i]);
        if(next<dist && first_hop(i)<ST_SYSTEMS){best=i;dist=next;}
    }
    return best;
}
/* Revisit offers actually seen before searching unexplored ports.
 * Bound both searches so they cannot indefinitely delay retirement. */
static unsigned seek_job(void){
    unsigned i;
    if(!st_campaign_open_quests(&g) && g.credits>=45000u &&
       stats.voyages<450u && stats.completed_jobs<4u){
        static const unsigned jobs[]={ST_EVENT_MEDICINE_PICKUP,ST_EVENT_JAREK_PICKUP,ST_EVENT_INVASION_WARNING,ST_EVENT_EXPERIMENT_OFFER};
        for(i=0;i<sizeof(jobs)/sizeof(jobs[0]);i++){
            unsigned event=jobs[i],w=stats.offer_at[event];
            if(!w || w-1u==g.current || visits[w-1u]>=4u)continue;
            if(event==ST_EVENT_JAREK_PICKUP && st_crew_capacity(g.ship_type)<2u)continue;
            if(first_hop(w-1u)<ST_SYSTEMS)return w-1u;
        }
    }
    if(stats.voyages<400u && g.credits>50000u && stats.completed_jobs<3u && stats.worlds<110u){
        unsigned best=ST_SYSTEMS,dist=UINT_MAX;
        for(i=0;i<ST_SYSTEMS;i++)if(!visits[i]){
            unsigned d=st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i]);
            if(d<dist && first_hop(i)<ST_SYSTEMS){best=i;dist=d;}
        }
        if(best<ST_SYSTEMS)return best;
    }
    return ST_SYSTEMS;
}
static unsigned target_world(void){
    /* Known destinations of accepted quests. The explorer additionally seeks
     * hidden offer locations (coverage mode, not a realistic player). */
    unsigned i;
    if(g.campaign.moon_bought)return ST_EVENT_UTOPIA;
    if(st_reactor_active(&g) || g.cargo_quests.reactor==ST_REACTOR_REWARD)return ST_REACTOR_NIX;
    if(g.campaign_extra.invasion && g.campaign_extra.invasion<=ST_INVASION_REWARD)return ST_EVENT_GEMULON;
    if(g.wild.status==1u)return ST_EVENT_KRAVAT;
    if((st_experiment_open(&g) && !intentional_delay()) || g.experiment_status==ST_EX_FAILED)return ST_EX_DALED;
    if(g.campaign.medicine==1u)return ST_EVENT_JAPORI;
    if(g.campaign_extra.jarek==1u)return ST_EVENT_DEVIDIA;
    if(g.campaign.artifact){
        if(!cfg.competitive)return g.campaign.locations[ST_CAMPAIGN_LOCATIONS-1u];
        i=search_clue(1);
        if(i<ST_SYSTEMS)return i;
    }
    if(g.monster_status==2u || (g.monster_status==1u && ready_for(ST_ENC_MONSTER) &&
       (cfg.specialty!=QUEST_RUNNER || stats.monster_visits<2u)))return ST_BOSS_ACAMAR;
    if(g.dragonfly_status>=1u && g.dragonfly_status<=6u &&
        (g.dragonfly_status!=4u || ready_for(ST_ENC_DRAGONFLY)))return st_boss_dragonfly_target(g.dragonfly_status);
    if(g.scarab_status==ST_SCARAB_HUNT && ready_for(ST_ENC_SCARAB)){
        if(cfg.competitive){
            i=search_clue(0);
            if(i<ST_SYSTEMS)return i;
        }else{
            for(i=0;i<ST_WORMHOLES;i++)
                if(st_is_wormhole_route(&g.galaxy,g.galaxy.wormholes[i],g.scarab_exit))
                    return g.current==g.galaxy.wormholes[i]?g.scarab_exit:g.galaxy.wormholes[i];
        }
    }
    if(g.scarab_status==ST_SCARAB_KILLED || g.scarab_status==ST_SCARAB_REWARD){
        if(!cfg.competitive)return g.scarab_exit;
        if(stats.seen_scarab)return stats.seen_scarab-1u;
    }
    if(cfg.specialty==QUEST_RUNNER){
        i=seek_job();
        if(i<ST_SYSTEMS)return i;
    }
    if(st_tribbles(&g)){
        for(i=0;i<ST_SYSTEMS;i++)if((!cfg.competitive || visits[i]) && st_tribble_buyer_at(&g,(uint8_t)i))return i;
    }
    if((g.credits>=ST_EVENT_MOON_PRICE+(cfg.competitive?5000u:0u) || moon_finance_ready()) && !g.campaign.moon_bought){
        unsigned best=ST_SYSTEMS;
        if(focused_option(FOCUS_FINANCE)){
            best=focused_moon_target();
            if(best<ST_SYSTEMS)return best;
            if(g.credits<ST_EVENT_MOON_PRICE+5000u)return ST_SYSTEMS;
        }else if(moon_hint<ST_SYSTEMS && moon_hint!=g.current && first_hop(moon_hint)<ST_SYSTEMS)return moon_hint;
        /* A wealthy captain should leave its profitable local loop and look
         * for sale advertisements/ports instead of accumulating idle cash. */
        for(i=0;i<ST_SYSTEMS;i++)if(i!=g.current && !visits[i] && first_hop(i)<ST_SYSTEMS &&
            (best==ST_SYSTEMS || st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i])<
            st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[best])))best=i;
        if(best<ST_SYSTEMS)return best;
    }
    if(policy==EXPLORER && !cfg.competitive){
        /* Do not execute or preview the RNG. Probe only offer eligibility on
         * a disposable copy, not the live career. */
        STGame probe;
        unsigned best=ST_SYSTEMS;
        for(i=0;i<ST_SYSTEMS;i++)if(i!=g.current && !visits[i]){
            memcpy(&probe,&g,sizeof(probe));probe.current=(uint8_t)i;
            if(st_campaign_event(&probe) && first_hop(i)<ST_SYSTEMS &&
                (best==ST_SYSTEMS || st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i])<
                st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[best])))best=i;
        }
        return best;
    }
    return ST_SYSTEMS;
}
static uint32_t shield_capacity(void);
static int wants_event(unsigned event){
    if(cfg.specialty==QUEST_RUNNER && event==ST_EVENT_MOON_SALE &&
       (st_experiment_open(&g) || (g.campaign_extra.invasion && g.campaign_extra.invasion<ST_INVASION_FAILED)))
        return 0;
    if(event==ST_EVENT_MOON_SALE && cfg.competitive)return g.credits>=ST_EVENT_MOON_PRICE+5000u;
    if(event==ST_EVENT_MOON_CLAIM || event==ST_EVENT_MOON_SALE || event==ST_EVENT_LOTTERY)return 1;
    if(event==ST_EVENT_EXPERIMENT_STOP && intentional_delay())return 0;
    if(cfg.competitive){
        /* Finish accepted commitments, but avoid speculative hazardous quests
         * until the ship can survive them. Never intentionally fail a quest. */
        switch(event){
        case ST_EVENT_INVASION_WARNING:case ST_EVENT_EXPERIMENT_OFFER:
            if(cfg.specialty!=QUEST_RUNNER || g.credits<15000u || g.campaign.moon_bought ||
               st_campaign_open_quests(&g))return 0;
            return (event==ST_EVENT_INVASION_WARNING?timed_hop(ST_EVENT_GEMULON,6u):
                    timed_hop(ST_EX_DALED,10u))<ST_SYSTEMS;
        case ST_EVENT_SKILL:return !g.campaign.moon_bought && g.credits>18000u;
        case ST_EVENT_ERASE_RECORD:return g.police_score<-5 && g.credits>12000u;
        case ST_EVENT_ARTIFACT_PICKUP:
            if(cfg.specialty==QUEST_RUNNER && (shield_capacity()<300u || g.credits<80000u))return 0;
            return ((cfg.informed && policy==MERCHANT && difficulty>=4u) || focused_option(FOCUS_ARTIFACT)) &&
                g.credits>=10000u && g.ship_type!=0u && st_shiptypes[g.ship_type].shield_slots!=0u;
        case ST_EVENT_MEDICINE_PICKUP:return policy!=PIRATE && st_game_cargo_bays(&g)>=ST_EVENT_MEDICINE_BAYS && first_hop(ST_EVENT_JAPORI)<ST_SYSTEMS;
        case ST_EVENT_JAREK_PICKUP:
            return policy!=PIRATE && (st_crew_occupied_berths(&g)<st_crew_capacity(g.ship_type) ||
                (cfg.specialty==QUEST_RUNNER && st_mercenary_count(&g))) && first_hop(ST_EVENT_DEVIDIA)<ST_SYSTEMS;
        case ST_EVENT_MEDICINE_DELIVERY:case ST_EVENT_JAREK_DELIVERY:case ST_EVENT_INVASION_RESCUED:
        case ST_EVENT_INVASION_FAILED:case ST_EVENT_COMPACTOR:case ST_EVENT_REACTOR_DELIVER:
        case ST_EVENT_MORGAN_LASER:case ST_EVENT_WILD_DELIVERY:case ST_EVENT_WILD_LEAVE:
        case ST_EVENT_ARTIFACT_DELIVERY:case ST_EVENT_EXPERIMENT_STOP:case ST_EVENT_EXPERIMENT_FAILED:
        case ST_EVENT_MONSTER_REWARD:case ST_EVENT_DRAGONFLY_CLUE:case ST_EVENT_DRAGONFLY_REWARD:
        case ST_EVENT_LIGHTNING_SHIELD:case ST_EVENT_SCARAB_DESTROYED:case ST_EVENT_HULL_UPGRADE:return 1;
        /* A paid patrol skips optional boss hunts. They can trap
         * the captain in a costly cycle of retries after rescue. */
        case ST_EVENT_MONSTER_OFFER:return (!cfg.specialty || cfg.specialty==QUEST_RUNNER) && (policy==NAVY || policy==EXPLORER) && ready_for(ST_ENC_MONSTER);
        case ST_EVENT_DRAGONFLY_OFFER:return !cfg.specialty && (policy==NAVY || policy==EXPLORER) && ready_for(ST_ENC_DRAGONFLY);
        case ST_EVENT_SCARAB_OFFER:return !cfg.specialty && (policy==NAVY || policy==EXPLORER) && ready_for(ST_ENC_SCARAB);
        default:return 0;
        }
    }
    if(policy==EXPLORER)return 1;
    if(policy==PIRATE && (event==ST_EVENT_WILD_PICKUP || event==ST_EVENT_WILD_DELIVERY ||
        event==ST_EVENT_WILD_LEAVE || (event>=ST_EVENT_REACTOR_PICKUP && event<=ST_EVENT_MORGAN_LASER)))return 1;
    if(policy==NAVY && event>=ST_EVENT_MONSTER_OFFER && event<=ST_EVENT_HULL_UPGRADE)
        return g.credits>3000u || event==ST_EVENT_MONSTER_REWARD || event==ST_EVENT_DRAGONFLY_REWARD;
    return 0;
}
static int controlled(unsigned good){return good==ST_GOOD_BLASTERS || good==ST_GOOD_CRYSTALS;}
/* Win-oriented host policy. No future RNG, remote stock or exact enemy
 * gear/skills. Estimates use catalog prices and the player's own ship. */
static uint32_t shield_capacity(void){
    unsigned i;
    uint32_t total=0;
    for(i=0;i<ST_SLOTS;i++)if(g.shield[i]>=0)total+=st_shields[(unsigned)g.shield[i]].power;
    return total;
}
/* Keep revision 3 for roles/levels where v4 was not reliably stronger.
 * For an Impossible merchant, return to the cautious policy if a rescue,
 * low cash or equipment loss destroys the ability to trade at scale. */
static int patrol(void){
    return cfg.specialty==HUNTER || cfg.specialty==RAIDER || cfg.specialty==QUEST_RUNNER;
}
static int growth_policy(void){
    if(cfg.specialty)return 1;
    return cfg.adaptive && policy==MERCHANT &&
        (difficulty>=4u || (difficulty==3u && (cfg.focused&FOCUS_TRADE_LANE)));
}
static int informed_policy(void){return cfg.informed && growth_policy();}
static int focused_option(unsigned flag){return growth_policy() && (cfg.focused&flag)!=0u;}
static int news_policy(void){return informed_policy() || focused_option(FOCUS_NEWS);}
static int cargo_hull_policy(void){return informed_policy() || focused_option(FOCUS_HULLS);}
static int growth_ready(void){
    return growth_policy() && !g.debt && g.ship_type!=0u &&
        shield_capacity()>=100u && g.credits>=12000u;
}
static int capital_style(void){
    return cfg.capital && (!cfg.adaptive || (growth_policy() && !growth_ready()));
}
static unsigned growth_ship_choice(void);
static unsigned moon_replacement(unsigned world,int exact);
static int moon_finance_ready(void){
    if(focused_option(FOCUS_FINANCE)){
        if(g.campaign.moon_bought || g.debt)return 0;
        if(g.credits>=ST_EVENT_MOON_PRICE+5000u)return 1;
        if(st_campaign_event(&g)==ST_EVENT_MOON_SALE && moon_replacement(g.current,1)<ST_BUYABLE_SHIPS)return 1;
        return focused_moon_target()<ST_SYSTEMS;
    }
    return informed_policy() && !g.campaign.moon_bought && !g.debt && st_career_worth(&g)>=565000L;
}
static uint32_t voyage_reserve(void){
    const STShipType *sh=&st_shiptypes[g.ship_type];
    return 180u+2u*st_game_next_service_cost(&g)+g.debt/10u+
        (uint32_t)ST_BOT_REPAIR_PRICE(sh->repair_cost)*st_game_hull_max(&g)/3u;
}
static uint32_t working_capital(void){
    uint32_t cash=g.credits;
    return voyage_reserve()+st_game_fuel_tanks(&g)*st_game_fuel_cost(&g)+
        (cash<4000u?cash/4u:cash/3u);
}
static int buy_for_survival(unsigned category,unsigned item,uint32_t list_price){
    uint32_t price=list_price*(100u-g.trader_skill)/100u;
    return g.credits>price && g.credits-price>=working_capital() &&
        st_game_equipment_buy_status(&g,(uint8_t)category,(uint8_t)item)==ST_TRADE_OK &&
        run(EQUIP,category,item,0);
}
static int ship_utility(const STShipType *sh){
    unsigned fighter=(policy==NAVY || policy==PIRATE || policy==EXPLORER);
    return 5*sh->cargo_bays+5*sh->fuel_tanks+65*sh->shield_slots+
        (fighter?38:12)*sh->weapon_slots+20*sh->gadget_slots+
        15*sh->crew_quarters+sh->hull_strength/2-6*sh->fuel_cost;
}
/* Revision 3: liquidity before optional maintenance. Use exact visible
 * refund/delta quotes, not trial execution or future RNG. Preserve special
 * equipment and accepted passenger/reactor commitments. */
static uint32_t liquidity_floor(void){
    return 650u+2u*st_game_next_service_cost(&g)+g.debt/10u+
        (uint32_t)st_game_fuel_tanks(&g)*st_game_fuel_cost(&g);
}
static void recover_liquidity(void){
    unsigned pass,cat,i,best_cat,best_slot,best_ship;
    uint32_t target,refund,best_refund;
    int32_t delta,best_delta;
    if(g.game_over || g.encounter.active)return;
    /* Stop recurring costs before spending the last credits. */
    if(g.services.insurance && g.credits<3u*st_game_next_service_cost(&g)+800u)run(INSURANCE,0,0,0);
    while(st_mercenary_count(&g) && g.credits<4u*st_game_next_service_cost(&g)+800u)
        if(!run(DISMISS,0,0,0))break;
    for(pass=0u;pass<ST_SLOTS*3u+1u;pass++){
        const int8_t *const slots[]={g.weapon,g.shield,g.gadget};
        static const uint8_t ordinary[]={ST_BUYABLE_WEAPONS,ST_BUYABLE_SHIELDS,ST_BUYABLE_GADGETS};
        target=liquidity_floor();
        if(g.debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)target+=g.debt-ST_BANK_MAX_DEBT_FOR_TRAVEL;
        if(g.credits>=target)break;
        /* Downgrading a distressed ship can restore both fuel and hull.
         * Prefer a useful cheap ship, retaining special gear when possible.
         * Never sell a committed reactor ship or discard held quest cargo. */
        best_ship=ST_BUYABLE_SHIPS;best_delta=0;
        if(!st_game_hold(&g) && !st_reactor_active(&g) && g.wild.status!=1u)
            for(i=0u;i<ST_BUYABLE_SHIPS;i++){
                const STShipType *next=&st_shiptypes[i];
                if(i==g.ship_type || next->price>=st_shiptypes[g.ship_type].price ||
                   next->min_tech>g.galaxy.systems[g.current].market.tech ||
                   st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) ||
                   !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
                delta=st_game_ship_delta(&g,(uint8_t)i);
                if(delta<best_delta){best_ship=i;best_delta=delta;}
            }
        best_cat=3u;best_slot=ST_SLOTS;best_refund=0u;
        /* Least harmful ordinary gear first: surplus bays, nonessential
         * gadgets, spare guns, then shields/single weapons if desperate.
         * Never disarm a Wild transport. A sole shield is worth retaining
         * if a cheaper hull is a better way to release cash. */
        {unsigned best_rank=255u;
         for(cat=0u;cat<3u;cat++)for(i=0u;i<ST_SLOTS;i++){
            unsigned rank,item;
            if(slots[cat][i]<0 || slots[cat][i]>=ordinary[cat])continue;
            item=(unsigned)slots[cat][i];
            if(cat==ST_EQUIP_WEAPON && g.wild.status==1u)continue;
            if(st_game_equipment_sell_quote(&g,(uint8_t)cat,(uint8_t)i,&refund)!=ST_TRADE_OK || !refund)continue;
            if(cat==ST_EQUIP_GADGET)rank=item==ST_GADGET_EXTRA_BAYS?0u:
                item==ST_GADGET_TARGETING && policy==MERCHANT?1u:4u;
            else if(cat==ST_EQUIP_WEAPON)rank=i?2u:6u;
            else rank=i?3u:5u;
            if(rank<best_rank || (rank==best_rank && refund>best_refund)){
                best_rank=rank;best_cat=cat;best_slot=i;best_refund=refund;
            }
         }
         if(best_ship<ST_BUYABLE_SHIPS && (uint32_t)(-best_delta)>=1000u &&
            (((policy==MERCHANT || cfg.specialty) && difficulty>=3u && best_ship==0u) ||
             best_cat==3u || (best_rank>=5u && (uint32_t)(-best_delta)>best_refund))){
             if(run(SHIP,best_ship,0,0)){++stats.recovery_ships;continue;}
         }
        }
        if(best_cat<3u && run(SELL_EQUIP,best_cat,best_slot,0)){++stats.recovery_sales;continue;}
        /* Loans are expensive, but can be preferable to being stranded.
         * Borrow only a small working-capital shortfall, even if already
         * carrying debt. Never borrow to push debt over the travel ceiling. */
        if(g.debt<ST_BANK_MAX_DEBT_FOR_TRAVEL && st_game_available_loan(&g)){
            uint32_t n=min32(target-g.credits,700u);
            n=min32(n,ST_BANK_MAX_DEBT_FOR_TRAVEL-g.debt);
            if(n && run(BORROW,0,0,n))++stats.recovery_loans;
        }
        break;
    }
    if(g.debt>ST_BANK_MAX_DEBT_FOR_TRAVEL && g.credits){
        uint32_t excess=g.debt-ST_BANK_MAX_DEBT_FOR_TRAVEL;
        run(REPAY,0,0,min32(g.credits,excess));
    }
}
/* Upgrade at most one ordinary item per category per visit. The price
 * and reserve must fit even without the refund. Do not sell special gear
 * or leave a slot empty at the command limit. */
static void patrol_upgrade(unsigned category){
    int shield=category==ST_EQUIP_SHIELD;
    unsigned i,item=(shield?ST_BUYABLE_SHIELDS:ST_BUYABLE_WEAPONS)-1u;
    const STWeaponType *upgrade=shield?&st_shields[item]:&st_weapons[item];
    const STShipType *ship=&st_shiptypes[g.ship_type];
    const int8_t *slots=shield?g.shield:g.weapon;
    unsigned count=shield?ship->shield_slots:ship->weapon_slots;
    if(g.debt || g.galaxy.systems[g.current].market.tech<upgrade->min_tech ||
       st_game_spendable(&g)<=upgrade->price+(shield?25000u:30000u) ||
       cfg.max_commands-stats.attempted<2u)return;
    for(i=0;i<count;i++)if(slots[i]>=0 && (unsigned)slots[i]<item){
        if(run(SELL_EQUIP,category,i,0))require(run(EQUIP,category,item,0),"patrol refit unavailable");
        break;
    }
}
static void maintain_competitive(void){
    const STShipType *ship=&st_shiptypes[g.ship_type];
    unsigned i,j,offer,best=ST_BUYABLE_SHIPS;
    uint32_t reserve;
    int64_t best_score=0;
    /* A separate experiment: legally convert the starting Gnat into a
     * smaller, longer-range trader and working capital at a real shipyard. */
    if(cfg.flea_start && !stats.voyages && !g.days && g.ship_type==ST_SHIP_GNAT &&
        !st_game_hold(&g) && st_game_ship_delta(&g,0u)<0){
        if(run(SHIP,0u,0,0)){
            ship=&st_shiptypes[g.ship_type];stats.flea_start_applied=1u;
        }
    }
    /* On Beginner and Easy, the patrol keeps the starting Gnat unless
     * forced to liquidate. A voluntary Flea trade can strand it on Easy. */
    if(capital_style() && ((policy==MERCHANT && difficulty>=3u) || (cfg.specialty && difficulty>=2u)) &&
       g.ship_type==ST_SHIP_GNAT &&
       g.days<40u && g.credits<12000u && !st_game_hold(&g) && !st_reactor_active(&g) &&
       g.wild.status!=1u && st_crew_occupied_berths(&g)<=1u &&
       st_game_ship_gear_fits(&g,0u) && st_game_ship_delta(&g,0u)<-1000L){
        if(run(SHIP,0u,0,0)){++stats.planned_flea;ship=&st_shiptypes[g.ship_type];}
    }
    if(cfg.resilient){
        recover_liquidity();ship=&st_shiptypes[g.ship_type];
        reserve=liquidity_floor();
        if(g.debt && g.credits>reserve)run(REPAY,0,0,min32(g.debt,g.credits-reserve));
    }else{
    /* Avoid compounding bank interest, but retain enough to trade/refuel. */
    reserve=voyage_reserve()+350u;
    if(g.debt && g.credits>reserve)run(REPAY,0,0,min32(g.debt,g.credits-reserve));
    if(g.credits<400u && !g.debt && st_game_available_loan(&g))run(BORROW,0,0,700u);
    /* Legal last-resort liquidation, instead of giving up at zero cash.
     * Avoid selling quest equipment or replacing a committed quest ship. */
    if(g.credits<300u && !st_game_available_loan(&g) && !g.campaign.moon_bought){
        for(i=0;i<ST_SLOTS;i++)if(g.gadget[i]==ST_GADGET_EXTRA_BAYS){run(SELL_EQUIP,ST_EQUIP_GADGET,i,0);break;}
        if(g.credits<300u && g.ship_type!=0u && !st_game_hold(&g) && !st_reactor_active(&g) &&
            g.wild.status!=1u && st_crew_occupied_berths(&g)<=1u &&
            st_game_ship_gear_fits(&g,0u) && st_game_ship_delta(&g,0u)<-1000L){
            if(run(SHIP,0u,0,0))ship=&st_shiptypes[g.ship_type];
        }
    }
    }
    if(g.fuel<st_game_fuel_tanks(&g))run(FUEL,0,0,UINT8_MAX);
    reserve=cfg.resilient?liquidity_floor():voyage_reserve();
    if(g.hull<st_game_hull_max(&g) && g.credits>reserve){
        uint32_t points=ship->repair_cost?(g.credits-reserve)/ST_BOT_REPAIR_PRICE(ship->repair_cost):UINT16_MAX;
        if(points)run(REPAIR,0,0,min32(points,UINT16_MAX));
    }
    /* A pod costs 2k and makes catastrophic loss recoverable. Do not use
     * all early working capital to buy one. */
    if(!g.services.escape_pod && g.credits>=(capital_style() && (policy==MERCHANT || cfg.specialty)?10000u:4500u) && g.credits>ST_ESCAPE_POD_COST+working_capital())
        run(POD,0,0,0);
    if(g.services.escape_pod && !g.services.insurance && g.credits>10000u &&
        st_game_ship_tradein(&g)>15000L)run(INSURANCE,0,0,0);
    if(g.services.insurance && g.credits<2u*st_game_next_service_cost(&g)+500u)
        run(INSURANCE,0,0,0);
    if(st_mercenary_count(&g) && g.credits<5u*st_game_next_service_cost(&g)+500u)
        run(DISMISS,0,0,0);
    if(g.debt || g.campaign.moon_bought || moon_finance_ready() || (cfg.resilient && g.credits<2u*liquidity_floor()))return;
    /* On an armed, shield-capable hull, install inexpensive shields before
     * buying expensive offensive gear or a bigger ship. */
    /* A hull replacement sells ordinary gear. Select the hull first, and
     * reserve the cash to fit it rather than buying then discarding gear. */
    if(growth_policy() && !st_game_hold(&g) && !st_reactor_active(&g) && g.wild.status!=1u && g.credits<350000u){
        best=growth_ship_choice();
        if(best<ST_BUYABLE_SHIPS && run(SHIP,best,0,0)){
            ++stats.growth_upgrades;
            /* Budgeted together with the hull. Respect actual shipyard
             * eligibility; do not inject gear or cash. */
            if(g.shield[0]<0)run(EQUIP,ST_EQUIP_SHIELD,0u,0u);
            if(!patrol() && st_shiptypes[g.ship_type].weapon_slots && g.weapon[0]<0)run(EQUIP,ST_EQUIP_WEAPON,0u,0u);
        }
    }else if(!growth_policy() && !st_game_hold(&g) && g.credits<350000u){
        for(i=0;i<ST_BUYABLE_SHIPS;i++){
            const STShipType *next=&st_shiptypes[i];
            int gain=ship_utility(next)-ship_utility(ship);
            int32_t delta;
            int64_t score;
            if(gain<=0 || next->min_tech>g.galaxy.systems[g.current].market.tech ||
                st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) ||
                !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
            delta=st_game_ship_delta(&g,(uint8_t)i);
            if(delta<=0 || (uint32_t)delta>=g.credits ||
                g.credits-(uint32_t)delta<working_capital()+
                (next->shield_slots?st_shields[0].price:0u)+(next->weapon_slots?st_weapons[0].price:0u))continue;
            if(difficulty>=2u && !next->shield_slots)continue;
            /* Retain a low-exposure Flea until a meaningful trading/defense
             * upgrade is affordable, instead of churning cheap hulls. */
            if(cfg.resilient && policy==MERCHANT && difficulty>=3u && g.ship_type==0u &&
                g.credits<(capital_style()?65000u:35000u))continue;
            /* Prefer an affordable incremental improvement, not the biggest
             * hull regardless of cash left or fuel/repair costs. */
            score=(int64_t)gain*100000L/(1000L+delta);
            if(score>best_score){best_score=score;best=i;}
        }
        if(best<ST_BUYABLE_SHIPS)run(SHIP,best,0,0);
    }
    ship=&st_shiptypes[g.ship_type];
    if(g.credits>=450000u)return;
    if(patrol()){
        patrol_upgrade(ST_EQUIP_SHIELD);
        patrol_upgrade(ST_EQUIP_WEAPON);
    }
    /* Fill another shield slot after a purchase; invest in better weapons
     * only with a comfortable cash buffer. */
    for(i=0;i<ship->shield_slots;i++)if(g.shield[i]<0){
        for(j=0;j<ST_BUYABLE_SHIELDS;j++)
            if(buy_for_survival(ST_EQUIP_SHIELD,j,st_shields[j].price))break;
        break;
    }
    if(policy!=MERCHANT || g.credits>=30000u || (ship->weapon_slots && g.weapon[0]<0)){
        for(i=0;i<ship->weapon_slots;i++)if(g.weapon[i]<0){
            if(growth_policy() && !patrol()){
                /* A merchant needs credible defense while retaining trade capital. */
                if(!i)buy_for_survival(ST_EQUIP_WEAPON,0u,st_weapons[0].price);
            }else for(j=ST_BUYABLE_WEAPONS;j>0;j--)
                if(buy_for_survival(ST_EQUIP_WEAPON,j-1u,st_weapons[j-1u].price))break;
            break;
        }
    }
    /* Reserve a gadget slot for survival rather than filling every slot
     * with cargo bays. The first two upgrades help both trade and combat. */
    {
        static const uint8_t order[]={ST_GADGET_NAVIGATING,ST_GADGET_AUTO_REPAIR,
            ST_GADGET_CLOAKING,ST_GADGET_TARGETING,ST_GADGET_EXTRA_BAYS};
        static const uint8_t growth_order[]={ST_GADGET_EXTRA_BAYS,ST_GADGET_AUTO_REPAIR,
            ST_GADGET_NAVIGATING,ST_GADGET_CLOAKING};
        static const uint8_t mission_order[]={ST_GADGET_TARGETING,ST_GADGET_NAVIGATING,ST_GADGET_AUTO_REPAIR,ST_GADGET_EXTRA_BAYS};
        const uint8_t *choices=growth_policy()?growth_order:order;
        unsigned count=growth_policy()?sizeof(growth_order):sizeof(order);
        if(cfg.specialty==QUEST_RUNNER && g.ship_type==HORNET){
            choices=mission_order;count=sizeof(mission_order);
        }
        for(i=0;i<count;i++){
            unsigned item=choices[i];
            if(item==ST_GADGET_TARGETING && policy==MERCHANT)continue;
            if(item==ST_GADGET_EXTRA_BAYS && (growth_policy()?st_game_has_gadget(&g,ST_GADGET_EXTRA_BAYS):
                (!st_game_has_gadget(&g,ST_GADGET_AUTO_REPAIR) || !st_game_has_gadget(&g,ST_GADGET_NAVIGATING))))continue;
            if(item!=ST_GADGET_EXTRA_BAYS && st_game_has_gadget(&g,(uint8_t)item))continue;
            if(buy_for_survival(ST_EQUIP_GADGET,item,st_gadgets[item].price))break;
        }
    }
    offer=st_mercenary_offer(&g);
    if(offer && g.credits>12000u && st_crew_occupied_berths(&g)<st_crew_capacity(g.ship_type)){
        unsigned gain=0;
        for(i=0;i<4u;i++){
            unsigned skill=st_mercenary_skill(&g,(uint8_t)offer,(uint8_t)i);
            unsigned have=st_game_effective_skill(&g,(uint8_t)i);
            if(skill>have)gain+=(skill-have)*(i==ST_SKILL_PILOT || i==ST_SKILL_ENGINEER?2u:1u);
        }
        if(gain>=4u && g.credits>100u*st_mercenary_wage(&g,(uint8_t)offer))run(HIRE,offer,0,0);
    }
}
static void maintain(void){
    if(cfg.competitive){maintain_competitive();return;}
    unsigned i,j,best=ST_BUYABLE_SHIPS,offer;
    int32_t best_delta=0;
    const STShipType *ship=&st_shiptypes[g.ship_type];
    const unsigned combat=policy==PIRATE || policy==NAVY || policy==EXPLORER;
    const unsigned scarab=g.scarab_status==ST_SCARAB_HUNT;
    unsigned dismissed=0;
    uint32_t reserve;
    if(g.debt && g.credits>g.debt+1200u)run(REPAY,0,0,g.debt);
    if(g.credits<400u && !g.debt && st_game_available_loan(&g))run(BORROW,0,0,600u);
    if(g.fuel<st_game_fuel_tanks(&g))run(FUEL,0,0,UINT8_MAX);
    reserve=180u+2u*st_game_next_service_cost(&g)+g.debt/10u+st_game_fuel_tanks(&g)*st_game_fuel_cost(&g);
    if(g.hull<st_game_hull_max(&g) && g.credits>reserve){
        uint32_t points=ship->repair_cost?(g.credits-reserve)/ST_BOT_REPAIR_PRICE(ship->repair_cost):UINT16_MAX;
        if(points)run(REPAIR,0,0,min32(points,UINT16_MAX));
    }
    if(!g.debt && g.credits>4000u && (g.credits<400000u || g.campaign.moon_bought) && !st_game_hold(&g)){
        unsigned old_value=ship->cargo_bays+(combat?30u*ship->weapon_slots+15u*ship->shield_slots:0u);
        for(i=0;i<ST_BUYABLE_SHIPS;i++){
            const STShipType *next=&st_shiptypes[i];
            unsigned value=next->cargo_bays+(combat?30u*next->weapon_slots+15u*next->shield_slots:0u);
            int32_t delta;
            if(value<=old_value || next->min_tech>g.galaxy.systems[g.current].market.tech ||
               st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) || !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
            delta=st_game_ship_delta(&g,(uint8_t)i);
            if(delta>0 && (uint32_t)delta<g.credits/2u){
                best=i;best_delta=delta;old_value=value;
            }
        }
        if(best<ST_BUYABLE_SHIPS && best_delta>0)run(SHIP,best,0,0);
    }
    ship=&st_shiptypes[g.ship_type];
    if(combat && !g.debt && (g.credits<400000u || st_campaign_open_quests(&g))){
        for(i=0;i<ship->weapon_slots;i++)if(g.weapon[i]<0){
            for(j=scarab?1u:ST_BUYABLE_WEAPONS;j>0;j--)if(st_weapons[j-1u].price<g.credits/3u &&
                st_weapons[j-1u].min_tech<=g.galaxy.systems[g.current].market.tech){
                run(EQUIP,ST_EQUIP_WEAPON,j-1u,0);break;
            }
            break;
        }
        /* Replace ordinary weak gear only if its replacement is already
         * affordable; never sell Morgan's unique laser. */
        if(!scarab && g.credits>30000u && ship->weapon_slots &&
            g.weapon[ship->weapon_slots-1u]>=0){
            unsigned weakest=0;
            for(i=1;i<ship->weapon_slots;i++)if(g.weapon[i]<g.weapon[weakest])weakest=i;
            for(j=ST_BUYABLE_WEAPONS;j>0;j--)if((int)(j-1u)>g.weapon[weakest] &&
                st_weapons[j-1u].price<g.credits/3u &&
                st_weapons[j-1u].min_tech<=g.galaxy.systems[g.current].market.tech){
                if(run(SELL_EQUIP,ST_EQUIP_WEAPON,weakest,0))run(EQUIP,ST_EQUIP_WEAPON,j-1u,0);
                break;
            }
        }
        if(scarab && scarab_power()<30u && g.credits>10000u &&
            st_weapons[0].min_tech<=g.galaxy.systems[g.current].market.tech){
            for(i=0;i<ship->weapon_slots;i++)if(g.weapon[i]==1 || g.weapon[i]==2){
                if(g.wild.status!=1u && run(SELL_EQUIP,ST_EQUIP_WEAPON,i,0))run(EQUIP,ST_EQUIP_WEAPON,0,0);
                break;
            }
        }
        for(i=0;i<ship->shield_slots;i++)if(g.shield[i]<0){
            for(j=ST_BUYABLE_SHIELDS;j>0;j--)if(st_shields[j-1u].price<g.credits/3u &&
                st_shields[j-1u].min_tech<=g.galaxy.systems[g.current].market.tech){
                run(EQUIP,ST_EQUIP_SHIELD,j-1u,0);break;
            }
            break;
        }
    }
    if(!g.services.escape_pod && g.credits>8000u)run(POD,0,0,0);
    if(g.services.escape_pod && !g.services.insurance && g.credits>10000u)run(INSURANCE,0,0,0);
    if(g.services.insurance && g.credits<500u)run(INSURANCE,0,0,0);
    if(st_mercenary_count(&g) && (g.credits<4u*st_game_next_service_cost(&g) ||
        (cfg.coverage && g.days>=hire_day+5u && seed%3u==0u)))
        dismissed=(unsigned)run(DISMISS,0,0,0);
    offer=st_mercenary_offer(&g);
    if(!dismissed && offer && g.credits>5000u && st_crew_occupied_berths(&g)<st_crew_capacity(g.ship_type)){
        unsigned role=combat?ST_SKILL_FIGHTER:ST_SKILL_TRADER;
        if(st_mercenary_skill(&g,(uint8_t)offer,(uint8_t)role)>st_game_effective_skill(&g,(uint8_t)role))
            if(run(HIRE,offer,0,0))hire_day=g.days;
    }
    /* Coverage-only branch: voluntarily discharge Wild via shop commands.
     * No quest flag or live weapon array is edited by the harness. */
    if(cfg.coverage && seed%4u==2u && g.wild.status==1u && !deliberate_departure){
        for(i=0;i<ST_SLOTS;){
            if(g.weapon[i]==1 || g.weapon[i]==2){if(run(SELL_EQUIP,ST_EQUIP_WEAPON,i,0))continue;}
            ++i;
        }
        deliberate_departure=1;
    }
}
static uint32_t route_cost(unsigned to){
    return (uint32_t)st_game_fuel_cost(&g)*(st_is_wormhole_route(&g.galaxy,g.current,(uint8_t)to)?
        25u:st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[to]));
}
/* Visible geography and estimated market prices, not remote stock or
 * future quote rolls. Unvisited resource modifiers are not visible. */
static int32_t forecast_bid(unsigned world,unsigned good){
    STWorldMarket w=g.galaxy.systems[world].market;
    int32_t bid;
    w.status=ST_STATUS_UNEVENTFUL;
    if(!visits[world])w.resource=0u;
    bid=st_sell_price(st_standard_price((uint8_t)good,w),g.police_score<-5);
    if(news_policy() && bid>0){
        unsigned now=stats.voyages+1u;
        /* A reported crisis persists through the next daily update with
         * 85% probability. Decay with time; do not read remote status. */
        if(reported_at[world] && reported_at[world]>=price_seen_at[world] && st_goods[good].double_price_status>=0 &&
           reported_status[world]==(uint8_t)st_goods[good].double_price_status){
            unsigned age=now-reported_at[world]+1u;
            uint32_t persistence=1000u;
            while(age-- && persistence)persistence=persistence*85u/100u;
            bid+=(int32_t)((uint32_t)bid*persistence/2000u);
        }else if(price_seen_at[world] && remembered[world][good]){
            unsigned age=now-price_seen_at[world]+1u;
            uint32_t confidence=500u;
            while(age-- && confidence)confidence=confidence*85u/100u;
            bid+=(int32_t)(((int64_t)remembered[world][good]-bid)*confidence/1000);
        }
    }else if(visits[world] && bid>0 && remembered[world][good])bid=(bid+remembered[world][good])/2;
    return bid;
}
/* Route exposure is driven by the destination's government, not distance:
 * each warp has twenty contact ticks. Fleas halve ordinary contact rates.
 * These are opportunity-cost weights, not an exact actuarial prediction. */
static uint32_t route_exposure(unsigned world){
    const STPolitics *p=&st_politics[g.galaxy.systems[world].market.politics];
    uint32_t danger=p->pirates,police=p->police;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_scenario() || st_lab_mode()==ST_LAB_IMPOSSIBLE_PLUS){
        danger=st_lab_pirates(p->pirates);police=st_lab_police(p->police);
    }
#endif
    if(g.police_score<-5)danger+=police*(g.police_score<-70?3u:(g.police_score<-30?2u:1u));
    return danger;
}
/* Approximate chance of at least one ordinary pirate contact across the
 * nominal voyage ticks, using the public government strength and the
 * exact per-tick Flea rounding. Actual contacts/quest overrides differ. */
static uint32_t pirate_exposure_for(unsigned world,unsigned ship){
    uint32_t p=st_politics[g.galaxy.systems[world].market.politics].pirates;
    unsigned range=44u-2u*difficulty,i;
    uint32_t clear=10000u;
#ifdef ST_CHALLENGE_LAB
    if(st_lab_scenario() || st_lab_mode()==ST_LAB_IMPOSSIBLE_PLUS)p=st_lab_pirates((uint8_t)p);
#endif
    if(ship==0u)p=(p+1u)/2u;
    for(i=0u;i<ST_ROUTE_ROLLS;i++)clear=clear*(range-p)/range;
    return 10000u-clear;
}
static uint32_t pirate_exposure(unsigned world){return pirate_exposure_for(world,g.ship_type);}
static uint32_t route_danger(unsigned world){
    uint32_t danger=route_exposure(world);
    uint32_t hp=g.hull+shield_capacity()+40u;
    unsigned pilot=st_game_effective_skill(&g,ST_SKILL_PILOT);
    unsigned engineer=st_game_effective_skill(&g,ST_SKILL_ENGINEER);
    uint32_t penalty;
    if(!difficulty)return danger*2u;
    penalty=danger*(80u+min32(g.credits/25u,1000u))*(difficulty+2u)*100u/
        (hp*(2u+pilot/3u)*(1u+engineer/5u));
    if(g.ship_type==0u)penalty=penalty*2u/3u;
    if(capital_style() && difficulty>=2u){
        uint32_t p=pirate_exposure(world);
        uint32_t cash_cost=75u+min32(g.credits/30u,600u);
        /* A poor captain cannot afford a long sequence of no-profit
         * high-risk voyages. Account for the cost of one risky contact
         * rather than only the expected hull damage. */
        penalty+=p*cash_cost/10000u;
    }
    return penalty;
}
static uint32_t cargo_risk(unsigned world,uint32_t value){
    uint32_t hp=g.hull+shield_capacity()+50u;
    uint32_t risk=route_exposure(world)*(difficulty+1u)*10u*100u/hp;
    if(!difficulty)return 0u;
    if(g.ship_type==0u)risk/=2u;
    if(st_game_effective_skill(&g,ST_SKILL_PILOT)>=9u)risk=risk*2u/3u;
    if(capital_style() && difficulty>=2u){
        /* Estimate expected surrender/loss fraction, not certain loss.
         * Fragile ships and poor captains need a bigger safety margin. */
        uint32_t p=pirate_exposure(world),loss=400u;
        /* An unshielded merchant often surrenders the entire load. Price
         * that exposure directly instead of assuming a partial loss. */
        if(focused_option(FOCUS_TRADE_LANE) && !shield_capacity())
            return (uint32_t)((uint64_t)value*p/10000u);
        if(g.ship_type==0u)loss=550u;
        else if(shield_capacity()>=200u)loss=120u;
        else if(shield_capacity()>=100u)loss=220u;
        if(g.credits<3000u)loss+=100u;
        risk=min32(850u,risk/2u+p*loss/10000u);
    }
    return (uint32_t)((uint64_t)value*min32(capital_style()?850u:650u,risk)/1000u);
}
/* Visible, conservative one-leg trading estimate for a proposed hull.
 * Only local stock and quotes, public geography and estimated/remembered
 * destination prices. Neither remote inventory nor live RNG is queried.
 * First shield is included in the new-hull risk estimate and outfitting
 * budget; candidate hull starts at full fuel/hull as in the real purchase. */
static uint32_t hull_margin(unsigned model,unsigned bays,uint32_t cash,unsigned range,uint32_t hp){
    unsigned to,i;
    uint32_t best=0u,unit=ST_BOT_REPAIR_PRICE(st_shiptypes[model].fuel_cost);
    for(to=0u;to<ST_SYSTEMS;to++)if(can_warp(g.current,to,range)){
        uint32_t cost=unit*(st_is_wormhole_route(&g.galaxy,g.current,(uint8_t)to)?25u:
            st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[to]));
        uint32_t chance=pirate_exposure_for(to,model);
        uint32_t loss=hp>=300u?120u:hp>=180u?220u:model==0u?550u:400u;
        uint32_t funds=cash>cost+150u?cash-cost-150u:0u;
        int64_t total=0;
        unsigned room=bays;
        uint16_t remaining[ST_GOODS];
        int64_t profit[ST_GOODS];
        for(i=0u;i<ST_GOODS;i++){
            uint32_t ask=st_game_port_buy_price(&g,i);
            remaining[i]=g.galaxy.systems[g.current].stock[i];
            profit[i]=!ask || controlled(i)?0:
                (int64_t)forecast_bid(to,i)-ask-(int64_t)ask*chance*loss/10000000;
        }
        while(room && funds){
            unsigned good=ST_GOODS;
            int64_t gain=0;
            for(i=0u;i<ST_GOODS;i++)if(remaining[i] && profit[i]>gain && st_game_port_buy_price(&g,i)<=funds){
                gain=profit[i];good=i;
            }
            if(good==ST_GOODS)break;
            {uint32_t n=min32(room,min32(remaining[good],funds/st_game_port_buy_price(&g,good)));
             room-=n;funds-=n*st_game_port_buy_price(&g,good);remaining[good]-=(uint16_t)n;total+=gain*n;}
        }
        total-=cost+st_game_next_service_cost(&g)+chance/80u;
        if(total>best)best=(uint32_t)total;
    }
    return best;
}
static unsigned growth_ship_choice(void){
    unsigned i,best=ST_BUYABLE_SHIPS,bays=st_game_cargo_bays(&g);
    uint32_t old_margin,best_rate=0u;
    if(g.debt || g.campaign.moon_bought || g.credits<25000u || st_game_hold(&g))return best;
    if(patrol()){
        /* Keep 150k for outfitting and stock after switching to a
         * Hornet. A cargo-only upgrade would displace the patrol ship. */
        const STShipType *patrol=&st_shiptypes[HORNET];
        if(g.ship_type==HORNET)return best;
        if(g.galaxy.systems[g.current].market.tech>=patrol->min_tech &&
           st_game_ship_gear_fits(&g,HORNET) && st_crew_occupied_berths(&g)<=st_crew_capacity(HORNET) &&
           (int64_t)st_game_spendable(&g)>st_game_ship_delta(&g,HORNET)+150000L)return HORNET;
    }
    old_margin=hull_margin(g.ship_type,bays,g.credits,st_game_fuel_tanks(&g),g.hull+shield_capacity());
    for(i=0u;i<ST_BUYABLE_SHIPS;i++){
        const STShipType *next=&st_shiptypes[i];
        uint32_t outfit,investment,left,new_margin,gain,rate,capital;
        int32_t delta;
        /* Larger cargo capacity, a real shield slot, and an affordable
         * weapon are the useful upgrades for a lawful merchant. */
        if(next->cargo_bays<=bays || !next->shield_slots || (!cargo_hull_policy() && !next->weapon_slots) ||
           next->min_tech>g.galaxy.systems[g.current].market.tech ||
           st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) ||
           !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
        delta=st_game_ship_delta(&g,(uint8_t)i);
        if(delta<=0)continue;
        outfit=st_shields[0].price+(!cargo_hull_policy() || next->weapon_slots?st_weapons[0].price:0u);
        investment=(uint32_t)delta+outfit;
        if(investment>=g.credits)continue;
        left=g.credits-investment;
        /* Two plausible ordinary cargo loads and a quarter of the
         * current cash must survive even after conservative list-price
         * outfitting. Keep all special-gear transfer guards. */
        capital=500u*next->cargo_bays;
        if(capital<10000u)capital=10000u;
        if(capital<g.credits/4u)capital=g.credits/4u;
        if(left<capital)continue;
        new_margin=hull_margin(i,next->cargo_bays,left,next->fuel_tanks,next->hull_strength+st_shields[0].power);
        if(new_margin<=old_margin)continue;
        gain=new_margin-old_margin;
        /* Do not spend 50k for an estimated 50 credits extra per voyage.
         * Payback <= 100 profitable legs, not an arbitrary hull ladder. */
        if((uint64_t)gain*100u<investment)continue;
        rate=(uint32_t)((uint64_t)gain*100000u/investment);
        if(rate>best_rate){best_rate=rate;best=i;}
    }
    return best;
}
/* Conservative remote estimate using public technology and own trade-in
 * value. Exact local quote remains authoritative. No hidden offer lookup. */
static unsigned moon_replacement(unsigned world,int exact){
    unsigned i,best=ST_BUYABLE_SHIPS,tech;
    int best_utility=INT_MIN;
    uint32_t retained=0u;
    if(world>=ST_SYSTEMS || g.debt || g.campaign.moon_bought || g.credits>=ST_EVENT_MOON_PRICE+5000u ||
       st_game_hold(&g) || st_reactor_active(&g) || g.wild.status==1u ||
       (int64_t)g.credits+st_game_ship_without_cargo(&g,0u)<(int64_t)ST_EVENT_MOON_PRICE+20000L)return best;
    tech=g.galaxy.systems[world].market.tech;
    if(tech<st_shields[0].min_tech)return best;
    for(i=0u;i<ST_SLOTS;i++){
        if(g.weapon[i]>=(int)ST_BUYABLE_WEAPONS)retained+=st_weapons[(unsigned)g.weapon[i]].price*3u/4u;
        if(g.shield[i]>=(int)ST_BUYABLE_SHIELDS)retained+=st_shields[(unsigned)g.shield[i]].price*3u/4u;
        if(g.gadget[i]>=(int)ST_BUYABLE_GADGETS)retained+=st_gadgets[(unsigned)g.gadget[i]].price*3u/4u;
    }
    for(i=0u;i<ST_BUYABLE_SHIPS;i++){
        const STShipType *next=&st_shiptypes[i];
        int64_t delta;
        uint32_t outfit;
        int utility;
        if(i==g.ship_type || !next->shield_slots || next->min_tech>tech ||
           (next->weapon_slots && tech<st_weapons[0].min_tech) ||
           st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) ||
           !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
        delta=exact?st_game_ship_delta(&g,(uint8_t)i):
            (int64_t)next->price+retained-st_game_ship_without_cargo(&g,0u);
        if(delta>=0)continue;
        outfit=st_shields[0].price+(next->weapon_slots?st_weapons[0].price:0u);
        if((int64_t)g.credits-delta<(int64_t)ST_EVENT_MOON_PRICE+15000u+outfit)continue;
        utility=ship_utility(next);
        if(utility>best_utility){best=i;best_utility=utility;}
    }
    return best;
}
static unsigned focused_moon_target(void){
    unsigned i,best=ST_SYSTEMS,distance=UINT_MAX;
    if(!focused_option(FOCUS_FINANCE) || g.campaign.moon_bought || g.debt)return best;
    if(g.credits<ST_EVENT_MOON_PRICE+5000u &&
       (int64_t)g.credits+st_game_ship_without_cargo(&g,0u)<(int64_t)ST_EVENT_MOON_PRICE+20000L)return best;
    for(i=0u;i<ST_SYSTEMS;i++)if(known_moon_seller[i] && i!=g.current &&
       (g.credits>=ST_EVENT_MOON_PRICE+5000u || moon_replacement(i,0)<ST_BUYABLE_SHIPS)){
        unsigned d=st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i]);
        if(d<distance && first_hop(i)<ST_SYSTEMS){best=i;distance=d;}
    }
    return best;
}
/* Monetize only at an actual local moon offer. Preserve special
 * equipment/commitments; budget a protected hull and onward cash. */
static int finance_moon(void){
    unsigned i,best=ST_BUYABLE_SHIPS;
    int best_utility=INT_MIN;
    if(st_campaign_event(&g)!=ST_EVENT_MOON_SALE || g.credits>=ST_EVENT_MOON_PRICE+5000u ||
       st_game_hold(&g) || st_reactor_active(&g) || g.wild.status==1u)return 0;
    if(focused_option(FOCUS_FINANCE))best=moon_replacement(g.current,1);
    else if(!moon_finance_ready())return 0;
    else for(i=0u;i<ST_BUYABLE_SHIPS;i++){
        const STShipType *next=&st_shiptypes[i];
        int32_t delta;
        uint32_t outfit;
        int utility;
        if(!next->shield_slots || next->min_tech>g.galaxy.systems[g.current].market.tech ||
           st_crew_occupied_berths(&g)>st_crew_capacity((uint8_t)i) ||
           !st_game_ship_gear_fits(&g,(uint8_t)i))continue;
        delta=st_game_ship_delta(&g,(uint8_t)i);
        if(delta>=0)continue;
        outfit=st_shields[0].price+(next->weapon_slots?st_weapons[0].price:0u);
        if((int64_t)g.credits-delta<(int64_t)ST_EVENT_MOON_PRICE+15000u+outfit)continue;
        utility=ship_utility(next);
        if(utility>best_utility){best_utility=utility;best=i;}
    }
    if(best>=ST_BUYABLE_SHIPS || !run(SHIP,best,0,0))return 0;
    ++stats.moon_trade_downs;
    if(g.shield[0]<0)run(EQUIP,ST_EQUIP_SHIELD,0u,0u);
    if(st_shiptypes[g.ship_type].weapon_slots && g.weapon[0]<0)run(EQUIP,ST_EQUIP_WEAPON,0u,0u);
    return 1;
}
static void remember_headline(const STNewsStory *story){
    if(story->world>=ST_SYSTEMS)return;
    if(focused_option(FOCUS_FINANCE) && story->kind==ST_NEWS_MOON)known_moon_seller[story->world]=1u;
    if(!news_policy() || !story->kind || story->kind>7u)return;
    reported_status[story->world]=story->kind;
    reported_at[story->world]=stats.voyages+1u;
    ++stats.market_news;
}
static void observe_trade_port(void){
    unsigned i;
    for(i=0u;i<5u;i++)if(!stats.cash_milestone[i] && g.credits>=cash_targets[i])
        stats.cash_milestone[i]=stats.voyages+1u;
    if(!growth_policy())return;
    if(journey_pending){
        if(g.ship_type!=journey_ship){
            reset_trade_memory();
        }else if(g.current==journey_target){
            /* Actual realized cash/debt change, adjusted for missing
             * fuel/hull. This includes encounter and sale outcomes, not
             * hypothetical future stock. Exclude redirected trips. */
            int64_t net=(int64_t)g.credits-g.debt-journey_cash-
                (uint32_t)(st_game_fuel_tanks(&g)-g.fuel)*st_game_fuel_cost(&g)-
                (uint32_t)(st_game_hull_max(&g)-g.hull)*ST_BOT_REPAIR_PRICE(st_shiptypes[g.ship_type].repair_cost);
            int32_t *ema=&route_return[journey_origin][journey_target];
            uint8_t *samples=&route_samples[journey_origin][journey_target];
            if(net>1000000)net=1000000;
            if(net< -1000000)net=-1000000;
            *ema=*samples?(int32_t)((3*(int64_t)*ema+net)/4):(int32_t)net;
            if(*samples<255u)++*samples;
            ++stats.observed_legs;
        }
        journey_pending=0u;
    }
    route_last_seen[g.current]=stats.voyages+1u;
}
/* Choose a low-risk path to an already known mission target, rather than
 * blindly following the fewest jumps. No hidden future stock or RNG. */
static unsigned safe_first_hop(unsigned target){
    uint32_t cost[ST_SYSTEMS];
    uint8_t used[ST_SYSTEMS]={0},first[ST_SYSTEMS];
    unsigned i,j,from;
    if(target>=ST_SYSTEMS || target==g.current)return ST_SYSTEMS;
    for(i=0;i<ST_SYSTEMS;i++){cost[i]=UINT32_MAX;first[i]=ST_SYSTEMS;}
    cost[g.current]=0u;
    for(j=0;j<ST_SYSTEMS;j++){
        from=ST_SYSTEMS;
        for(i=0;i<ST_SYSTEMS;i++)if(!used[i] && cost[i]!=UINT32_MAX &&
            (from==ST_SYSTEMS || cost[i]<cost[from]))from=i;
        if(from==ST_SYSTEMS)break;
        if(from==target)return first[from];
        used[from]=1u;
        for(i=0;i<ST_SYSTEMS;i++)if(!used[i] && can_warp(from,i,from==g.current?g.fuel:st_game_fuel_tanks(&g))){
            uint32_t step=100u+route_danger(i);
            step+=st_game_fuel_cost(&g)*(st_is_wormhole_route(&g.galaxy,(uint8_t)from,(uint8_t)i)?25u:
                st_travel_distance(&g.galaxy.systems[from],&g.galaxy.systems[i]));
            if(cost[from]+step<cost[i]){
                cost[i]=cost[from]+step;first[i]=(uint8_t)(from==g.current?i:first[from]);
            }
        }
    }
    return ST_SYSTEMS;
}
static uint32_t future_margin(unsigned from,uint32_t available){
    unsigned to,i;
    uint32_t best=0;
    int32_t ask[ST_GOODS];
    STWorldMarket w=g.galaxy.systems[from].market;
    w.status=ST_STATUS_UNEVENTFUL;
    if(!visits[from])w.resource=0u;
    for(i=0;i<ST_GOODS;i++){
        ask[i]=st_standard_price((uint8_t)i,w);
        if(w.tech<st_goods[i].tech_production || (controlled(i) && policy!=PIRATE))ask[i]=0;
#ifdef ST_CHALLENGE_LAB
        if(!st_lab_export_allowed(g.galaxy.systems[from].x,(uint8_t)i))ask[i]=0;
#endif
        if(ask[i]>0)ask[i]=ask[i]*(113-g.trader_skill)/100+1;
    }
    for(to=0;to<ST_SYSTEMS;to++)if(can_warp(from,to,st_game_fuel_tanks(&g))){
        uint32_t cost=route_danger(to)+st_game_fuel_cost(&g)*
            (st_is_wormhole_route(&g.galaxy,(uint8_t)from,(uint8_t)to)?25u:
                st_travel_distance(&g.galaxy.systems[from],&g.galaxy.systems[to]));
        for(i=0;i<ST_GOODS;i++)if(ask[i]>0){
            int32_t bid=forecast_bid(to,i);
            if(bid>ask[i]){
                /* Discount volume because the remote stock is unknown. */
                uint32_t n=min32((st_game_cargo_bays(&g)+1u)/2u,available/(uint32_t)ask[i]);
                uint32_t margin=n*(uint32_t)(bid-ask[i]);
                uint32_t risk=cost+cargo_risk(to,n*(uint32_t)ask[i]);
                if(margin>risk && margin-risk>best)best=margin-risk;
            }
        }
    }
    return min32(best,available/2u+200u);
}
/* Exact departure preflight from visible current state. No RNG calls.
 * Future fuel replacement is an economic expense, not an up-front fee.
 * Interest may capitalize; distinguish legality from prudent reserves. */
static uint32_t departure_fee(unsigned to){
    return st_game_next_service_cost(&g)+
        (st_is_wormhole_route(&g.galaxy,g.current,(uint8_t)to)?25u*st_game_fuel_cost(&g):0u);
}
/* Minimum visible fuel/toll outlay from a port for an onward hop.
 * Ignore future revenue and encounters; this is only a capital floor. */
static uint32_t onward_cost(unsigned world,unsigned fuel){
    unsigned i;
    uint32_t best=UINT32_MAX,unit=st_game_fuel_cost(&g);
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=world){
        uint32_t cost;
        unsigned dist=st_travel_distance(&g.galaxy.systems[world],&g.galaxy.systems[i]);
        if(st_is_wormhole_route(&g.galaxy,(uint8_t)world,(uint8_t)i))cost=25u*unit;
        else if(dist<=st_game_fuel_tanks(&g))cost=dist>fuel?(dist-fuel)*unit:0u;
        else continue;
        if(cost<best)best=cost;
    }
    return best;
}
static int legal_departure(unsigned to){
    return !g.game_over && !g.encounter.active && !g.encounter.arrival_pending &&
        g.debt<=ST_BANK_MAX_DEBT_FOR_TRAVEL &&
        (g.wild.status!=1u || st_campaign_wild_armed(&g)) &&
        can_warp(g.current,to,g.fuel) && g.credits>=departure_fee(to);
}
static const char *port_diagnostic(void){
    unsigned i,reachable=0u;
    if(g.debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return "debt_limit";
    if(g.wild.status==1u && !st_campaign_wild_armed(&g))return "wild_unarmed";
    for(i=0u;i<ST_SYSTEMS;i++){
        if(legal_departure(i))return "legal_route_available";
        reachable+=can_warp(g.current,i,g.fuel);
    }
    return reachable?"fees_or_toll":"fuel_or_range";
}
/* Two bounded cargo plans per candidate: net gain per credit or per bay.
 * Mixed loads spend scarce working capital and cargo space without
 * requiring remote stock, remote exact prices or future game simulation. */
static int64_t mixed_plan(unsigned to,uint32_t funds,uint16_t out[ST_GOODS],unsigned ratio){
    uint32_t room=st_game_market_buy_space(&g),used=0u;
    int64_t total=0,unit[ST_GOODS];
    unsigned i;
    memset(out,0,ST_GOODS*sizeof(*out));
    for(i=0u;i<ST_GOODS;i++){
        uint32_t ask=st_game_port_buy_price(&g,i);
        unit[i]=0;
        if(cfg.specialty==RAIDER && controlled(i))continue;
        if(!ask || !g.galaxy.systems[g.current].stock[i] ||
           (controlled(i) && (policy!=PIRATE || g.credits<8000u)))continue;
        unit[i]=(int64_t)forecast_bid(to,i)-ask-cargo_risk(to,ask);
        /* The specialty bonus ranks plausible trades. It cannot make a
         * loss-making forecast eligible or change the transaction price. */
        if(cfg.specialty==SMUGGLER && controlled(i)){
            if(capital_style() || g.credits<35000u || unit[i]<=0 ||
               st_politics[g.galaxy.systems[to].market.politics].police>2u){unit[i]=0;continue;}
            unit[i]+=200;
        }
        if(controlled(i))unit[i]-=(int64_t)st_politics[g.galaxy.systems[to].market.politics].police*ask/35u;
    }
    while(room && funds){
        unsigned best=ST_GOODS;
        int64_t best_value=0;
        for(i=0u;i<ST_GOODS;i++)if(unit[i]>0 && st_game_port_buy_price(&g,i)<=funds &&
           out[i]<g.galaxy.systems[g.current].stock[i]){
            int64_t value=ratio?unit[i]*65536/st_game_port_buy_price(&g,i):unit[i];
            if(value>best_value){best_value=value;best=i;}
        }
        if(best==ST_GOODS)break;
        {uint32_t n=min32(room,funds/st_game_port_buy_price(&g,best));
         n=min32(n,g.galaxy.systems[g.current].stock[best]-out[best]);
         out[best]+=(uint16_t)n;room-=n;funds-=n*st_game_port_buy_price(&g,best);
         total+=unit[best]*n;used+=n;
        }
    }
    return total+(used?1:0);
}
/* A concentrated cargo loss should not consume all working capital.
 * Retain a graduated fraction of the otherwise tradable cash on routes
 * with substantial public pirate exposure. Do not penalize safe routes
 * or established shielded/solvent traders. This is a policy choice,
 * not a modification of any price, risk roll or game rule. */
static uint32_t risk_trade_funds(uint32_t funds,uint32_t cash,unsigned exposure,unsigned shield){
    uint32_t keep;
    if(exposure<=3000u || shield>=200u || cash>=30000u)return funds;
    if(exposure>10000u)exposure=10000u;
    /* Up to 35% of trade funds; less when protected by an energy shield. */
    keep=(uint32_t)((uint64_t)funds*(exposure-3000u)/20000u);
    if(shield>=100u)keep/=2u;
    /* Taper the reserve as the captain accumulates working capital. */
    if(cash>15000u)keep=(uint32_t)((uint64_t)keep*(30000u-cash)/15000u);
    return funds-keep;
}
/* Pick a provisional trading pair for the Flea once per career. A return
 * trip may be risky, so prefer to carry the valuable load on the leg with
 * no ordinary pirates. Price against a representative 18k trading budget,
 * never an injected balance. Only the local market can authorize a buy. */
typedef struct { unsigned supplier,buyer,good; } TradeLane;
static TradeLane opening_lane;
static TradeLane choose_trade_lane(void){
    const STShipType *flea=&st_shiptypes[0];
    TradeLane best={ST_SYSTEMS,ST_SYSTEMS,ST_GOODS};
    unsigned from,to,i;
    uint32_t best_profit=0;
    for(to=0;to<ST_SYSTEMS;to++){
        if(pirate_exposure(to))continue;
        for(from=0;from<ST_SYSTEMS;from++){
            STWorldMarket w;
            if(!can_warp(from,to,flea->fuel_tanks) || !can_warp(to,from,flea->fuel_tanks))continue;
            w=g.galaxy.systems[from].market;
            w.status=ST_STATUS_UNEVENTFUL;
            if(!visits[from])w.resource=0u;
            for(i=0;i<ST_GOODS;i++){
                int32_t ask,bid;
                uint32_t profit;
                if(controlled(i) || w.tech<st_goods[i].tech_production)continue;
#ifdef ST_CHALLENGE_LAB
                if(!st_lab_export_allowed(g.galaxy.systems[from].x,(uint8_t)i))continue;
#endif
                ask=st_standard_price((uint8_t)i,w);
                if(ask<=0)continue;
                ask=ask*(113-g.trader_skill)/100+1;
                bid=forecast_bid(to,i);
                if(bid<=ask)continue;
                profit=(uint32_t)(bid-ask)*min32(flea->cargo_bays,18000u/(uint32_t)ask);
                if(profit>best_profit){
                    best_profit=profit;
                    best=(TradeLane){from,to,i};
                }
            }
        }
    }
    return best;
}

static unsigned opening_hop(TradeLane lane){
    if(g.ship_type!=0u || lane.supplier>=ST_SYSTEMS || stats.voyages>=140u ||
       g.campaign.moon_bought)return ST_SYSTEMS;
    if(g.current==lane.supplier){
        uint32_t ask=st_game_port_buy_price(&g,lane.good);
        if(ask && g.galaxy.systems[g.current].stock[lane.good] && g.credits>ask &&
           forecast_bid(lane.buyer,lane.good)>(int32_t)ask)return lane.buyer;
    }else if(!visits[lane.supplier] || g.current==lane.buyer ||
             stats.voyages<40u || g.credits>5000u){
        return first_hop(lane.supplier);
    }
    return ST_SYSTEMS;
}

static int resilient_depart(unsigned preferred){
    unsigned to,i,pass,dest=ST_SYSTEMS,items=0u;
    uint16_t cargo[ST_GOODS]={0},plan[ST_GOODS];
    uint32_t selected_holdback=0u;
    int64_t best=INT64_MIN;
    int growing=growth_ready();
    int final_trip=focused_option(FOCUS_FINANCE) && preferred<ST_SYSTEMS &&
        (g.campaign.moon_bought || moon_finance_ready()) && g.credits>=15000u;
    int use_lane=focused_option(FOCUS_TRADE_LANE);
    if(use_lane && preferred>=ST_SYSTEMS)preferred=opening_hop(opening_lane);
    if(preferred<ST_SYSTEMS && !legal_departure(preferred))preferred=ST_SYSTEMS;
    for(to=0u;to<ST_SYSTEMS;to++)if(legal_departure(to) &&
        (preferred>=ST_SYSTEMS || to==preferred)){
        uint32_t fee=departure_fee(to),funds=st_game_spendable(&g);
        uint32_t reserve=fee+g.debt/10u;
        uint32_t travel=route_cost(to);
        uint32_t discretionary=min32(voyage_reserve(),g.credits/4u);
        /* Leave enough for a cheap subsequent hop and actual upcoming
         * services without holding an entire hull-repair fund at low cash. */
        reserve+=discretionary+travel+30u;
        if(capital_style()){
            unsigned remaining=g.fuel;
            uint32_t onward;
            if(!st_is_wormhole_route(&g.galaxy,g.current,(uint8_t)to))
                remaining-=st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[to]);
            onward=onward_cost(to,remaining);
            if(onward==UINT32_MAX)onward=travel;
            reserve=fee+2u*(g.debt/10u+1u)+st_game_next_service_cost(&g)+onward+
                min32(discretionary,150u)+min32(g.credits/10u,500u);
        }
        funds=min32(funds,g.credits>reserve?g.credits-reserve:0u);
        if(final_trip)funds=min32(funds,150u);
        uint32_t before_risk=funds;
        if(focused_option(FOCUS_RISK_BUDGET) && !final_trip)
            funds=risk_trade_funds(funds,g.credits,pirate_exposure(to),shield_capacity());
        int64_t score=(int64_t)draw(7u)-travel-(int64_t)min32(visits[to],12u)*8;
        score-=route_danger(to);
        /* Prefer a few patrols once equipped. Mission routing, liquidity
         * limits and cargo risk still apply. */
        if(((cfg.specialty==HUNTER && stats.bounties<5u) ||
            (cfg.specialty==RAIDER && g.police_score<-5)) && growing && shield_capacity()>=200u &&
           st_enc_total_weapons(g.weapon,-1,-1)>=30u)
            score+=pirate_exposure(to)*1500u/10000u;
        /* Reach a shipyard that can actually offer the early trade-down. */
        if(use_lane && difficulty>=2u && g.ship_type==ST_SHIP_GNAT && g.days<40u &&
           g.galaxy.systems[to].market.tech>=st_shiptypes[0].min_tech)score+=800;
        score+=future_margin(to,g.credits)/(growing?4u:2u);
        if(growing){
            int explore=focused_option(FOCUS_EXPLORE);
            unsigned n=route_samples[g.current][to];
            int32_t realized=route_return[g.current][to];
            unsigned age=route_last_seen[to]?stats.voyages+1u-route_last_seen[to]:999u;
            /* Actual losses should break a bad two-port loop. Limit the
             * correction so one pirate encounter cannot blacklist a route. */
            if(n>=2u){
                /* Give unsampled legs a chance against repeated ones.
                 * A high observed profit can still outweigh this penalty. */
                int32_t adjustment=realized/3-(explore?2200:0);
                if(adjustment>1000)adjustment=1000;
                if(adjustment< -2000)adjustment=-2000;
                score+=adjustment;
            }
            /* Avoid immediate backtracking after weak returns. */
            if(age<3u && (!n || realized<=(explore?2000:0)))
                score-=(explore?2000u:100u)*(3u-age);
        }
        if(cfg.specialty==QUEST_RUNNER && growing && !visits[to] && g.credits>30000u)
            score+=9000;
        if(!visits[to])score+=policy==EXPLORER?60:15;
        for(pass=0u;pass<2u;pass++){
            int64_t value=score+mixed_plan(to,funds,plan,pass);
            if(value>best){best=value;dest=to;selected_holdback=before_risk-funds;memcpy(cargo,plan,sizeof(cargo));}
        }
    }
    if(dest>=ST_SYSTEMS){
        /* Bounded recovery attempt at the current port; never sample
         * a rejected warp by executing on a speculative copy. */
        recover_liquidity();
        if(g.fuel<st_game_fuel_tanks(&g))run(FUEL,0,0,UINT8_MAX);
        for(to=0u;to<ST_SYSTEMS;to++)if(legal_departure(to) && run(WARP,to,0,0)){
            ++stats.unfiltered_departures;return 1;
        }
        return 0;
    }
    if(growth_policy()){
        journey_origin=g.current;journey_ship=g.ship_type;journey_cash=(int64_t)g.credits-g.debt;
    }
    for(i=0u;i<ST_GOODS;i++)if(cargo[i] && run(BUY,i,0,cargo[i]))++items;
    if(items>1u)++stats.mixed_loads;
    if(!items && difficulty && !st_game_hold(&g) && st_game_market_buy_space(&g) &&
       route_exposure(dest) && g.credits>departure_fee(dest)+g.debt/10u+50u){
        /* Cheap ordinary cargo can avoid an empty-hold ransom. */
        unsigned cheap=ST_GOODS;
        for(i=0u;i<ST_GOODS;i++)if(!controlled(i) && st_game_port_buy_price(&g,i) && st_game_port_buy_price(&g,i)<=(capital_style()?150u:50u) &&
           (!capital_style() || g.credits>departure_fee(dest)+g.debt/10u+st_game_port_buy_price(&g,i)+30u) &&
           g.galaxy.systems[g.current].stock[i] && (cheap==ST_GOODS || st_game_port_buy_price(&g,i)<st_game_port_buy_price(&g,cheap)))cheap=i;
        if(cheap<ST_GOODS)run(BUY,cheap,0,1u);
    }
    if(run(WARP,dest,0,0)){
        if(final_trip)++stats.moon_finance_legs;
        if(selected_holdback){++stats.risk_limited_legs;stats.risk_reserved+=selected_holdback;}
        if(growth_policy()){journey_target=(uint8_t)dest;journey_pending=1u;if(growing)++stats.growth_legs;}
        return 1;
    }
    for(to=0u;to<ST_SYSTEMS;to++)if(to!=dest && legal_departure(to) && run(WARP,to,0,0)){
        if(growth_policy()){journey_target=(uint8_t)to;journey_pending=1u;if(growing)++stats.growth_legs;}
        ++stats.unfiltered_departures;return 1;
    }
    return 0;
}
static int port(void){
    unsigned i,to,good=ST_GOODS,dest=ST_SYSTEMS,preferred,event;
    uint32_t qty=0,available,reserve;
    int64_t best=INT64_MIN;
    if(cfg.competitive && g.campaign.artifact)stats.artifact_checked[g.current]=1u;
    if(cfg.coverage && stats.voyages%23u==0u){
        /* Mirror the UI's explicit preference edits; no gameplay state
         * manipulation. Mix all fee/arrival service combinations and
         * ordinary/zero/excessive cargo reserves in real careers. */
        static const uint8_t reserves[]={0u,1u,4u,8u,ST_LEAVE_EMPTY_MAX,0u,0u,2u};
        unsigned k=(unsigned)((seed+stats.voyages/23u+policy+difficulty)%8u);
        uint16_t p=(uint16_t)(g.preferences&~(ST_PREF_RESERVE|ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR));
        if(k&1u)p|=ST_PREF_RESERVE;
        if(k&2u)p|=ST_PREF_AUTO_FUEL;
        if(k&4u)p|=ST_PREF_AUTO_REPAIR;
        run(PREF,reserves[k],p,0);
    }
    if(!visits[g.current])++stats.worlds;
    if(visits[g.current]!=UINT16_MAX)++visits[g.current];
    if(news_policy())price_seen_at[g.current]=stats.voyages+1u;
    for(i=0;i<ST_GOODS;i++){
        remembered[g.current][i]=g.sell_price[i];
        if(g.cargo[i] && g.sell_price[i])run(SELL,i,0,UINT16_MAX);
    }
    {int32_t worth=st_career_worth(&g);if(worth>stats.peak_port_worth)stats.peak_port_worth=worth;}
    if(cfg.diagnose || cfg.adaptive)observe_trade_port();
    if(focused_option(FOCUS_FINANCE) && st_campaign_event(&g)==ST_EVENT_MOON_SALE)
        known_moon_seller[g.current]=1u;
    maintain();
    if(focused_option(FOCUS_TRADE_LANE) && !stats.voyages)opening_lane=choose_trade_lane();
    if(informed_policy() || focused_option(FOCUS_FINANCE)){
        if(st_campaign_event(&g)==ST_EVENT_MOON_SALE){
            ++stats.moon_offer_visits;
            finance_moon();
            if(g.credits<ST_EVENT_MOON_PRICE+5000u)++stats.moon_offer_blocked;
        }
    }
    for(i=0;i<4;i++){
        event=st_campaign_event(&g);
        if(!event)break;
        require(event<EVENTS,"unknown campaign event");
        ++stats.offers[event];
        if(cfg.specialty==QUEST_RUNNER)stats.offer_at[event]=g.current+1u;
        if(!wants_event(event))break;
        /* Clear ordinary gear only when a pending special reward needs a slot. */
        if(event==ST_EVENT_LIGHTNING_SHIELD && st_shiptypes[g.ship_type].shield_slots){
            unsigned n=st_shiptypes[g.ship_type].shield_slots;
            if(g.shield[n-1u]>=0 && g.shield[0]>=0 && g.shield[0]<2)
                run(SELL_EQUIP,ST_EQUIP_SHIELD,0,0);
        }
        if(event==ST_EVENT_MORGAN_LASER && st_shiptypes[g.ship_type].weapon_slots){
            unsigned n=st_shiptypes[g.ship_type].weapon_slots;
            if(g.weapon[n-1u]>=0 && g.weapon[0]>=0 && g.weapon[0]<3 && g.wild.status!=1u)
                run(SELL_EQUIP,ST_EQUIP_WEAPON,0,0);
        }
        if(event==ST_EVENT_COMPACTOR && st_shiptypes[g.ship_type].gadget_slots){
            unsigned n=st_shiptypes[g.ship_type].gadget_slots;
            if(g.gadget[n-1u]>=0 && g.gadget[0]>=0 && g.gadget[0]<(int)ST_GADGET_FUEL_COMPACTOR)
                run(SELL_EQUIP,ST_EQUIP_GADGET,0,0);
        }
        if(event==ST_EVENT_JAREK_PICKUP && st_mercenary_count(&g) &&
            st_crew_occupied_berths(&g)>=st_crew_capacity(g.ship_type))run(DISMISS,0,0,0);
        if(event==ST_EVENT_MOON_CLAIM)return run(FINISH,ST_CAREER_CHARTERED,0,0);
        if(!run(QUEST,event,0,0))break;
        stats.offer_at[event]=0u;
        if(event==ST_EVENT_ARTIFACT_PICKUP)++stats.artifact_contracts;
    }
    if(!g.news_paid && g.credits>(capital_style()?2500u:500u) &&
       ((news_policy() && g.credits>=8000u) || policy==EXPLORER || g.credits>=400000u || draw(8u)==0u) && run(NEWS,0,0,0)){
        STNewsStory story;
        memcpy(&before,&g,sizeof(g));
        for(i=0;i<64u && st_news_story(&g,(uint8_t)i,&story);i++){
            ++stats.headlines;
            if(story.kind==ST_NEWS_MOON && story.world<ST_SYSTEMS)moon_hint=story.world;
            remember_headline(&story);
        }
        require(!memcmp(&before,&g,sizeof(g)),"reading newspaper mutated state");
    }
    if(g.game_over)return 1;
    preferred=target_world();
    if(preferred<ST_SYSTEMS && preferred!=g.current && g.experiment_status==ST_EX_READY &&
       (cfg.specialty!=QUEST_RUNNER || g.campaign.artifact || g.campaign.moon_bought || g.campaign_extra.invasion==1u))
        if(run(JUMP,preferred,0,0))return 1;
    if(cfg.specialty==QUEST_RUNNER && (st_experiment_open(&g) ||
       (g.campaign_extra.invasion && g.campaign_extra.invasion<ST_INVASION_FAILED)))
        preferred=first_hop(preferred);
    else preferred=cfg.competitive?safe_first_hop(preferred):first_hop(preferred);
    if(cfg.resilient)return resilient_depart(preferred);
    reserve=cfg.competitive?voyage_reserve():180u+2u*st_game_next_service_cost(&g)+g.debt/10u;
    available=st_game_spendable(&g);
    for(to=0;to<ST_SYSTEMS;to++)if(can_warp(g.current,to,g.fuel) &&
        (preferred>=ST_SYSTEMS || to==preferred)){
        uint32_t travel_cost=route_cost(to);
        int64_t score=(int64_t)draw(7u)-travel_cost-(int64_t)(cfg.competitive?min32(visits[to],12u):visits[to])*6;
        if(!visits[to])score+=policy==EXPLORER?60:15;
        /* Avoid poorly armed early careers burning all their working capital
         * on repairs. The local government danger profile is visible. */
        if(cfg.competitive){
            score-=route_danger(to);
            score+=future_margin(to,available)/2u;
        }else if(g.credits<10000u)
            score-=(int64_t)st_politics[g.galaxy.systems[to].market.politics].pirates*(10u+10u*difficulty);
        if(available<travel_cost+st_game_next_service_cost(&g))continue;
        if(score>best){best=score;dest=to;good=ST_GOODS;qty=0;}
        if(available<=reserve+travel_cost)continue;
        for(i=0;i<ST_GOODS;i++){
            uint32_t n,ask=st_game_port_buy_price(&g,i);
            int32_t bid;
            STWorldMarket estimate=g.galaxy.systems[to].market;
            if(!ask || (controlled(i) && policy!=PIRATE))continue;
            /* Visible system descriptors and remembered visited bids only.
             * No future quote roll, remote stock or copied engine execution. */
            estimate.status=ST_STATUS_UNEVENTFUL;
            if(cfg.competitive)bid=forecast_bid(to,i);
            else{
                bid=st_sell_price(st_standard_price((uint8_t)i,estimate),g.police_score< -5);
                if(visits[to] && bid>0)bid=(bid+remembered[to][i])/2;
            }
            if(bid<=(int32_t)ask)continue;
            n=min32(g.galaxy.systems[g.current].stock[i],st_game_market_buy_space(&g));
            n=min32(n,(available-reserve-travel_cost)/ask);
            if(n){
                int64_t trade_score=score+(int64_t)n*(bid-(int32_t)ask);
                if(cfg.competitive){
                    trade_score-=cargo_risk(to,n*ask);
                    /* Smuggling only when its incremental reward justifies
                     * a patrol risk, and not while penniless. */
                    if(controlled(i)){
                        if(g.credits<8000u)continue;
                        trade_score-=(int64_t)st_politics[g.galaxy.systems[to].market.politics].police*n*ask/35u;
                    }
                }
                if(trade_score>best){best=trade_score;dest=to;good=i;qty=n;}
            }
        }
    }
    if(dest>=ST_SYSTEMS)return 0;
    /* A single cheap legal unit is useful insurance against the original
     * empty-hold ransom. Pay for it normally and never discard it for free. */
    if(cfg.competitive && difficulty && good==ST_GOODS && !st_game_hold(&g) &&
        st_game_market_buy_space(&g) && st_politics[g.galaxy.systems[dest].market.politics].pirates &&
        available>route_cost(dest)+reserve+50u){
        unsigned cheap=ST_GOODS;
        for(i=0;i<ST_GOODS;i++)if(!controlled(i) && st_game_port_buy_price(&g,i) && st_game_port_buy_price(&g,i)<=50u &&
            g.galaxy.systems[g.current].stock[i] && (cheap==ST_GOODS || st_game_port_buy_price(&g,i)<st_game_port_buy_price(&g,cheap)))cheap=i;
        if(cheap<ST_GOODS){good=cheap;qty=1u;}
    }
    if(good<ST_GOODS)run(BUY,good,0,qty);
    if(run(WARP,dest,0,0))return 1;
    /* Failed economic preflight is not necessarily a defect. Try remaining
     * accessible worlds once, without cycling through rejected commands. */
    for(to=0;to<ST_SYSTEMS;to++)if(to!=dest && can_warp(g.current,to,g.fuel))
        if(run(WARP,to,0,0))return 1;
    return 0;
}
/* Marginal escape odds against a catalog-based estimate of the enemy
 * pilot, rather than consulting the hidden opponent skill. */
static unsigned estimated_escape(unsigned pilot,unsigned enemy_pilot){
    unsigned a,b,wins=0;
    for(a=0;a<7u;a++)for(b=0;b<enemy_pilot;b++)
        wins+=st_enc_player_escapes((uint8_t)difficulty,(uint8_t)pilot,(uint8_t)enemy_pilot,(uint16_t)a,(uint16_t)b);
    return 100u*wins/(7u*enemy_pilot);
}
/* Exact hit-test probability for estimated skills; unlike a worst-case
 * two-volley rule it distinguishes a dangerous hit from certain death. */
static unsigned estimated_hit(unsigned fighter,unsigned size,unsigned pilot,unsigned fleeing){
    unsigned a,b,hits=0,range=fighter+size,defense=5u+pilot/2u;
    if(!range)return 0;
    for(a=0;a<range;a++)for(b=0;b<defense;b++)hits+=a>=(fleeing?2u:1u)*b;
    return 1000u*hits/(range*defense);
}
static int contact(void){
    uint8_t options[4],selected=0;
    unsigned i,j,n=st_game_encounter_options(&g,options,&selected);
    int ratings[4],dangerous=0,cheap_yield=0;
    const STEncounterSession *s=&g.encounter.session;
    unsigned kind=g.encounter.kind;
    int combat=(policy==PIRATE && (kind==ST_ENC_TRADER || kind==ST_ENC_PIRATE)) ||
        (policy==NAVY && kind>=ST_ENC_PIRATE && (kind==ST_ENC_PIRATE || (kind>=ST_ENC_MANTIS && kind<=ST_ENC_SCARAB)));
    if(kind==ST_ENC_SCARAB)stats.seen_scarab=g.current+1u;
    if(kind==ST_ENC_MONSTER && !s->rounds)++stats.monster_visits;
    if(cfg.specialty==SMUGGLER)combat=kind==ST_ENC_PIRATE && s->hostile;
    /* A raider needs free bays to take cargo. Stop pursuing traders once
     * the hold target has been met or the captain needs to repair a record. */
    if(cfg.specialty==RAIDER && kind==ST_ENC_TRADER)
        combat=growth_ready() && g.police_score>=-6 && g.credits>35000u &&
            stats.trader_loot<12u && st_game_hold(&g)<st_game_cargo_bays(&g) && !g.campaign.moon_bought;
    if(policy==EXPLORER && kind>=ST_ENC_MONSTER && kind<=ST_ENC_SCARAB)combat=1;
    if(!cfg.competitive){
        uint32_t ours=kind==ST_ENC_SCARAB?scarab_power():st_enc_total_weapons(g.weapon,-1,-1);
        uint32_t theirs=st_enc_total_weapons(s->opponent.ship.weapon,-1,-1);
        uint32_t enemy=s->opponent.ship.hull,ours_hp=durability(&g);
        for(i=0;i<ST_SLOTS;i++)enemy+=s->opponent.ship.shield_strength[i];
        combat=combat && ours && (g.hull>st_game_hull_max(&g)/3u || ours_hp>g.hull+100u) &&
            (s->opponent_fleeing || (g.credits>1500u || !theirs)) &&
            (ours_hp*ours>=enemy*theirs || (kind>=ST_ENC_MONSTER && kind<=ST_ENC_SCARAB &&
                ready_for(kind) && ours_hp*ours*2u>=enemy*theirs));
        /* Do not chase retreating opponents indefinitely or spend the last
         * repair budget on a fight that is no longer necessary. */
        if(s->opponent_fleeing && s->rounds>=12u)combat=0;
    }else{
        const STShipType *enemy=&st_shiptypes[s->opponent.ship.ship_type];
        unsigned pilot=st_game_effective_skill(&g,ST_SKILL_PILOT);
        unsigned assumed_pilot=5u+enemy->crew_quarters+(difficulty>=3u?1u:0u);
        unsigned escape=estimated_escape(pilot,assumed_pilot);
        unsigned hit=estimated_hit(assumed_pilot,st_shiptypes[g.ship_type].size,pilot,1u);
        unsigned fighter=st_game_effective_skill(&g,ST_SKILL_FIGHTER);
        unsigned our_hit=estimated_hit(fighter,enemy->size,assumed_pilot,s->opponent_fleeing);
        uint32_t ours=kind==ST_ENC_SCARAB?scarab_power():st_enc_total_weapons(g.weapon,-1,-1);
        uint32_t max_damage=enemy->weapon_slots*35u*132u/100u;
        uint32_t hp=durability(&g),enemy_hp=s->opponent.ship.hull+enemy->shield_slots*(difficulty==4u?150u:65u);
        uint32_t incoming=enemy->weapon_slots*(difficulty==4u?30u:23u)*115u/100u;
        uint32_t lethal=0,threshold=80u;
        if(st_reactor_active(&g)){max_damage=max_damage*3u;incoming=incoming*3u;}
        if(max_damage>hp && hp && difficulty)
            lethal=hit*(max_damage-hp)/max_damage;
        /* Flee while another volley is survivable. The previous policy
         * surrendered against nearly every opponent and went bankrupt.
         * Only prioritize surrender on meaningful next-shot death risk,
         * or when low hull and very poor escape odds make further flight bad. */
        if(st_game_hold(&g)){
            uint32_t cargo_value=0;
            for(i=0;i<ST_GOODS;i++)cargo_value+=g.cost_basis[i];
            if(cargo_value<100u)threshold=25u;
        }
        dangerous=difficulty!=0u && max_damage && (lethal>=threshold ||
            (hp<=max_damage && g.hull<=st_game_hull_max(&g)/4u && escape<45u));
        if((policy==MERCHANT || cfg.specialty==QUEST_RUNNER) && s->hostile && kind==ST_ENC_PIRATE)combat=1;
        /* Patrols can take an even estimated matchup against a pirate.
         * Preserve the lethal-hit, low hull and pursuit limits. */
        combat=combat && ours && !dangerous &&
            (s->opponent_fleeing || !incoming ||
             (uint64_t)hp*ours*our_hit >= (uint64_t)enemy_hp*incoming*
                 estimated_hit(assumed_pilot,st_shiptypes[g.ship_type].size,pilot,0u)*(patrol() && (kind==ST_ENC_PIRATE || kind==ST_ENC_TRADER)?1u:2u));
        if(cfg.specialty==QUEST_RUNNER && kind==ST_ENC_MONSTER)
            combat=ours>=60u && hp>max_damage && !dangerous;
        if(kind==ST_ENC_TRADER && !s->hostile && g.credits<15000u)combat=0;
        if(s->opponent_fleeing && (policy==MERCHANT || cfg.specialty==SMUGGLER || s->rounds>=8u))combat=0;
        if(g.hull<st_game_hull_max(&g)/2u && hp<g.hull+100u)combat=0;
        if(capital_style() && kind==ST_ENC_PIRATE && s->hostile && !s->opponent_fleeing && !combat && st_game_hold(&g)){
            uint32_t cargo=0u,repair,expected_damage;
            for(i=0u;i<ST_GOODS;i++)cargo+=g.cost_basis[i];
            /* Treat giving up a small load as the price of preserving the
             * ship and avoiding another volley. For valuable cargo still
             * prefer escape unless combat is genuinely dangerous. */
            expected_damage=(uint32_t)hit*incoming/2000u;
            repair=expected_damage*100u/(escape?escape:1u);
            repair=repair*ST_BOT_REPAIR_PRICE(st_shiptypes[g.ship_type].repair_cost);
            if(g.ship_type==0u || g.hull<st_game_hull_max(&g)/2u)repair+=80u;
            cheap_yield=cargo<=min32(200u,repair+35u);
        }
    }
    require(n>0u && n<=4u,"empty/oversize encounter menu");
    for(i=0;i<n;i++){
        require(options[i]<ACTIONS,"unknown offered encounter action");
        ratings[i]=0;
        switch(options[i]){
        case ST_ENC_ACTION_IGNORE:ratings[i]=40;break;
        case ST_ENC_ACTION_FLEE:ratings[i]=60;break;
        case ST_ENC_ACTION_ATTACK:ratings[i]=combat?95:5;break;
        case ST_ENC_ACTION_INSPECT:ratings[i]=policy==PIRATE && (g.cargo[ST_GOOD_BLASTERS] || g.cargo[ST_GOOD_CRYSTALS])?25:90;break;
        case ST_ENC_ACTION_BRIBE:ratings[i]=policy==PIRATE && st_game_encounter_bribe(&g)<g.credits/3u?93:15;break;
        case ST_ENC_ACTION_SURRENDER:case ST_ENC_ACTION_YIELD:ratings[i]=g.hull<st_game_hull_max(&g)/3u?85:25;break;
        case ST_ENC_ACTION_BOARD:ratings[i]=policy==PIRATE?100:70;break;
        case ST_ENC_ACTION_SALVAGE:case ST_ENC_ACTION_PLUNDER:ratings[i]=st_game_hold(&g)<st_game_cargo_bays(&g)?100:0;break;
        case ST_ENC_ACTION_BUY:case ST_ENC_ACTION_SELL:ratings[i]=55;break;
        case ST_ENC_ACTION_MEET:case ST_ENC_ACTION_DRINK:case ST_ENC_ACTION_LOOT:ratings[i]=policy==EXPLORER?99:45;break;
        case ST_ENC_ACTION_GIVE_ARTIFACT:ratings[i]=cfg.coverage && policy==EXPLORER && seed%4u==1u?110:20;break;
        case ST_ENC_ACTION_JETTISON:ratings[i]=policy==PIRATE && st_game_hold(&g)==st_game_cargo_bays(&g)?75:0;break;
        default:ratings[i]=20;break;
        }
        if(cfg.competitive){
            switch(options[i]){
            case ST_ENC_ACTION_IGNORE:ratings[i]=80;break;
            case ST_ENC_ACTION_FLEE:ratings[i]=70;break;
            case ST_ENC_ACTION_ATTACK:ratings[i]=combat?95:5;break;
            case ST_ENC_ACTION_INSPECT:ratings[i]=g.cargo[ST_GOOD_BLASTERS] || g.cargo[ST_GOOD_CRYSTALS]?30:105;break;
            case ST_ENC_ACTION_BRIBE:ratings[i]=st_game_encounter_bribe(&g)<g.credits/4u &&
                ((s->hostile && dangerous) || g.cargo[ST_GOOD_BLASTERS] || g.cargo[ST_GOOD_CRYSTALS])?110:10;break;
            case ST_ENC_ACTION_SURRENDER:case ST_ENC_ACTION_YIELD:
                ratings[i]=(dangerous || (options[i]==ST_ENC_ACTION_SURRENDER && cheap_yield)) && !combat?105:25;break;
            case ST_ENC_ACTION_GIVE_ARTIFACT:ratings[i]=dangerous?115:20;break;
            case ST_ENC_ACTION_BOARD:ratings[i]=110;break;
            case ST_ENC_ACTION_BUY:case ST_ENC_ACTION_SELL:ratings[i]=85;break;
            case ST_ENC_ACTION_DRINK:ratings[i]=kind==ST_ENC_BOTTLE_GOOD?110:10;break;
            default:break;
            }
        }
    }
    for(j=0;j<n;j++){
        unsigned best=0,act;
        for(i=1;i<n;i++)if(ratings[i]>ratings[best])best=i;
        act=options[best];ratings[best]=-1000;
        if(act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL){
            for(i=0;i<ST_GOODS;i++){
                uint32_t quote=st_game_encounter_quote(&g,(uint8_t)act,(uint8_t)i);
                if(!quote || (controlled(i) && policy!=PIRATE))continue;
                if(cfg.competitive){
                    int32_t bid=forecast_bid(g.current,i);
                    /* Avoid refilling an exposed hold mid-voyage. */
                    if(act==ST_ENC_ACTION_BUY && focused_option(FOCUS_TRADE_LANE) &&
                       capital_style() && !g.encounter.raided && pirate_exposure(g.current))continue;
                    if(act==ST_ENC_ACTION_BUY && (g.credits<quote+voyage_reserve() ||
                        bid<=(int32_t)quote || controlled(i)))continue;
                    if(act==ST_ENC_ACTION_SELL && bid>(int32_t)quote)continue;
                    if(capital_style() && act==ST_ENC_ACTION_SELL && !g.encounter.raided &&
                       g.cargo[i]==st_game_hold(&g) && pirate_exposure(g.current)>2000u &&
                       (uint32_t)g.cargo[i]*quote<500u)continue;
                }else{
                    if(act==ST_ENC_ACTION_BUY && (quote+100u>g.credits || quote>=g.buy_price[i] ||
                        st_game_hold(&g)>=st_game_cargo_bays(&g)))continue;
                    if(act==ST_ENC_ACTION_SELL && quote<g.sell_price[i])continue;
                }
                {uint16_t n=st_game_encounter_trade_limit(&g,(uint8_t)act,(uint8_t)i);
                 uint32_t reserve=cfg.competitive?voyage_reserve():100u;
                 if(act==ST_ENC_ACTION_BUY && n>(g.credits-reserve)/quote)n=(uint16_t)((g.credits-reserve)/quote);
                 if(n && run(ORBIT,act,i,n))return 1;
                }
            }
        }else if(act==ST_ENC_ACTION_PLUNDER){
            if(cfg.specialty==RAIDER){
                unsigned pick=ST_GOODS;
                int32_t best_bid=0;
                for(i=0;i<ST_GOODS;i++)if(st_game_encounter_plunder_limit(&g,(uint8_t)i)){
                    int32_t bid=forecast_bid(g.current,i);
                    if(bid>best_bid){pick=i;best_bid=bid;}
                }
                if(pick<ST_GOODS && run(PLUNDER,pick,0,UINT16_MAX))return 1;
                continue;
            }
            for(i=0;i<ST_GOODS;i++)if(st_game_encounter_plunder_limit(&g,(uint8_t)i))
                if(run(PLUNDER,i,0,UINT16_MAX))return 1;
        }else if(act==ST_ENC_ACTION_JETTISON){
            for(i=0;i<ST_GOODS;i++)if(g.cargo[i])if(run(JETTISON,i,0,1))return 1;
        }else if(act==ST_ENC_ACTION_SALVAGE && st_game_hold(&g)>=st_game_cargo_bays(&g)){
            continue;
        }else if(run(ACT,act,0,0)){
            if(cheap_yield && act==ST_ENC_ACTION_SURRENDER)++stats.cheap_surrenders;
            return 1;
        }
    }
    return 0;
}
static void array(const char *label,const unsigned *values,unsigned count){
    unsigned i;
    printf(",\"%s\":[",label);
    for(i=0;i<count;i++)printf("%s%u",i?",":"",values[i]);
    putchar(']');
}
static unsigned policy_revision(void){
    if(cfg.specialty)return 7u+cfg.specialty;
    if(cfg.focused)return 7u;
    if(cfg.informed)return 6u;
    if(cfg.adaptive)return 5u;
    if(cfg.capital)return 4u;
    if(cfg.resilient)return 3u;
    return cfg.competitive?2u:0u;
}
static void play(void){
    unsigned orbit_steps=0,was_orbit,base_completed,base_moons,ended;
    const char *reason="budget";
    uint8_t *bank=ram+policy*ST_SAVE_RAM_BANK_BYTES;
    STProfileProgress progress;
    const uint8_t *initial=starting_skills();
    memset(&stats,0,sizeof(stats));memset(visits,0,sizeof(visits));memset(remembered,0,sizeof(remembered));moon_hint=ST_SYSTEMS;hire_day=0;deliberate_departure=0;
    reset_trade_memory();
    memset(reported_at,0,sizeof(reported_at));memset(reported_status,0,sizeof(reported_status));
    memset(price_seen_at,0,sizeof(price_seen_at));
    memset(known_moon_seller,0,sizeof(known_moon_seller));
    last=(Command){WARP,0,0,0};
    policy_rng=seed^UINT32_C(0x9e3779b9)^(policy*UINT32_C(0x85ebca6b))^(difficulty*UINT32_C(0xc2b2ae35));
    if(!policy_rng)policy_rng=1;
#ifdef ST_CHALLENGE_LAB
    st_lab_begin(seed);
#endif
    require(st_game_new_commander(&g,seed,(uint8_t)difficulty,initial[0],initial[1],initial[2],initial[3]),"new commander failed");
    require(g.credits==1000u,"not a genuine fresh career");
#ifdef ST_ACHIEVEMENT_LAB
 #ifdef ST_ACHIEVEMENT_SAVE_LAB
    (void)st_save_load_achievements(&achievement[policy],bank);
 #endif
    st_ach_begin(&achievement[policy]);destroyed_opponents=0u;
 #ifdef ST_CHALLENGE_LAB
    require(st_ach_mode(&achievement[policy],st_lab_mode(),st_lab_scenario(),(uint8_t)difficulty),"bad achievement challenge metadata");
 #endif
    require(st_ach_capture_start(&achievement[policy],&g,(uint8_t)initial_budget()),"bad achievement start budget");
#endif
    if(!st_save_load_scores_slots(&scores,bank))st_scores_clear(&scores);
    (void)st_save_load_progress_slots(&progress,bank);base_completed=progress.completed;base_moons=progress.moon_victories;
    memcpy(&twin,&g,sizeof(twin));twin_scores=scores;
    invariants();checkpoint();
    while(!g.game_over && stats.attempted<cfg.max_commands){
        if(!g.encounter.active && (stats.voyages>=cfg.max_voyages || g.days>=cfg.max_days)){
            reason=stats.voyages>=cfg.max_voyages?"voyage_budget":"day_budget";break;
        }
        was_orbit=g.encounter.active;
        if(was_orbit){
            if(++orbit_steps>1000u){reason="contact_budget";break;}
            if(!contact()){reason=stats.attempted>=cfg.max_commands?"budget":"contact_stalled";break;}
        }else{
            orbit_steps=0;
            if(!port()){reason=stats.attempted>=cfg.max_commands?"budget":"port_stalled";break;}
        }
    }
    if(g.game_over==ST_CAREER_PENDING_DEFEAT)
        require(run(FINISH,ST_CAREER_DEFEAT,0,0),"pending defeat not finalized");
    if(!g.game_over && !g.encounter.active && cfg.retire)
        require(run(FINISH,ST_CAREER_RETIRED,0,0),"voluntary retirement failed");
    {int32_t worth=st_career_worth(&g);if(worth>stats.peak_port_worth)stats.peak_port_worth=worth;}
    ended=g.game_over>=ST_CAREER_RETIRED;
    if(g.game_over==ST_CAREER_CHARTERED)reason="moon";
    if(g.game_over==ST_CAREER_DEFEAT)reason="defeat";
    checkpoint();
    require(st_save_load_progress_slots(&progress,bank),"missing career progress");
    require(progress.completed==min32(UINT16_MAX,base_completed+ended),"career completion counted incorrectly");
    require(progress.moon_victories==min32(UINT16_MAX,base_moons+(g.game_over==ST_CAREER_CHARTERED)),
        "moon victory count did not match real ending");
    if(ended){
        require(!run(FINISH,g.game_over,0,0),"completed career finalized twice");
        checkpoint();
        require(st_save_load_progress_slots(&progress,bank) &&
            progress.completed==min32(UINT16_MAX,base_completed+1u),"duplicate completion on resave");
    }
    printf("{\"seed\":%" PRIu32 ",\"policy\":\"%s\",\"difficulty\":%u,\"skills\":[%u,%u,%u,%u],"
        "\"stop\":\"%s\",\"ending\":%u,\"commands\":%u,\"accepted\":%u,\"rejected\":%u,"
        "\"voyages\":%u,\"days\":%u,\"worlds\":%u,\"contacts\":%u,\"saves\":%u,\"rollbacks\":%u,"
        "\"torn_writes\":%u,\"headlines\":%u,\"cash\":%" PRIu32 ",\"debt\":%" PRIu32 ",\"worth\":%" PRId32
        ",\"ship\":%u,\"record\":%d,\"reputation\":%u,\"kills\":%" PRIu32,
        seed,names[policy],difficulty,initial[0],initial[1],initial[2],initial[3],
        reason,g.game_over,stats.attempted,stats.accepted,stats.rejected,stats.voyages,g.days,stats.worlds,
        stats.contacts,stats.saves,stats.rollbacks,stats.torn_writes,stats.headlines,g.credits,g.debt,st_career_worth(&g),
        g.ship_type,g.police_score,g.reputation,g.kills);
    printf(",\"competitive_mode\":%u,\"policy_revision\":%u,\"flea_start\":%u,\"peak_port_worth\":%" PRId32 ",\"defeat_kind\":%u",
        cfg.competitive,policy_revision(),cfg.flea_start,stats.peak_port_worth,stats.defeat_kind);
    if(cfg.diagnose || cfg.specialty>HUNTER)
        printf(",\"trader_boards\":%u,\"trader_loot\":%u,\"controlled_sales\":%u,\"controlled_units\":%u,"
               "\"controlled_margin\":%" PRId64 ",\"completed_jobs\":%u,\"missed_deadlines\":%u",stats.trader_boards,stats.trader_loot,
               stats.controlled_sales,stats.controlled_units,stats.controlled_margin,stats.completed_jobs,stats.missed_deadlines);
    if(cfg.diagnose || cfg.specialty)
        printf(",\"bounties\":%u,\"bounty_credits\":%" PRIu64,stats.bounties,stats.bounty_credits);
    if(cfg.diagnose || cfg.resilient)printf(",\"port_detail\":\"%s\",\"recovery_sales\":%u,\"recovery_ships\":%u,\"recovery_loans\":%u,\"mixed_loads\":%u,\"unfiltered_departures\":%u",
        !strcmp(reason,"port_stalled")?port_diagnostic():"not_stalled",stats.recovery_sales,stats.recovery_ships,stats.recovery_loans,stats.mixed_loads,stats.unfiltered_departures);
    if(cfg.diagnose || cfg.adaptive){
        printf(",\"growth_upgrades\":%u,\"growth_legs\":%u,\"observed_legs\":%u",stats.growth_upgrades,stats.growth_legs,stats.observed_legs);
        array("cash_milestone_voyages_plus_one",stats.cash_milestone,5u);
        printf(",\"market_news\":%u,\"moon_trade_downs\":%u,\"artifact_contracts\":%u",
            stats.market_news,stats.moon_trade_downs,stats.artifact_contracts);
        printf(",\"focus_mask\":%u,\"moon_offer_visits\":%u,\"moon_offer_blocked\":%u,\"moon_finance_legs\":%u",
            cfg.focused,stats.moon_offer_visits,stats.moon_offer_blocked,stats.moon_finance_legs);
        printf(",\"risk_limited_legs\":%u,\"risk_reserved\":%" PRIu64,stats.risk_limited_legs,stats.risk_reserved);
    }
    if(cfg.diagnose || cfg.capital){
        uint32_t mincost=onward_cost(g.current,g.fuel),refund=0u,all_refunds=0u;
        unsigned cat,i;
        int32_t delta,cheapest=0;
        for(cat=0u;cat<3u;cat++)for(i=0u;i<ST_SLOTS;i++)
            if(st_game_equipment_sell_quote(&g,(uint8_t)cat,(uint8_t)i,&refund)==ST_TRADE_OK)all_refunds+=refund;
        if(!st_game_hold(&g) && !st_reactor_active(&g) && g.wild.status!=1u)
            for(i=0u;i<ST_BUYABLE_SHIPS;i++)
                if(st_crew_occupied_berths(&g)<=st_crew_capacity((uint8_t)i) && st_game_ship_gear_fits(&g,(uint8_t)i)){
                    delta=st_game_ship_delta(&g,(uint8_t)i);if(delta<cheapest)cheapest=delta;
                }
        printf(",\"min_onward_cost\":%" PRIu32 ",\"available_loan\":%" PRIu32 ",\"equipment_refund_sum\":%" PRIu32
            ",\"largest_ship_credit\":%" PRIu32 ",\"planned_flea\":%u,\"cheap_surrenders\":%u,"
            "\"fuel_spend\":%" PRIu64 ",\"repair_spend\":%" PRIu64 ",\"ransom_quotes\":%" PRIu64 ",\"surrender_basis\":%" PRIu64,
            mincost,st_game_available_loan(&g),all_refunds,(uint32_t)(-cheapest),
            stats.planned_flea,stats.cheap_surrenders,stats.fuel_spend,stats.repair_spend,stats.ransom_quotes,stats.surrender_basis);
    }
    printf(",\"challenge_profile\":\"%s\",\"skill_budget\":%u,\"flea_start_applied\":%u",
        challenge_name(),initial_budget(),stats.flea_start_applied);
#ifdef ST_CHALLENGE_LAB
    if(st_lab_mode()!=ST_LAB_CLASSIC)printf(",\"challenge_mask\":%u,\"challenge_mode\":%u",st_lab_mode()==ST_LAB_DIAGNOSTIC?st_lab_mask():st_lab_scenario(),st_lab_mode());
#endif
    printf(",\"hull\":%u,\"fuel\":%u,\"surrenders\":%u,\"ransoms\":%u,\"rescues\":%u",
        g.hull,g.fuel,stats.outcomes[ST_ENC_OUTCOME_SURRENDERED],
        stats.outcomes[ST_ENC_OUTCOME_BLACKMAIL],stats.outcomes[ST_ENC_OUTCOME_RESCUED]);
    printf(",\"coverage_mode\":%u,\"stock_checks\":%u,\"overflow_saves\":%u,\"peak_stock\":%u,"
        "\"peak_countdown_worlds\":%u,\"peak_overflow_worlds\":%u",cfg.coverage,stats.stock_checks,
        stats.overflow_saves,stats.peak_stock,stats.peak_countdown_worlds,stats.peak_overflow_worlds);
    array("operations",stats.ops,COMMANDS);array("refusals",stats.refused,COMMANDS);
    array("encounters",stats.kinds,KINDS);array("actions",stats.actions,ACTIONS);
    array("outcomes",stats.outcomes,OUTCOMES);array("offers",stats.offers,EVENTS);array("quests",stats.quests,EVENTS);
#ifdef ST_ACHIEVEMENT_LAB
    {unsigned i;
     STAchievementStory story;
     STAchievementState *as=&achievement[policy];
     printf(",\"achievement_destroyed_opponents\":%u,\"achievement_career\":[",destroyed_opponents);
     for(i=0;i<ST_ACH_MASK_BYTES;i++)printf("%s%u",i?",":"",(unsigned)as->career[i]);
     printf("],\"achievement_profile\":[");
     for(i=0;i<ST_ACH_MASK_BYTES;i++)printf("%s%u",i?",":"",(unsigned)as->profile[i]);
     printf("],\"achievement_new\":[");
     for(i=0;i<ST_ACH_MASK_BYTES;i++)printf("%s%u",i?",":"",(unsigned)as->new_this_career[i]);
     printf("],\"achievement_story\":[");
     st_ach_story(as,&g,&story);
     for(i=0;i<ST_ACH_MASK_BYTES;i++)printf("%s%u",i?",":"",(unsigned)story.facts[i]);
     printf("],\"achievement_story_new\":[");
     for(i=0;i<ST_ACH_MASK_BYTES;i++)printf("%s%u",i?",":"",(unsigned)story.new_facts[i]);
     putchar(']');
    }
#endif
    puts("}");fflush(stdout);
}
static uint32_t number(const char *s){
    char *end;
    unsigned long v;
    errno=0;v=strtoul(s,&end,10);
    if(errno || !*s || *end || *s=='-' || v>UINT32_MAX){fprintf(stderr,"Invalid number: %s\n",s);exit(2);}
    return (uint32_t)v;
}
/* Explicit fixture-only regression, excluded from all frequency samples.
 * Use actual shipyard commands for the rescue, not credited fixture money. */
static int recovery_selftest(void){
    unsigned to;
    uint32_t start;
    int32_t delta;
    cfg.competitive=cfg.resilient=1u;cfg.save_every=0u;
    policy=MERCHANT;difficulty=4u;
    for(start=100000u;start<100100u;start++){
        require(st_game_new_commander(&g,start,4u,10u,1u,5u,4u),"recovery fixture generation");
        if(g.galaxy.systems[g.current].market.tech>=st_shiptypes[0].min_tech)break;
    }
    require(start<100100u,"no legal Flea fixture");
    g.credits=0u;
    require(!st_game_next_service_cost(&g),"unexpected starting fees");
    for(to=0u;to<ST_SYSTEMS;to++)if(can_warp(g.current,to,g.fuel) &&
        !st_is_wormhole_route(&g.galaxy,g.current,(uint8_t)to))break;
    require(to<ST_SYSTEMS && legal_departure(to),"prepaid ordinary flight incorrectly needs cash");
    require(onward_cost(g.current,g.fuel)==0u,"prepaid trip misclassified as fuel shortage");
    require(pirate_exposure(to)<=10000u,"invalid pirate probability");
    g.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    require(!legal_departure(to) && !strcmp(port_diagnostic(),"debt_limit"),"debt preflight");
    g.debt=0u;
    delta=st_game_ship_delta(&g,0u);
    require(delta< -1000L,"fixture not eligible for emergency trade-in");
    twin=g;st_scores_clear(&scores);twin_scores=scores;
    recover_liquidity();
    require(g.ship_type==0u && g.credits==(uint32_t)(-delta) && stats.recovery_ships==1u,
        "legal distress downgrade did not recover liquidity");
    require(g.hull==st_game_hull_max(&g) && g.fuel==st_game_fuel_tanks(&g),"trade-in did not restore hull/fuel");
    puts("PASS: zero-cash prepaid warp, debt gate, actual emergency Flea downgrade and exact trade-in accounting");
    cfg.adaptive=cfg.capital=1u;
    require(capital_style() && growth_ship_choice()==ST_BUYABLE_SHIPS,"poor Flea should not be upgraded");
    {
        TradeLane lane,changed;
        unsigned range=st_game_fuel_tanks(&g);
        cfg.focused=FOCUS_TRADE_LANE;
        lane=choose_trade_lane();
        require(lane.supplier<ST_SYSTEMS && lane.buyer<ST_SYSTEMS && lane.good<ST_GOODS,
                "missing opening trade pair");
        require(can_warp(lane.supplier,lane.buyer,range) && can_warp(lane.buyer,lane.supplier,range) &&
                !controlled(lane.good) && !pirate_exposure(lane.buyer),"unsuitable trade pair");
        require(!memcmp(&g,&twin,sizeof(g)),"trade scan mutated career or RNG");
        /* Hidden stock, unreported crises and undiscovered resources must
         * have no influence on the route. Restore the fixture afterwards. */
        for(to=0u;to<ST_SYSTEMS;to++)if(to!=g.current){
            memset(g.galaxy.systems[to].stock,0,sizeof(g.galaxy.systems[to].stock));
            g.galaxy.systems[to].market.status=ST_STATUS_WAR;
            g.galaxy.systems[to].market.resource=1u;
        }
        changed=choose_trade_lane();
        require(changed.supplier==lane.supplier && changed.buyer==lane.buyer &&
                changed.good==lane.good,"trade scan leaked hidden market data");
        g.current=(uint8_t)lane.supplier;
        g.galaxy.systems[g.current].stock[lane.good]=0u;
        require(opening_hop(lane)==ST_SYSTEMS,"out-of-stock supplier forced a trip");
        g=twin;
        cfg.focused=0u;
        puts("PASS: legal opening trade pair, hidden-market independence and empty-stock fallback");
    }
    /* Explicit test fixture, never used in the frequency benchmark.
     * Find a real generated local market where the estimated payoff is
     * adequate, then test the actual shipyard and shield purchase. */
    for(start=102300u;start<102400u;start++){
        unsigned next;
        require(st_game_new_commander(&g,start,4u,10u,1u,5u,4u),"growth fixture generation");
        if(st_game_ship_delta(&g,0u)>=0)continue;
        twin=g;twin_scores=scores;
        if(!run(SHIP,0u,0u,0u))continue;
        g.credits=120000u;twin=g;
        next=growth_ship_choice();
        if(next>=ST_BUYABLE_SHIPS)continue;
        require(run(SHIP,next,0u,0u),"forecast upgrade rejected by real shipyard");
        require(run(EQUIP,ST_EQUIP_SHIELD,0u,0u),"budgeted shield purchase rejected");
        require(growth_ready() && !capital_style(),"protected growth phase not selected");
        g.credits=1000u;
        require(capital_style() && !growth_ready(),"liquidity regression did not return to cautious phase");
        break;
    }
    require(start<102400u,"no profitable growth fixture found");
    puts("PASS: actual affordable ROI-selected hull upgrade, shield fitting and growth/caution transitions");
    cfg.informed=1u;
    { unsigned world,good=ST_GOOD_ORE;int32_t normal,fresh;
      STNewsStory story;
      memset(reported_at,0,sizeof(reported_at));memset(price_seen_at,0,sizeof(price_seen_at));
      for(world=0u;world<ST_SYSTEMS;world++)if(g.galaxy.systems[world].market.tech>=2u)break;
      require(world<ST_SYSTEMS,"ore market fixture");
      normal=forecast_bid(world,good);
      require(normal>0,"missing ore quote");
      g.galaxy.systems[world].market.status=ST_STATUS_WAR;
      require(forecast_bid(world,good)==normal,"forecast reads unpublished event");
      story=(STNewsStory){(uint8_t)world,ST_STATUS_WAR,0u};
      remember_headline(&story);fresh=forecast_bid(world,good);
      require(fresh>normal && fresh<normal+normal/2,"headline expected premium");
      stats.voyages+=60u;
      require(forecast_bid(world,good)==normal,"stale headline did not decay");
      require(!finance_moon(),"insufficient-capital captain sold ship");
    }
    puts("PASS: known headline premium, stale news decay, no unpublished status lookahead");
    /* Fixture-only wealth to test actual transactions at a real seeded
     * moon-sale world. Do not use this state in any frequency run. */
    for(start=103500u;start<103600u;start++){
        unsigned k;
        require(st_game_new_commander(&g,start,4u,10u,1u,5u,4u),"moon finance fixture");
        for(k=0u;k<4u;k++){
            unsigned world=g.campaign.locations[k];
            if(world>=ST_SYSTEMS || g.galaxy.systems[world].market.tech<6u)continue;
            g.current=(uint8_t)world;st_game_mark_visited(&g,g.current);st_game_quotes(&g);
            break;
        }
        if(k==4u)continue;
        g.credits=800000u;twin=g;twin_scores=scores;
        if(!run(SHIP,ST_SHIP_GRASSHOPPER,0u,0u))continue;
        g.credits=490000u;twin=g;
        if(st_campaign_event(&g)!=ST_EVENT_MOON_SALE || !moon_finance_ready())continue;
        {unsigned world=g.current,tech=g.galaxy.systems[world].market.tech;
         cfg.informed=0u;cfg.focused=FOCUS_FINANCE;
         memset(known_moon_seller,0,sizeof(known_moon_seller));known_moon_seller[world]=1u;
         g.galaxy.systems[world].market.tech=2u;
         require(moon_replacement(world,1)==ST_BUYABLE_SHIPS && !moon_finance_ready(),"low-tech moon seller wrongly blocked continued trading");
         g.galaxy.systems[world].market.tech=(uint8_t)tech;twin=g;
         require(moon_finance_ready(),"feasible local financing not recognized");
        }
        require(finance_moon(),"affordable local moon finance failed");
        require(g.credits>=ST_EVENT_MOON_PRICE+15000u && g.shield[0]>=0,"inadequate proceeds or protection");
        require(run(QUEST,ST_EVENT_MOON_SALE,0u,0u) && g.campaign.moon_bought,"legal moon purchase after financing");
        break;
    }
    require(start<103600u,"no eligible moon finance fixture");
    puts("PASS: reject unfundable low-tech seller; real ship trade-in funds a legal moon purchase with protected onward reserve");
    require(risk_trade_funds(1000u,5000u,0u,0u)==1000u,"safe route unnecessarily capped");
    require(risk_trade_funds(1000u,5000u,10000u,0u)==650u,"fragile ship risk reserve");
    require(risk_trade_funds(1000u,5000u,10000u,100u)==825u,"shield-aware risk reserve");
    require(risk_trade_funds(1000u,5000u,10000u,200u)==1000u,"protected ship unnecessarily capped");
    require(risk_trade_funds(1000u,22500u,10000u,0u)==825u,"risk reserve does not taper");
    require(risk_trade_funds(1000u,30000u,10000u,0u)==1000u,"established trader unnecessarily capped");
    require(!risk_trade_funds(0u,1u,10000u,0u),"risk budget underflow");
    puts("PASS: bounded capital exposure, safe-route and shield exemptions, liquidity taper");
    /* This generated yard and fixture cash are confined to the self-test. */
    cfg.specialty=HUNTER;
    policy=NAVY;
    require(st_game_new_commander(&g,103600u,4u,7u,7u,2u,4u),"patrol fixture generation");
    for(to=0u;to<ST_SYSTEMS;to++)
        if(g.galaxy.systems[to].market.tech>=st_weapons[ST_BUYABLE_WEAPONS-1u].min_tech)break;
    require(to<ST_SYSTEMS,"no high-tech patrol fixture");
    g.current=(uint8_t)to;
    g.credits=320000u;
    twin=g;twin_scores=scores;
    require(growth_ship_choice()==HORNET && run(SHIP,HORNET,0,0),"patrol purchase rejected");
    require(run(EQUIP,ST_EQUIP_SHIELD,0,0),"patrol shield unavailable");
    require(growth_ship_choice()==ST_BUYABLE_SHIPS,"patrol ship immediately replaced");
    g.credits=10000u;twin=g;
    patrol_upgrade(ST_EQUIP_SHIELD);
    require(g.shield[0]==0 && g.credits==10000u,"refit spent working capital");
    g.credits=100000u;twin=g;
    patrol_upgrade(ST_EQUIP_SHIELD);
    require(g.shield[0]==ST_BUYABLE_SHIELDS-1 && g.credits<100000u,"funded refit failed");
    require(run(EQUIP,ST_EQUIP_WEAPON,2u,0) && run(EQUIP,ST_EQUIP_WEAPON,2u,0) &&
        ready_for(ST_ENC_MONSTER),"patrol fixture cannot qualify for boss hunts");
    require(!wants_event(ST_EVENT_MONSTER_OFFER) && !wants_event(ST_EVENT_DRAGONFLY_OFFER) &&
        !wants_event(ST_EVENT_SCARAB_OFFER),"patrol took a boss quest");
    puts("PASS: patrol ship retained, refit reserve respected and optional boss hunts declined");
    /* Find a generated market where only the smuggler wants restricted
     * cargo. Use the same local stock, forecast and working capital. */
    {
        unsigned from;
        uint16_t plan[ST_GOODS];
        cfg.specialty=SMUGGLER;
        policy=PIRATE;
        g.credits=80000u;
        for(from=0u;from<ST_SYSTEMS;from++){
            g.current=(uint8_t)from;
            for(to=0u;to<ST_SYSTEMS;to++)if(can_warp(from,to,st_game_fuel_tanks(&g))){
                mixed_plan(to,40000u,plan,0u);
                if(plan[ST_GOOD_BLASTERS] || plan[ST_GOOD_CRYSTALS])break;
            }
            if(to<ST_SYSTEMS)break;
        }
        require(from<ST_SYSTEMS,"smuggler never selected restricted cargo");
        cfg.specialty=RAIDER;
        mixed_plan(to,40000u,plan,0u);
        require(!plan[ST_GOOD_BLASTERS] && !plan[ST_GOOD_CRYSTALS],"raider bought restricted cargo");
        cfg.specialty=SMUGGLER;
        g.credits=30000u;
        mixed_plan(to,20000u,plan,0u);
        require(!plan[ST_GOOD_BLASTERS] && !plan[ST_GOOD_CRYSTALS],"smuggler risked early capital");
        g=twin;
    }
    puts("PASS: distinct raider and smuggler cargo plans and early cash reserve");
    /* Vary the actual hidden locations, not the observable clue. None of
     * these fixture states is passed to the career frequency benchmark. */
    cfg.specialty=QUEST_RUNNER;
    policy=EXPLORER;
    g.campaign.artifact=1u;
    {
        unsigned clue=target_world(),i;
        require(clue<ST_SYSTEMS && g.galaxy.systems[clue].market.tech==ST_TECH_LEVELS-1u,
            "artifact search missed high-tech candidates");
        g.campaign.locations[ST_CAMPAIGN_LOCATIONS-1u]=(uint8_t)((clue+1u)%ST_SYSTEMS);
        require(target_world()==clue,"artifact planner used the hidden buyer");
        stats.artifact_checked[clue]=1u;
        require(search_clue(1)!=clue,"artifact planner repeated an exhausted candidate");
        g=twin;
        g.scarab_status=ST_SCARAB_HUNT;
        g.weapon[0]=g.weapon[1]=0;
        require(ready_for(ST_ENC_SCARAB),"scarab fixture not ready");
        clue=target_world();
        require(clue<ST_SYSTEMS,"scarab search missed all wormholes");
        for(i=0u;i<ST_WORMHOLES;i++){
            g.scarab_exit=g.galaxy.wormholes[i];
            require(target_world()==clue,"scarab planner used an unseen exit");
        }
        g=twin;
        for(i=0u;i<ST_SYSTEMS;i++)if(first_hop(i)<ST_SYSTEMS &&
            !can_warp(g.current,i,g.fuel))break;
        require(i<ST_SYSTEMS && timed_hop(i,1u)==ST_SYSTEMS,"accepted an impossible one-jump deadline");
        require(timed_hop(first_hop(i),1u)==first_hop(i),"rejected a feasible one-jump deadline");
        require(!job_finished(ST_EVENT_INVASION_FAILED) && !job_finished(ST_EVENT_EXPERIMENT_OFFER) &&
            !job_finished(ST_EVENT_DRAGONFLY_CLUE) && job_finished(ST_EVENT_EXPERIMENT_STOP),
            "counted an offer, clue or failed job as a completion");
    }
    puts("PASS: hidden buyer and Scarab exit independence, jump deadlines and completion accounting");
    return 0;
}
int main(int argc,char **argv){
    unsigned i,j,k,all_voyages=0,all_contacts=0,all_buys=0,all_saves=0,all_rollbacks=0,all_events=0;
    uint32_t n;
    unsigned override_total=0;
    if(argc==2 && !strcmp(argv[1],"--recovery-self-test"))return recovery_selftest();
#ifdef ST_CHALLENGE_LAB
    unsigned modifier_mask=0u;
#endif
    for(i=1;i<(unsigned)argc;i++){
        const char *arg=argv[i],*v;
        for(j=HUNTER;j<=QUEST_RUNNER;j++)if(!strcmp(arg,specialties[j]))break;
        if(j<=QUEST_RUNNER){
            if(cfg.specialty){fputs("Choose one specialist strategy\n",stderr);return 2;}
            cfg.specialty=j;continue;
        }
        if(!strcmp(arg,"--trace")){cfg.trace=1;continue;}
        if(!strcmp(arg,"--coverage")){cfg.coverage=1;continue;}
        if(!strcmp(arg,"--competitive")){cfg.competitive=1;continue;}
        if(!strcmp(arg,"--resilient")){cfg.resilient=1;continue;}
        if(!strcmp(arg,"--capital-first")){cfg.capital=cfg.resilient=1;continue;}
        if(!strcmp(arg,"--adaptive-growth")){cfg.adaptive=cfg.capital=cfg.resilient=1;continue;}
        if(!strcmp(arg,"--informed-growth")){cfg.informed=cfg.adaptive=cfg.capital=cfg.resilient=1;continue;}
        if(!strcmp(arg,"--diagnose-stalls")){cfg.diagnose=1;continue;}
        if(!strcmp(arg,"--flea-start")){cfg.flea_start=1;continue;}
        if(!strcmp(arg,"--retire-at-budget")){cfg.retire=1;continue;}
        if(!strcmp(arg,"--smoke")){cfg.smoke=1;cfg.retire=1;continue;}
        if(i+1u>=(unsigned)argc){fprintf(stderr,"Missing value for %s\n",arg);return 2;}
        v=argv[++i];
#ifdef ST_CHALLENGE_LAB
        if(!strcmp(arg,"--challenge")){
            if(!st_lab_select(v)){fprintf(stderr,"Unknown experimental profile: %s\n",v);return 2;}
            continue;
        }
        if(!strcmp(arg,"--modifiers")){
            n=number(v);if(!n || n>ST_LAB_MODIFIERS)return 2;
            modifier_mask=(unsigned)n;continue;
        }
        if(!strcmp(arg,"--skill-budget")){
            n=number(v);
            if(n<20u || n>25u)return 2;
            st_lab_skill_budget=(uint8_t)n;continue;
        }
#endif
        if(!strcmp(arg,"--skills")){
            unsigned k,values[4],total=0;
            char extra;
            if(sscanf(v,"%u,%u,%u,%u%c",&values[0],&values[1],&values[2],&values[3],&extra)!=4)return 2;
            for(k=0;k<4u;k++){if(values[k]<1u || values[k]>10u)return 2;total+=values[k];skill_override[k]=(uint8_t)values[k];}
            override_total=total;
            continue;
        }
        if(!strcmp(arg,"--policy")){
            for(j=0;j<POLICIES;j++)if(!strcmp(v,names[j]))break;
            if(j==POLICIES && strcmp(v,"all")){fprintf(stderr,"Unknown policy: %s\n",v);return 2;}
            cfg.policy=j;continue;
        }
        if(!strcmp(arg,"--difficulty") && !strcmp(v,"all")){cfg.difficulty=ST_DIFFICULTIES;continue;}
        n=number(v);
        if(!strcmp(arg,"--focus-growth") && n>=1u && !(n & ~(31u|FOCUS_TRADE_LANE|FOCUS_EXPLORE))){cfg.focused=n;cfg.adaptive=cfg.capital=cfg.resilient=1u;}
        else if(!strcmp(arg,"--seed"))cfg.seed=n;
        else if(!strcmp(arg,"--seeds"))cfg.seeds=n;
        else if(!strcmp(arg,"--difficulty") && n<ST_DIFFICULTIES)cfg.difficulty=n;
        else if(!strcmp(arg,"--max-voyages"))cfg.max_voyages=n;
        else if(!strcmp(arg,"--max-days"))cfg.max_days=n;
        else if(!strcmp(arg,"--max-commands"))cfg.max_commands=n;
        else if(!strcmp(arg,"--save-every"))cfg.save_every=n;
        else if(!strcmp(arg,"--corrupt-every"))cfg.corrupt_every=n;
        else{fprintf(stderr,"Unknown option or invalid value: %s %s\n",arg,v);return 2;}
    }
    if(cfg.specialty){
        unsigned role=cfg.specialty==HUNTER?NAVY:cfg.specialty==QUEST_RUNNER?EXPLORER:PIRATE;
        if(!cfg.competitive || cfg.policy!=role || cfg.resilient || cfg.retire){
            fprintf(stderr,"%s requires --competitive --policy %s without retirement or other strategies\n",
                    specialties[cfg.specialty],names[role]);
            return 2;
        }
        cfg.focused=FOCUS_FINANCE|FOCUS_NEWS|FOCUS_RISK_BUDGET|FOCUS_TRADE_LANE|FOCUS_EXPLORE;
        if(cfg.specialty==QUEST_RUNNER)cfg.focused|=FOCUS_ARTIFACT;
        cfg.adaptive=cfg.capital=cfg.resilient=1u;
    }
    if(cfg.focused && cfg.informed){fputs("--focus-growth and --informed-growth are exclusive\n",stderr);return 2;}
    if(!cfg.seeds || !cfg.max_commands || !cfg.max_voyages || !cfg.max_days || cfg.max_days>65000u)return 2;
    if((skill_override[0]?override_total:20u)!=initial_budget()){
        fprintf(stderr,"--skills requires four 1..10 values totaling %u\n",initial_budget());return 2;
    }
#ifdef ST_CHALLENGE_LAB
    if(modifier_mask){
        if(strcmp(st_lab_requested_name(),"classic") || !st_lab_custom((uint8_t)(cfg.difficulty==ST_DIFFICULTIES?3u:cfg.difficulty),(uint8_t)modifier_mask))return 2;
    }
    if(st_lab_mode()==ST_LAB_CUSTOM && st_lab_scenario() && cfg.difficulty<ST_DIFFICULTIES){
        if(!st_lab_scenario_select((uint8_t)cfg.difficulty,st_lab_scenario(),ST_LAB_CUSTOM))return 2;
    }
    if(st_lab_profile->base_difficulty!=ST_LAB_ANY_DIFFICULTY){
        if(cfg.difficulty==ST_DIFFICULTIES)cfg.difficulty=st_lab_profile->base_difficulty;
        if(cfg.difficulty!=st_lab_profile->base_difficulty){fputs("Profile requires its specified base difficulty\n",stderr);return 2;}
    }
    if((initial_budget()!=20u || st_lab_profile->base_difficulty!=ST_LAB_ANY_DIFFICULTY) &&
       (!cfg.competitive || cfg.retire || cfg.coverage || cfg.smoke)){
        fputs("Experimental rules require --competitive without coverage/forced retirement\n",stderr);return 2;
    }
#endif
    if(cfg.flea_start && (!cfg.competitive || cfg.policy!=MERCHANT)){
        fputs("--flea-start requires --competitive --policy merchant\n",stderr);return 2;
    }
    if(cfg.resilient && !cfg.competitive){fputs("--resilient requires --competitive\n",stderr);return 2;}
    if(cfg.competitive && (cfg.coverage || cfg.smoke)){
        fputs("--competitive cannot be combined with --coverage or --smoke\n",stderr);return 2;
    }
    /* With no arguments, make test exercises the complete 4 x 5 matrix and
     * actual retirement finalization, including persistent player banks. */
    if(argc==1){cfg.smoke=1;cfg.retire=1;}
    for(n=0;n<cfg.seeds;n++){
        seed=cfg.seed+n;
        for(difficulty=0;difficulty<ST_DIFFICULTIES;difficulty++)if(cfg.difficulty==ST_DIFFICULTIES || cfg.difficulty==difficulty)
            for(policy=0;policy<POLICIES;policy++)if(cfg.policy==POLICIES || cfg.policy==policy){
                ++career_number;play();
                all_voyages+=stats.voyages;all_contacts+=stats.contacts;all_buys+=stats.ops[BUY];
                all_saves+=stats.saves;all_rollbacks+=stats.rollbacks;
                for(k=1;k<EVENTS;k++)all_events+=stats.offers[k];
            }
    }
    if(cfg.smoke && (all_voyages<20u || !all_contacts || !all_buys || !all_rollbacks || !all_events)){
        fputs("FAIL: smoke coverage did not exercise travel, trade, encounters, quests and rollback\n",stderr);return 1;
    }
    fprintf(stderr,"PASS: %u careers; %u voyages, %u contacts, %u purchases, %u saves, %u rollbacks, %u quest offers\n",
        career_number,all_voyages,all_contacts,all_buys,all_saves,all_rollbacks,all_events);
    return 0;
}
