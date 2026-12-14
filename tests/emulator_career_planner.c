/* Read a Game Boy cartridge snapshot and choose a route for a PyBoy test.
 * Build with a little-endian host compiler and -fpack-struct=1 to match
 * SDCC's byte-aligned STGame. The production decoder checks the payload
 * size, CRC, and key state fields before the planner uses the snapshot.
 */
#include "career.h"
#include "bank_rules.h"
#include "campaign.h"
#include "boss_quests.h"
#include "experiment.h"
#include "rare_encounters.h"
#include "cargo_quests.h"
#include "career_route.h"
#include "crew.h"
#include "map_projection.h"
#include "service_quote.h"
#include "save_codec.h"
#include "news.h"
#include "quest_log_fixture.h"
#include "showroom_fixture.h"
#include "terminal_save_fixture.h"
#include "initial_save_fixture.h"
#include "orbital_confirm_fixture.h"
#include "average_prices_fixture.h"
#include "title_captain_fixture.h"
#include "departure_guidance_fixture.h"
#include "quest_navigator_fixture.h"
#include "equipment_manage_fixture.h"
#include "service_availability_fixture.h"
#include "campaign_availability_fixture.h"
#include "encounter_guidance_fixture.h"
#include "voyage_risk_fixture.h"
#include "ship_disclosure_fixture.h"
#include "mercenary_preview_fixture.h"
#include "bounty_feedback_fixture.h"
#include "tracked_names_fixture.h"
#include "commerce_objectives_fixture.h"
#include <stdio.h>
#include <string.h>

static int moon_fixture(STGame *game){
    STGame trial;
    uint32_t seed;
    uint8_t i;
    uint16_t turns;
    /* Find a generated moon offer with a survivable, reachable Utopia warp.
     * Replay the normal ignore/flee policy; do not require zero encounters. */
    for(seed=1;seed<=2048;seed++){
        if(!st_game_new(game,seed,0u))continue;
        game->credits=600000UL;
        for(i=0;i<4u;i++){
            game->current=game->campaign.locations[i];
            if(game->current>=ST_SYSTEMS ||
               !st_map_is_reachable(game,ST_EVENT_UTOPIA))continue;
            st_game_quotes(game);
            trial=*game;
            if(st_campaign_accept(&trial)!=ST_TRADE_OK ||
               st_game_travel(&trial,ST_EVENT_UTOPIA)!=ST_TRADE_OK)continue;
            for(turns=0;turns<200u && trial.encounter.active && !trial.game_over;turns++){
                uint8_t action=(trial.encounter.kind==ST_ENC_PIRATE ||
                    trial.encounter.session.hostile) ? ST_ENC_ACTION_FLEE : ST_ENC_ACTION_IGNORE;
                (void)st_game_encounter_action(&trial,action);
            }
            if(!trial.encounter.active && !trial.game_over)return 1;
        }
    }
    return 0;
}
static int write_fixture(const char *type, uint8_t sram[ST_SAVE_RAM_BANK_BYTES]) {
    STGame game;
    STHighScores scores;
    if (!st_game_new(&game, 83837UL, (!strncmp(type,"--continuous-",13u) || !strcmp(type,"--ui-impossible-width"))?4u:2u)) {
        fputs("Could not create fixture career\n", stderr);
        return 1;
    }
    st_scores_clear(&scores);
    if (!strcmp(type, "--semantic-recovery") ||
        !strcmp(type, "--semantic-market-recovery") ||
        !strcmp(type, "--semantic-wormhole-recovery") ||
        !strcmp(type, "--semantic-cargo-recovery") ||
        !strcmp(type, "--semantic-basis-recovery")) {
        /* First publish an ordinary valid career. The deliberately invalid
         * second snapshot is written by the production codec, so its CRC
         * and packed GBC layout are genuine. The ROM must reject its state. */
        game.credits=4321u;
        game.leave_empty=3u;
    } else if (!strcmp(type,"--ending-retired") || !strcmp(type,"--ending-defeated")){
        game.days=173u;
        if(!strcmp(type,"--ending-defeated")){
            game.hull=0u;game.game_over=ST_CAREER_PENDING_DEFEAT;
            if(!st_career_finish(&game,&scores,ST_CAREER_DEFEAT))return 1;
        }else if(!st_career_finish(&game,&scores,ST_CAREER_RETIRED))return 1;
    } else if (!strncmp(type,"--arrival-vista-",16u) &&
               type[16]>='0' && type[16]<='7' &&
               type[17]>='0' && type[17]<='4' && !type[18]) {
        static const uint8_t groups[ST_POLITICS]={0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2};
        uint8_t wanted=(uint8_t)(type[16]-'0'),accent=(uint8_t)(type[17]-'0');
        uint8_t world,found=0u;
        uint32_t seed;
        for(seed=1u;seed<=128u && !found;seed++){
            if(!st_game_new(&game,seed,0u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                const STWorldMarket *m=&game.galaxy.systems[world].market;
                if(m->tech==wanted && groups[m->politics]==accent &&
                   st_map_is_reachable(&game,world)){found=1u;break;}
            }
        }
        if(!found)return 1;
        game.credits=100000UL;
    } else if (!strncmp(type,"--dock-politics-",16u) &&
               type[16]>='0' && type[16]<='7' && type[17]=='-' &&
               type[18]>='0' && type[18]<='1' &&
               type[19]>='0' && type[19]<='9' && !type[20]) {
        uint8_t tech=(uint8_t)(type[16]-'0');
        uint8_t politics=(uint8_t)((type[18]-'0')*10u+type[19]-'0');
        uint8_t world,found=0u;
        uint32_t seed;
        if(politics>=ST_POLITICS || tech<st_politics[politics].min_tech ||
           tech>st_politics[politics].max_tech)return 1;
        /* Choose an actual generated system. Do not edit its politics,
         * tech, prices or resources, nor invent impossible combinations. */
        for(seed=0u;seed<=128u && !found;seed++){
            if(seed && !st_game_new(&game,seed,2u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                const STWorldMarket *m=&game.galaxy.systems[world].market;
                if(m->tech==tech && m->politics==politics){
                    game.current=world;found=1u;break;
                }
            }
        }
        if(!found)return 1;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
    } else if (!strncmp(type,"--dock-tech-",12u) &&
               type[12]>='0' && type[12]<='7' && !type[13]) {
        uint8_t wanted=(uint8_t)(type[12]-'0'),world;
        for(world=0u;world<ST_SYSTEMS;world++)
            if(game.galaxy.systems[world].market.tech==wanted)break;
        if(world>=ST_SYSTEMS)return 1;
        game.current=world;
        st_game_mark_visited(&game,world);
        st_game_quotes(&game);
    } else if (!strcmp(type,"--dock-frontier-damage")) {
        uint8_t world;
        for(world=0u;world<ST_SYSTEMS;world++)
            if(game.galaxy.systems[world].market.tech==0u)break;
        if(world>=ST_SYSTEMS)return 1;
        game.current=world;
        game.preferences &= (uint16_t)~ST_PREF_AUTO_REPAIR;
        game.hull=25u;
        st_game_mark_visited(&game,world);
        st_game_quotes(&game);
    } else if (!strcmp(type,"--reserve-ship") || !strcmp(type,"--reserve-gear") ||
               !strcmp(type,"--reserve-exact")) {
        /* Trader 5. The current premium is 22, Firefly 46, Cloaking 210. */
        game.galaxy.systems[game.current].market.tech=7u;
        game.services.escape_pod=game.services.insurance=1u;
        game.preferences|=ST_PREF_RESERVE;
        game.credits=!strcmp(type,"--reserve-gear")?95209UL:
                     !strcmp(type,"--reserve-exact")?14796UL:14795UL;
        st_game_quotes(&game);
    } else if (!strcmp(type,"--dock-upgrade")) {
        game.galaxy.systems[game.current].market.tech=7u;
        game.credits=500000UL;
        st_game_quotes(&game);
    } else if (!strcmp(type,"--dock-damage-99") || !strcmp(type,"--dock-damage-51") ||
               !strcmp(type,"--dock-damage-50") || !strcmp(type,"--dock-damage-26") ||
               !strcmp(type,"--dock-damage-25") || !strcmp(type,"--dock-damage-1")) {
        game.galaxy.systems[game.current].market.tech=7u;
        game.preferences &= (uint16_t)~ST_PREF_AUTO_REPAIR;
        game.hull=!strcmp(type,"--dock-damage-99")?99u:
                  !strcmp(type,"--dock-damage-51")?51u:
                  !strcmp(type,"--dock-damage-50")?50u:
                  !strcmp(type,"--dock-damage-26")?26u:
                  !strcmp(type,"--dock-damage-25")?25u:1u;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--preview-charter")) {
        STHighScore result = { "COMMANDER", ST_SCORE_MOON, game.difficulty, 173u, 0 };
        game.days = result.days;
        game.credits = 1234u;
        game.game_over = ST_CAREER_CHARTERED;
        result.worth = st_score_current_worth(st_game_ship_tradein(&game), game.credits, 0u, 1u);
        (void)st_scores_insert(&scores, &result);
    } else if (!strcmp(type, "--preview-crew")) {
        game.credits = 200000u;
        game.galaxy.systems[game.current].market.tech = 7u;
        if (st_game_purchase_ship(&game, 4u) != ST_TRADE_OK) {
            fputs("Could not buy the fixture Bumblebee\n", stderr);
            return 1;
        }
        game.services.crew_roles = (uint8_t)(1u << ST_SKILL_PILOT);
        st_crew_refresh(&game);
    } else if (!strcmp(type, "--ui-impossible-width")) {
        STHighScore result={"ABCDEFGHIJKLMNOPQRST",ST_SCORE_RETIRED,4u,65535u,10000L};
        STHighScore loss={"DEBTOR",ST_SCORE_KILLED,4u,65535u,-99999999L};
        game.days=65535u;
        if(!st_career_copy_name(game.commander_name,result.name))return 1;
        (void)st_scores_insert(&scores,&result);
        (void)st_scores_insert(&scores,&loss);
    } else if (!strcmp(type,"--bank-frolix") || !strcmp(type,"--bank-tarchannen")){
        uint8_t w;
        const char *name=!strcmp(type,"--bank-frolix")?"Frolix":"Tarchannen";
        for(w=0u;w<ST_SYSTEMS;w++)if(!strcmp(st_system_names[w],name))break;
        if(w>=ST_SYSTEMS)return 1;
        game.current=w;
        st_game_quotes(&game);
    } else if (!strcmp(type,"--news-browse") ||
               !strcmp(type,"--news-refusal") ||
               !strcmp(type,"--news-auto") ||
               !strcmp(type,"--news-paid-long") ||
               !strcmp(type,"--news-cover-a") ||
               !strcmp(type,"--news-cover-b")) {
        STNewsStory story;
        game.preferences &= (uint16_t)~ST_PREF_NEWS_AUTO;
        if(!strcmp(type,"--news-auto"))game.preferences|=ST_PREF_NEWS_AUTO;
        if(!strcmp(type,"--news-refusal"))game.credits=0u;
        if(!strcmp(type,"--news-cover-a") || !strcmp(type,"--news-cover-b")){
            /* Same public port, day, difficulty, ship, cash and name; only
             * the hidden paid news changes. Text must remain identical; illustrations should differ. */
            game.port_news=ST_PORT_NEWS_BIT(!strcmp(type,"--news-cover-a")?
                ST_PORT_DRAGONFLY_OFFER:ST_PORT_DRAGONFLY_CLUE_1);
            if(!st_news_story(&game,0u,&story) || story.kind!=ST_NEWS_DRAGONFLY ||
                story.prefix!=(!strcmp(type,"--news-cover-a")?0u:1u))return 1;
        }
        if(!strcmp(type,"--news-paid-long")){
            /* Synthetic legal codec state exercising long, personalized
             * headlines, a positive event, and reverse/last-page browsing. */
            if(!st_career_copy_name(game.commander_name,"ABCDEFGHIJKLMNOPQRST"))return 1;
            game.days=65535u;
            st_game_set_police_score(&game,-30);
            game.port_news|=ST_PORT_NEWS_BIT(ST_PORT_GEMULON_RESCUED)|
                            ST_PORT_NEWS_BIT(ST_PORT_LITTER);
            if(st_news_buy(&game)!=ST_TRADE_OK || !st_news_story(&game,2u,&story))return 1;
        }
        if(!st_news_story(&game,0u,&story))return 1;
    } else if (!strcmp(type, "--ranking-colors")) {
        /* One leaderboard with all three outcomes and a negative balance. */
        const STHighScore results[]={
            {"Ari",ST_SCORE_MOON,3u,128u,620000L},
            {"Vega",ST_SCORE_RETIRED,2u,313u,170000L},
            {"Cass",ST_SCORE_KILLED,1u,45u,-12500L}
        };
        unsigned index;
        for(index=0;index<3u;index++)
            if(st_scores_insert(&scores,&results[index])!=(int8_t)index)return 1;
    } else if (!strcmp(type, "--ui-layout-extremes")) {
        STHighScore result={"ABCDEFGHIJKLMNOPQRST",ST_SCORE_RETIRED,2u,65535u,99999999L};
        /* Synthetic, current-format layout fixture. Not a claim of a
         * controller-only playthrough or a new gameplay starting state. */
        game.credits=500000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,8u)!=ST_TRADE_OK)return 1;
        if(!st_career_copy_name(game.commander_name,"ABCDEFGHIJKLMNOPQRST"))return 1;
        game.gadget[0]=ST_GADGET_EXTRA_BAYS;game.gadget[1]=ST_GADGET_EXTRA_BAYS;
        game.weapon[0]=ST_BUYABLE_WEAPONS;
        game.shield[0]=0;game.shield[1]=1;game.shield[2]=2;
        game.shield_strength[0]=100u;game.shield_strength[1]=200u;game.shield_strength[2]=350u;
        game.cargo[ST_GOOD_WATER]=st_game_cargo_bays(&game);
        game.cost_basis[ST_GOOD_WATER]=700u;
        game.credits=ST_MAX_CREDITS;game.debt=ST_MAX_CREDITS;
        game.days=65535u;game.reputation=65535u;game.kills=0xffffffffUL;
        game.services.fees_paid=0xffffffffUL;
        st_game_set_police_score(&game,-32768);
        game.news_paid=1u;
        game.port_news|=ST_PORT_NEWS_BIT(ST_PORT_GEMULON_RESCUED);
        (void)st_scores_insert(&scores,&result);
    } else if (!strcmp(type,"--ship-quote-clean") ||
               !strcmp(type,"--ship-quote-tribbles") ||
               !strcmp(type,"--ship-quote-debt")){
        /* Same generated Gnat, cash, condition, equipment and public
         * market in each fixture. Only infestation/debt differ. */
        if(!st_test_showroom_fixture(&game,0u))return 1;
        if(strcmp(type,"--ship-quote-clean")){
            game.cargo_quests.locations[ST_TRIBBLE_OFFER]=ST_EVENT_NO_LOCATION;
            st_tribbles_set(&game,100u);
        }
        if(!strcmp(type,"--ship-quote-debt"))game.debt=100UL;
    } else if (!strcmp(type, "--equipment-sale-preview")) {
        game.credits=500000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        if(st_game_purchase_ship(&game,2u)!=ST_TRADE_OK)return 1;
        game.credits=1000UL;
        game.weapon[0]=1;game.shield[0]=0;game.shield_strength[0]=22u;
        game.gadget[0]=ST_GADGET_EXTRA_BAYS;
        game.cargo[ST_GOOD_WATER]=23u;game.cost_basis[ST_GOOD_WATER]=230u;
    } else if (!strcmp(type, "--equipment-overview")) {
        /* UI fixture: a legal hull with special gear and partially depleted shields. */
        if(!st_test_showroom_fixture(&game,1u))return 1;
    } else if (!strcmp(type,"--ship-transfer-two") || !strcmp(type,"--ship-transfer-three")) {
        if(!st_test_ship_transfer_fixture(&game,!strcmp(type,"--ship-transfer-two")?2u:3u))return 1;
    } else if (!strcmp(type, "--named-crew") || !strcmp(type,"--named-crew-sosumi")) {
        /* Sosumi uses the maximum 12-tile individual identity overlay. */
        game.current=game.mercenaries.home[!strcmp(type,"--named-crew")?0u:24u];
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK)return 1;
    } else if (!strcmp(type,"--campaign-monster-offer")) {
        game.current=game.monster_offer;
        st_game_quotes(&game);
    } else if (!strcmp(type,"--campaign-monster-fight") || !strcmp(type,"--campaign-dragonfly-fight") ||
               !strcmp(type,"--campaign-monster-reward") || !strcmp(type,"--campaign-dragonfly-reward") ||
               !strcmp(type,"--campaign-lightning-shield") || !strcmp(type,"--campaign-lightning-shield-no-slot")) {
        uint8_t i;
        uint32_t seed;
        STGame trial;
        uint8_t monster=!strcmp(type,"--campaign-monster-fight") || !strcmp(type,"--campaign-monster-reward");
        uint8_t shield=!strcmp(type,"--campaign-lightning-shield") || !strcmp(type,"--campaign-lightning-shield-no-slot");
        uint8_t reward=shield || !strcmp(type,"--campaign-monster-reward") || !strcmp(type,"--campaign-dragonfly-reward");
        if(!st_game_new_commander(&game,83837UL,0u,4u,10u,3u,3u))return 1;
        game.current=monster?ST_BOSS_ACAMAR:ST_BOSS_ZALKON;
        game.monster_offer=game.dragonfly_offer=ST_EVENT_NO_LOCATION;
        game.monster_status=monster?1u:0u;game.dragonfly_status=monster?0u:4u;
        game.ship_type=2u;game.fuel=17u;game.weapon[0]=2;
        st_game_quotes(&game);
        game.encounter.ticks_left=1u;
        if(!st_game_encounter_next(&game))return 1;
        /* Exercise a legal finishing volley after earlier combat damaged the boss. */
        game.encounter.session.opponent.ship.hull=1u;
        for(i=0u;i<ST_SLOTS;i++)game.encounter.session.opponent.ship.shield_strength[i]=0u;
        for(seed=1u;seed<=256u;seed++){
            game.galaxy.rng_state=seed;trial=game;
            if(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_WON)break;
        }
        if(seed>256u)return 1;
        if(reward){
            /* Use the actual finishing volley rather than manufacturing
             * a won flag. The full controller test still starts in combat. */
            game=trial;
            if(game.encounter.active || game.game_over ||
               st_campaign_event(&game)!=(monster?ST_EVENT_MONSTER_REWARD:ST_EVENT_DRAGONFLY_REWARD))return 1;
            if(shield){
                if(st_campaign_accept(&game)!=ST_TRADE_OK ||
                   st_campaign_event(&game)!=ST_EVENT_LIGHTNING_SHIELD)return 1;
                if(!strcmp(type,"--campaign-lightning-shield-no-slot")){
                    if(!st_shiptypes[game.ship_type].shield_slots)return 1;
                    for(i=0u;i<st_shiptypes[game.ship_type].shield_slots;i++){
                        game.shield[i]=0;game.shield_strength[i]=st_shields[0].power;
                    }
                }
            }
        }
    } else if (!strcmp(type,"--campaign-dragonfly-clue") ||
               !strcmp(type,"--campaign-dragonfly-clue-2") || !strcmp(type,"--campaign-dragonfly-clue-3")) {
        game.dragonfly_status=!strcmp(type,"--campaign-dragonfly-clue-3")?3u:
                              !strcmp(type,"--campaign-dragonfly-clue-2")?2u:1u;
        game.current=st_boss_dragonfly_target(game.dragonfly_status);
        game.dragonfly_offer=ST_EVENT_NO_LOCATION;
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_DRAGONFLY_CLUE)return 1;
    } else if (!strcmp(type,"--campaign-dragonfly-offer") || !strcmp(type,"--campaign-scarab-offer")) {
        uint8_t scarab=!strcmp(type,"--campaign-scarab-offer");
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(!st_game_new(&game,seed,2u))continue;
            game.current=scarab?game.scarab_offer:game.dragonfly_offer;
            if(game.current>=ST_SYSTEMS)continue;
            if(scarab)game.reputation=40u;
            st_game_quotes(&game);
            if(st_campaign_event(&game)==(scarab?ST_EVENT_SCARAB_OFFER:ST_EVENT_DRAGONFLY_OFFER))break;
        }
        if(seed>128u)return 1;
    } else if (!strcmp(type, "--campaign-tonic-good") || !strcmp(type, "--campaign-tonic-old")) {
        uint32_t seed;
        uint8_t kind=!strcmp(type,"--campaign-tonic-good")?ST_ENC_BOTTLE_GOOD:ST_ENC_BOTTLE_OLD;
        if(!st_game_new(&game,1234567UL,3u))return 1;
        game.days=11u;
        for(seed=1u;seed<=50000UL;seed++){
            game.galaxy.rng_state=seed;game.rare_seen=0u;
            memset(&game.encounter,0,sizeof(game.encounter));
            game.encounter.ticks_left=1u;
            if(st_game_encounter_next(&game) && game.encounter.kind==kind)break;
        }
        if(seed>50000UL || !st_rare_valid(&game))return 1;
    } else if (!strcmp(type,"--campaign-tonic") || !strcmp(type,"--campaign-ahab") || !strcmp(type,"--campaign-marie")){
        STEncounterSession *s=&game.encounter.session;
        uint8_t kind=!strcmp(type,"--campaign-tonic")?ST_ENC_BOTTLE_GOOD:
                     !strcmp(type,"--campaign-ahab")?ST_ENC_AHAB:ST_ENC_MARIE;
        game.days=11u;game.ship_type=9u;game.hull=200u;game.fuel=14u;
        game.shield[0]=1;game.shield_strength[0]=200u;
        if(kind==ST_ENC_AHAB){
            game.commander_pilot=9u;game.commander_fighter=1u;
            st_crew_refresh(&game);
        }
        game.rare_seen=(uint8_t)(1u<<(kind-ST_ENC_MARIE));
        game.encounter.active=1u;game.encounter.kind=kind;
        s->opponent.kind=kind;s->opponent.ship.ship_type=kind==ST_ENC_BOTTLE_GOOD?14u:9u;
        s->opponent.ship.hull=s->opponent.ship.max_hull=kind==ST_ENC_BOTTLE_GOOD?10u:200u;
        s->player.hull=s->player.max_hull=game.hull;s->player.ship_type=game.ship_type;
        if(kind==ST_ENC_MARIE)s->opponent.cargo[ST_GOOD_CRYSTALS]=5u;
    } else if (!strcmp(type, "--campaign-experiment") || !strcmp(type, "--campaign-experiment-reward") ||
               !strcmp(type,"--campaign-experiment-failed") || !strcmp(type,"--voyage-jump")) {
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,0u) && game.experiment_offer<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.experiment_offer;
        if(strcmp(type,"--campaign-experiment")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            if(!strcmp(type,"--campaign-experiment-failed"))st_experiment_advance(&game,11u);
            game.current=ST_EX_DALED;game.fuel=0u;
            if(st_campaign_event(&game)!=(!strcmp(type,"--campaign-experiment-failed")?
                    ST_EVENT_EXPERIMENT_FAILED:ST_EVENT_EXPERIMENT_STOP))return 1;
            if(!strcmp(type,"--voyage-jump") && st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        }
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-scarab-reward") || !strcmp(type,"--campaign-hull-upgrade") ||
               !strcmp(type,"--campaign-scarab-meltdown")) {
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.scarab_exit<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.scarab_exit;game.scarab_offer=ST_EVENT_NO_LOCATION;
        game.scarab_status=ST_SCARAB_KILLED;
        st_game_quotes(&game);
        if(!strcmp(type,"--campaign-hull-upgrade") &&
           (st_campaign_accept(&game)!=ST_TRADE_OK || st_campaign_event(&game)!=ST_EVENT_HULL_UPGRADE))return 1;
        if(!strcmp(type,"--campaign-scarab-meltdown")){
            STEncounterSession *s=&game.encounter.session;
            if(st_campaign_accept(&game)!=ST_TRADE_OK || st_campaign_accept(&game)!=ST_TRADE_OK ||
               game.hull!=150u)return 1;
            game.services.escape_pod=game.services.insurance=1u;
            game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            game.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
            game.cargo_quests.arrival_pending=game.encounter.arrival_pending=1u;
            game.encounter.active=1u;
            game.encounter.kind=s->opponent.kind=ST_ENC_TRADER;
            s->difficulty=game.difficulty;
            s->opponent.ship.ship_type=ST_SHIP_GNAT;
            s->opponent.ship.hull=s->opponent.ship.max_hull=100u;
            s->player.hull=s->player.max_hull=game.hull;
        }
    } else if (!strcmp(type, "--campaign-lottery")) {
        uint32_t seed;
        for(seed=1;seed<=128u;seed++){
            if(st_game_new(&game,seed,1u) && st_campaign_event(&game)==ST_EVENT_LOTTERY)break;
        }
        if(seed>128u){fputs("Could not generate lottery fixture\n", stderr);return 1;}
    } else if (!strcmp(type, "--campaign-quest-overflow") || !strcmp(type,"--campaign-quest-overflow10")) {
        /* Synthetic current-schema fixture with simultaneous active quests
         * and pending rewards; use the production save encoder and loader. */
        if(!st_test_quest_overflow(&game,(uint8_t)!strcmp(type,"--campaign-quest-overflow10")))return 1;
    } else if (!strcmp(type, "--campaign-quest-wormhole")) {
        /* A revealed moon destination at the exit of a generated directed
         * wormhole. Zero fuel and insufficient fees distinguish map
         * selectability from geometric distance and affordability. */
        uint32_t seed;
        uint8_t i,found=0u;
        for(seed=1u;seed<=1024u && !found;++seed){
            if(!st_game_new(&game,seed,2u))return 1;
            for(i=0u;i<ST_WORMHOLES;i++){
                if(game.galaxy.wormholes[(i+1u)%ST_WORMHOLES]!=ST_EVENT_UTOPIA)continue;
                game.current=game.galaxy.wormholes[i];found=1u;break;
            }
        }
        if(!found)return 1;
        game.campaign.moon_bought=1u;
        game.fuel=0u;game.credits=49u;
        st_game_mark_visited(&game,game.current);st_game_quotes(&game);
        if(!st_map_is_reachable(&game,ST_EVENT_UTOPIA))return 1;
    } else if (!strcmp(type, "--powercut-moon") || !strcmp(type,"--campaign-moon-claim")) {
        /* Isolate the final actual ROM claim, not a synthetic final result.
         * Begin from a valid generated offer and buy the moon via the real API. */
        if(!moon_fixture(&game) || st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        game.current=ST_EVENT_UTOPIA;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_MOON_CLAIM)return 1;
    } else if (!strcmp(type, "--campaign-moon") || !strcmp(type, "--campaign-moon-poor")) {
        if (!moon_fixture(&game)) {
            fputs("Could not generate reachable moon fixture\n", stderr);
            return 1;
        }
        if(!strcmp(type,"--campaign-moon-poor")){
            /* Offer unlocks at 400k net worth, but costs 500k cash. */
            game.credits=450000UL;
            if(st_campaign_event(&game)!=ST_EVENT_MOON_SALE)return 1;
        }
    } else if (!strcmp(type, "--campaign-jarek") || !strcmp(type, "--campaign-jarek-delivery") || !strcmp(type, "--campaign-jarek-no-berth")) {
        game.current=game.campaign_extra.jarek_location;
        if(game.current>=ST_SYSTEMS)return 1;
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(strcmp(type,"--campaign-jarek-no-berth") && st_game_purchase_ship(&game,4u)!=ST_TRADE_OK)return 1;
        if(!strcmp(type,"--campaign-jarek-no-berth") && st_campaign_event(&game)!=ST_EVENT_JAREK_PICKUP)return 1;
        if(!strcmp(type,"--campaign-jarek-delivery")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            game.current=ST_EVENT_DEVIDIA;
            st_game_quotes(&game);
        }
    } else if (!strcmp(type, "--campaign-wild") || !strcmp(type, "--campaign-wild-delivery") || !strcmp(type, "--campaign-wild-unarmed") || !strcmp(type,"--voyage-wild")) {
        if(!st_game_new_commander(&game,83837UL,2u,2u,3u,8u,7u))return 1;
        game.current=game.wild.location;
        if(game.current>=ST_SYSTEMS)return 1;
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK)return 1;
        if(strcmp(type,"--campaign-wild-unarmed") && st_game_buy_equipment(&game,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 1;
        st_game_set_police_score(&game,-6);
        if(st_campaign_event(&game)!=ST_EVENT_WILD_PICKUP)return 1;
        if(!strcmp(type,"--campaign-wild-delivery")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            game.current=ST_EVENT_KRAVAT;
            st_game_quotes(&game);
        }else if(!strcmp(type,"--voyage-wild")){
            /* Accept the passenger legally, then sell the qualifying
             * laser using the actual shop rule before taking the snapshot. */
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            if(st_game_sell_equipment(&game,ST_EQUIP_WEAPON,0u)!=ST_TRADE_OK ||
               st_campaign_wild_armed(&game))return 1;
        }
    } else if (!strcmp(type,"--campaign-medicine-delivery") ||
               !strcmp(type,"--campaign-artifact-delivery")) {
        uint8_t artifact=!strcmp(type,"--campaign-artifact-delivery");
        uint8_t pickup=artifact?ST_EVENT_ARTIFACT_PICKUP:ST_EVENT_MEDICINE_PICKUP;
        uint8_t delivery=artifact?ST_EVENT_ARTIFACT_DELIVERY:ST_EVENT_MEDICINE_DELIVERY;
        uint8_t world,found=0u;
        uint32_t seed;
        /* Start a legal generated offer, accept it via the production
         * rules, then place the fixture at the disclosed delivery world. */
        for(seed=1u;seed<=128u && !found;seed++){
            if(!st_game_new(&game,seed,2u))continue;
            game.credits=20000UL;
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                if(st_campaign_event(&game)==pickup)break;
            }
            if(world==ST_SYSTEMS)continue;
            st_game_mark_visited(&game,game.current);
            st_game_quotes(&game);
            if(st_campaign_accept(&game)!=ST_TRADE_OK)continue;
            if(artifact){
                for(world=0u;world<ST_SYSTEMS;world++){
                    game.current=world;
                    if(st_campaign_event(&game)==delivery)break;
                }
                if(world==ST_SYSTEMS)continue;
            }else game.current=ST_EVENT_JAPORI;
            if(st_campaign_event(&game)==delivery)found=1u;
        }
        if(!found)return 1;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
    } else if (!strcmp(type,"--campaign-medicine-offer") ||
               !strcmp(type,"--campaign-medicine-no-space") ||
               !strcmp(type,"--campaign-artifact-offer")) {
        uint8_t wanted=!strcmp(type,"--campaign-artifact-offer")?ST_EVENT_ARTIFACT_PICKUP:ST_EVENT_MEDICINE_PICKUP;
        uint8_t world,found=0u;
        uint32_t seed;
        for(seed=1u;seed<=128u && !found;seed++){
            if(!st_game_new(&game,seed,2u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                if(st_campaign_event(&game)==wanted){found=1u;break;}
            }
        }
        if(!found)return 1;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        if(!strcmp(type,"--campaign-medicine-no-space")){
            game.cargo[ST_GOOD_WATER]=st_game_cargo_bays(&game);
            game.cost_basis[ST_GOOD_WATER]=10UL*game.cargo[ST_GOOD_WATER];
        }
        if(st_campaign_event(&game)!=wanted)return 1;
    } else if (!strcmp(type,"--campaign-sealed-cargo") ||
               !strcmp(type,"--campaign-sealed-cargo-poor") ||
               !strcmp(type,"--campaign-invasion-offer")) {
        uint8_t wanted=!strcmp(type,"--campaign-invasion-offer")?ST_EVENT_INVASION_WARNING:ST_EVENT_CARGO;
        uint8_t world,found=0u;
        uint32_t seed;
        for(seed=1u;seed<=128u && !found;seed++){
            if(!st_game_new(&game,seed,2u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                if(st_campaign_event(&game)==wanted){found=1u;break;}
            }
        }
        if(!found)return 1;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        if(!strcmp(type,"--campaign-sealed-cargo-poor"))game.credits=999UL;
        if(st_campaign_event(&game)!=wanted)return 1;
    } else if (!strcmp(type, "--campaign-gemulon") ||
               !strcmp(type,"--campaign-gemulon-failed") ||
               !strcmp(type,"--campaign-compactor") ||
               !strcmp(type,"--campaign-compactor-no-slot")) {
        uint32_t seed;
        uint8_t i,failed=!strcmp(type,"--campaign-gemulon-failed");
        uint8_t reward=!strncmp(type,"--campaign-compactor",20u);
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.campaign_extra.invasion_location<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.campaign_extra.invasion_location;
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_INVASION_WARNING ||
           st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        for(i=0u;i<(failed?7u:6u);i++)st_campaign_advance(&game);
        game.current=ST_EVENT_GEMULON;
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=(failed?ST_EVENT_INVASION_FAILED:ST_EVENT_INVASION_RESCUED))return 1;
        if(reward){
            if(st_campaign_accept(&game)!=ST_TRADE_OK ||
               st_campaign_event(&game)!=ST_EVENT_COMPACTOR)return 1;
            if(!strcmp(type,"--campaign-compactor-no-slot")){
                /* Starting Gnat has one gadget slot. Fill it with the
                 * standard extra-bay gadget; reward must not overwrite it. */
                if(!st_shiptypes[game.ship_type].gadget_slots)return 1;
                for(i=0u;i<st_shiptypes[game.ship_type].gadget_slots;i++)game.gadget[i]=0;
            }
            game.fuel=3u;
            st_game_quotes(&game);
        }
    } else if (!strcmp(type,"--campaign-skill-offer") || !strcmp(type,"--campaign-skill-poor") ||
               !strcmp(type,"--campaign-record-offer") || !strcmp(type,"--campaign-record-poor")) {
        uint8_t record=!strncmp(type,"--campaign-record-",18u);
        uint8_t poor=strstr(type,"-poor")!=NULL;
        uint8_t wanted=record?ST_EVENT_ERASE_RECORD:ST_EVENT_SKILL;
        uint8_t world,found=0u;
        uint32_t seed;
        for(seed=1u;seed<=128u && !found;seed++){
            if(!st_game_new(&game,seed,2u))continue;
            game.credits=poor?(record?4999UL:2999UL):20000UL;
            if(record)st_game_set_police_score(&game,-6);
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                if(st_campaign_event(&game)==wanted){found=1u;break;}
            }
        }
        if(!found)return 1;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=wanted)return 1;
    } else if (!strcmp(type, "--campaign-tribbles") || !strcmp(type,"--campaign-tribbles-poor")) {
        game.current=game.cargo_quests.locations[ST_TRIBBLE_OFFER];
        game.credits=!strcmp(type,"--campaign-tribbles-poor")?999UL:2000UL;
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_TRIBBLE_BUY)return 1;
    } else if (!strcmp(type, "--campaign-tribble-sale") ||
               !strcmp(type,"--campaign-tribble-sale-odd") ||
               !strcmp(type,"--campaign-tribble-sale-one") ||
               !strcmp(type,"--campaign-tribble-sale-small")) {
        uint32_t population=!strcmp(type,"--campaign-tribble-sale-odd")?99999UL:
                            !strcmp(type,"--campaign-tribble-sale-one")?1UL:
                            !strcmp(type,"--campaign-tribble-sale-small")?125UL:100000UL;
        game.current=game.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER];
        game.cargo_quests.locations[ST_TRIBBLE_OFFER]=ST_EVENT_NO_LOCATION;
        game.credits=1000UL;
        st_tribbles_set(&game,population);
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_TRIBBLE_SELL)return 1;
    } else if (!strcmp(type, "--campaign-reactor") ||
               !strcmp(type,"--campaign-reactor-with-wild") || !strcmp(type,"--campaign-reactor-no-space")) {
        uint32_t seed;
        uint8_t with_wild=!strcmp(type,"--campaign-reactor-with-wild");
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.cargo_quests.locations[ST_REACTOR_OFFER]<ST_SYSTEMS &&
               (!with_wild || game.wild.location<ST_SYSTEMS))break;
        }
        if(seed>128u)return 1;
        if(with_wild){
            game.current=game.wild.location;game.credits=200000UL;
            game.galaxy.systems[game.current].market.tech=7u;st_game_quotes(&game);
            if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK ||
               st_game_buy_equipment(&game,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 1;
            st_game_set_police_score(&game,-6);
            if(st_campaign_event(&game)!=ST_EVENT_WILD_PICKUP || st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        }
        game.current=game.cargo_quests.locations[ST_REACTOR_OFFER];
        game.police_score=-6;game.reputation=40u;
        st_game_quotes(&game);
        if(!strcmp(type,"--campaign-reactor-no-space")){
            game.cargo[ST_GOOD_WATER]=st_game_cargo_bays(&game);
            game.cost_basis[ST_GOOD_WATER]=10UL*game.cargo[ST_GOOD_WATER];
        }
        if(st_campaign_event(&game)!=ST_EVENT_REACTOR_PICKUP)return 1;
    } else if (!strcmp(type,"--campaign-port-alerts") ||
               !strcmp(type,"--campaign-port-loan") ||
               !strcmp(type,"--campaign-port-last-warp")){
        game.days=5u;game.cargo_quests.reactor=18u;
        game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        game.cargo_quests.notice=ST_CARGO_NOTICE_DANGER;
        game.debt=74999UL;
        if(!strcmp(type,"--campaign-port-alerts")){
            game.debt=ST_MAX_CREDITS;
            game.preferences&=(uint16_t)~ST_PREF_LOAN_REMIND;
            game.experiment_status=ST_EX_FAILED;game.experiment_offer=ST_EVENT_NO_LOCATION;
            game.experiment_news=ST_EX_NEWS_FAILURE;
        }else if(!strcmp(type,"--campaign-port-last-warp")){
            game.cargo_quests.reactor=19u;
            game.cargo_quests.notice=ST_CARGO_NOTICE_NONE;
            game.preferences&=(uint16_t)~ST_PREF_LOAN_REMIND;
        }
    } else if (!strcmp(type, "--campaign-reactor-delivery") ||
               !strcmp(type,"--campaign-morgan-laser") ||
               !strcmp(type,"--campaign-morgan-laser-no-slot")) {
        game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        game.cargo_quests.reactor=5u;
        game.current=ST_REACTOR_NIX;
        game.weapon[0]=-1;
        st_game_quotes(&game);
        if(st_campaign_event(&game)!=ST_EVENT_REACTOR_DELIVER)return 1;
        if(strcmp(type,"--campaign-reactor-delivery")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK ||
               st_campaign_event(&game)!=ST_EVENT_MORGAN_LASER)return 1;
            if(!strcmp(type,"--campaign-morgan-laser-no-slot")){
                uint8_t i;
                if(!st_shiptypes[game.ship_type].weapon_slots)return 1;
                for(i=0u;i<st_shiptypes[game.ship_type].weapon_slots;i++)game.weapon[i]=0;
            }
        }
    } else if (!strncmp(type, "--enc-action-", 13u)) {
        STEncounterSession *s=&game.encounter.session;
        const char *action=type+13u;
        uint8_t kind,direction=ST_ENC_ACTION_IGNORE;
        uint8_t meltdown=(uint8_t)(!strncmp(action,"meltdown-",9u));
        uint8_t pod=(uint8_t)(meltdown && strstr(action,"-pod")!=NULL);
        game.galaxy.systems[game.current].market.politics=12u; /* Blasters illegal, bribe permitted. */
        if(!strcmp(action,"inspect") || !strcmp(action,"bribe") || !strcmp(action,"bribe-poor")){
            kind=ST_ENC_POLICE;
            if(strcmp(action,"inspect")){
                game.cargo[ST_GOOD_BLASTERS]=1u;
                game.cost_basis[ST_GOOD_BLASTERS]=675u;
                if(!strcmp(action,"bribe-poor"))game.credits=99u;
            }
        }else if(!strcmp(action,"inspect-reactor") || !strcmp(action,"customs-reactor")){
            kind=ST_ENC_POLICE;
            game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            game.cargo_quests.reactor=5u;
            if(!strcmp(action,"customs-reactor")){
                game.rare_seen=1u;game.days=11u;
                game.cargo[ST_GOOD_CRYSTALS]=1u;
            }
        }else if(!strcmp(action,"inspect-wild")){
            /* Dubious is still eligible for inspection. Impounding the
             * Blasters shifts the subsequent arrest to a 6% assessment. */
            kind=ST_ENC_POLICE;
            game.ship_type=ST_SHIP_GRASSHOPPER;
            game.hull=st_shiptypes[game.ship_type].hull_strength;
            game.fuel=st_shiptypes[game.ship_type].fuel_tanks;
            game.weapon[0]=1;
            game.wild.location=ST_EVENT_NO_LOCATION;game.wild.status=1u;
            game.credits=1000000UL;
            game.cargo[ST_GOOD_BLASTERS]=1u;
            game.cost_basis[ST_GOOD_BLASTERS]=675u;
            st_game_set_police_score(&game,-5);
            s->police_record=game.police_score;
        }else if(!strcmp(action,"yield")){
            kind=ST_ENC_POLICE;
            st_game_set_police_score(&game,-42);
            s->police_record=game.police_score;
        }else if(!strcmp(action,"artifact")){
            uint8_t world;
            kind=ST_ENC_MANTIS;
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                if(st_campaign_event(&game)==ST_EVENT_ARTIFACT_PICKUP)break;
            }
            if(world==ST_SYSTEMS || st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            st_game_mark_visited(&game,world);st_game_quotes(&game);
        }else if(!strcmp(action,"surrender") || !strcmp(action,"blackmail") || !strcmp(action,"blackmail-poor")){
            kind=ST_ENC_PIRATE;
            if(!strcmp(action,"surrender")){
                game.cargo[ST_GOOD_WATER]=3u;
                game.cost_basis[ST_GOOD_WATER]=90u;
            }else if(!strcmp(action,"blackmail-poor"))game.credits=100u;
        }else if(!strcmp(action,"meltdown-pass") || !strcmp(action,"meltdown-pass-pod")){
            kind=ST_ENC_TRADER;
        }else if(!strcmp(action,"buy") || !strcmp(action,"sell") ||
                 !strcmp(action,"meltdown-buy") || !strcmp(action,"meltdown-buy-pod")){
            kind=ST_ENC_TRADER;
            direction=strcmp(action,"sell") ? ST_ENC_ACTION_BUY : ST_ENC_ACTION_SELL;
            /* Both possible orbital factors clamp these Water quotes to the
             * original 30-credit minimum, independent of the contact hash. */
            game.buy_price[ST_GOOD_WATER]=25u;
            game.sell_price[ST_GOOD_WATER]=25u;
            if(direction==ST_ENC_ACTION_BUY)s->opponent.cargo[ST_GOOD_WATER]=2u;
            else {game.cargo[ST_GOOD_WATER]=2u;game.cost_basis[ST_GOOD_WATER]=50u;}
        }else return 1;
        game.encounter.active=1u;
        game.encounter.kind=s->opponent.kind=kind;
        if(!strcmp(action,"customs-reactor"))game.encounter.kind=ST_ENC_CUSTOMS;
        s->hostile=kind==ST_ENC_PIRATE || kind==ST_ENC_MANTIS || !strcmp(action,"yield");
        s->difficulty=game.difficulty;
        s->opponent.ship.ship_type=kind==ST_ENC_MANTIS?ST_SHIP_MANTIS:ST_SHIP_GNAT;
        s->opponent.ship.hull=s->opponent.ship.max_hull=100u;
        s->player.hull=s->player.max_hull=game.hull;
        memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
        memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
        memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
        if(direction!=ST_ENC_ACTION_IGNORE){
            game.encounter.orbit_offer=st_game_choose_orbit_offer(&game,0u);
            if(game.encounter.orbit_offer!=direction || st_game_encounter_quote(&game,direction,ST_GOOD_WATER)!=30u)return 1;
        }
        if(meltdown){
            STGame trial;
            /* Last contact on an already-departed reactor voyage. The
             * original rules must produce the terminal result, not the
             * fixture writer. Validate a host twin before saving. */
            game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            game.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
            game.cargo_quests.arrival_pending=game.encounter.arrival_pending=1u;
            game.cargo_quests.notice=ST_CARGO_NOTICE_NONE;
            game.services.escape_pod=pod;game.services.insurance=0u;
            trial=game;
            if(direction==ST_ENC_ACTION_BUY){
                if(st_game_encounter_trade_amount(&trial,direction,ST_GOOD_WATER,1u)!=ST_ENC_OUTCOME_TRADED)return 1;
            }else if(st_game_encounter_action(&trial,ST_ENC_ACTION_IGNORE)!=ST_ENC_OUTCOME_ADVANCED)return 1;
            if(trial.encounter.active || trial.cargo_quests.notice!=ST_CARGO_NOTICE_MELTDOWN ||
               (pod?trial.game_over || trial.ship_type!=0u || trial.services.escape_pod:!trial.game_over))return 1;
        }
    } else if (!strcmp(type, "--continuous-attack") || !strcmp(type, "--continuous-flee") ||
               !strcmp(type, "--continuous-low-hull") ||
               !strcmp(type, "--continuous-amber-hull") ||
               !strcmp(type,"--continuous-fast") || !strcmp(type,"--continuous-slow") ||
               !strcmp(type,"--continuous-expected") ||
               !strcmp(type,"--continuous-shield-stop") || !strcmp(type,"--continuous-heavy-stop") ||
               !strcmp(type,"--continuous-shield-only") ||
               !strcmp(type,"--continuous-wreck") || !strcmp(type,"--continuous-wreck-auto") ||
               !strcmp(type,"--continuous-wreck-small") || !strcmp(type,"--continuous-wreck-medium") ||
               !strcmp(type,"--continuous-audio-rescue") || !strcmp(type,"--continuous-audio-defeat") ||
               !strcmp(type,"--continuous-style-beam") || !strcmp(type,"--continuous-style-military") ||
               !strcmp(type,"--continuous-style-morgan") || !strcmp(type,"--continuous-style-wear")) {
        STGame trial;
        STEncounterSession *s=&game.encounter.session;
        uint8_t act=!strcmp(type,"--continuous-flee")?ST_ENC_ACTION_FLEE:ST_ENC_ACTION_ATTACK;
        uint8_t low=(uint8_t)(!strcmp(type,"--continuous-low-hull"));
        uint8_t shield_only=(uint8_t)(!strcmp(type,"--continuous-shield-only"));
        uint8_t fatal=!strcmp(type,"--continuous-audio-rescue")?1u:
                      !strcmp(type,"--continuous-audio-defeat")?2u:0u;
        uint8_t wreck=!strcmp(type,"--continuous-wreck-auto")?2u:!strncmp(type,"--continuous-wreck",18u)?1u:0u;
        uint8_t style=!strcmp(type,"--continuous-style-beam")?1u:!strcmp(type,"--continuous-style-military")?2u:
                      !strcmp(type,"--continuous-style-morgan")?3u:!strcmp(type,"--continuous-style-wear")?4u:0u;
        uint8_t opponent=!strcmp(type,"--continuous-wreck-small")?1u:!strcmp(type,"--continuous-wreck-medium")?5u:8u;
        uint8_t safety=!strcmp(type,"--continuous-shield-stop")?ST_AUTO_PAUSE_SHIELD:
                       !strcmp(type,"--continuous-heavy-stop")?ST_AUTO_PAUSE_HEAVY:0u;
        unsigned seed;
        game.preferences|=ST_PREF_CONTINUOUS;
        if(!strcmp(type,"--continuous-fast"))game.preferences|=ST_PREF_SPEED_FAST;
        if(!strcmp(type,"--continuous-slow"))game.preferences|=ST_PREF_SPEED_SLOW;
        game.encounter.active=1u;game.encounter.kind=ST_ENC_PIRATE;
        s->hostile=1u;s->difficulty=game.difficulty;
        s->opponent.kind=ST_ENC_PIRATE;s->opponent.ship.ship_type=opponent;
        s->opponent.ship.max_hull=st_shiptypes[opponent].hull_strength;
        s->opponent.ship.hull=s->opponent.ship.max_hull;
        s->opponent.ship.ship_size=st_shiptypes[opponent].size;
        s->opponent.ship.pilot=10u;s->opponent.ship.fighter=1u;s->opponent.ship.engineer=1u;
        memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
        memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
        memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
        if(wreck)s->opponent.ship.hull=1u;
        else {s->opponent.ship.shield[0]=2;s->opponent.ship.shield_strength[0]=350u;}
        if(safety || shield_only){
            s->opponent.ship.fighter=7u;
            s->opponent.ship.weapon[0]=safety==ST_AUTO_PAUSE_HEAVY?2:0;
            if(safety==ST_AUTO_PAUSE_SHIELD || shield_only){
                /* Legal one-shield Firefly: full for shield-only impact,
                 * nearly drained for the original safety-pause fixture. */
                game.ship_type=2u;game.shield[0]=0;game.shield_strength[0]=shield_only?100u:4u;
            }
        }
        if(fatal){
            /* Select a legal initial state using the actual combat rules.
             * The cartridge must still execute the terminal round itself. */
            game.hull=1u;
            game.services.escape_pod=(uint8_t)(fatal==1u);
            game.services.insurance=0u;
            s->opponent.ship.fighter=7u;
            s->opponent.ship.weapon[0]=2;
        }
        if(style){
            game.ship_type=2u;game.weapon[0]=style==4u?1u:style;
            s->opponent.ship.fighter=7u;s->opponent.ship.weapon[0]=style==4u?2u:0u;
            if(style==4u){
                game.hull=51u;s->opponent.ship.hull=101u;
                s->opponent.ship.shield[0]=-1;s->opponent.ship.shield_strength[0]=0u;
            }else{
                game.shield[0]=style==3u?0u:style;
                game.shield_strength[0]=style==3u?25u:st_shields[style].power;
            }
        }
        s->player.ship_type=game.ship_type;
        s->player.ship_size=st_shiptypes[game.ship_type].size;
        s->player.max_hull=st_game_hull_max(&game);
        if(low)game.hull=(uint16_t)(s->player.max_hull/4u);
        if(!strcmp(type,"--continuous-amber-hull"))
            game.hull=(uint16_t)(s->player.max_hull*2u/5u);
        s->player.hull=game.hull;
        s->player.pilot=1u;s->player.fighter=5u;s->player.engineer=1u;
        memcpy(s->player.weapon,game.weapon,sizeof(game.weapon));
        memcpy(s->player.shield,game.shield,sizeof(game.shield));
        memcpy(s->player.shield_strength,game.shield_strength,sizeof(game.shield_strength));
        /* Find an actual RNG state where at least six requested actions
         * remain in the same contact. No mocked combat outcome or ROM hook. */
        for(seed=1u;seed<10000u;seed++){
            uint8_t j;
            game.galaxy.rng_state=seed;trial=game;
            if(fatal){
                uint8_t result=st_game_encounter_action(&trial,act);
                if(fatal==1u && result==ST_ENC_OUTCOME_RESCUED &&
                   !trial.encounter.active && !trial.game_over &&
                   !trial.services.escape_pod && trial.ship_type==0u &&
                   trial.credits==500u)break;
                if(fatal==2u && result==ST_ENC_OUTCOME_DESTROYED &&
                   !trial.encounter.active && trial.game_over && !trial.hull)break;
                continue;
            }
            if(wreck){
                /* For the auto case, first miss, then destroy through the
                 * actual privately prepared second round. Require cargo
                 * recovery to keep the original wreck menu open. */
                if(wreck==2u && (st_game_encounter_action(&trial,act)!=ST_ENC_OUTCOME_STILL_FIGHTING ||
                   !st_game_encounter_can_repeat(&trial,act) || st_game_auto_pause(&trial,game.hull,0u)))continue;
                if(st_game_encounter_action(&trial,act)==ST_ENC_OUTCOME_WON &&
                   trial.encounter.active && trial.encounter.session.phase==ST_ENC_WON &&
                   st_game_encounter_wreck_good(&trial)<ST_GOODS)break;
                continue;
            }
            if(style){
                uint16_t charge=st_game_shield_total(&game,0u);
                if(st_game_encounter_action(&trial,act)!=ST_ENC_OUTCOME_STILL_FIGHTING)continue;
                if(style!=4u && (!st_game_encounter_can_repeat(&trial,act) ||
                    st_game_auto_pause(&trial,game.hull,charge)))continue;
                if(style==4u){
                    if(trial.hull>25u && trial.hull<=50u && trial.encounter.session.opponent.ship.hull>50u &&
                       trial.encounter.session.opponent.ship.hull<=100u)break;
                }else if(trial.hull==game.hull && st_game_shield_total(&trial,0u)>0u &&
                    st_game_shield_total(&trial,0u)<charge && trial.encounter.session.opponent.ship.shield_strength[0]<350u)break;
                continue;
            }
            if(shield_only){
                /* A real mutual shield-only exchange, not fabricated FX. */
                if(st_game_encounter_action(&trial,act)==ST_ENC_OUTCOME_STILL_FIGHTING &&
                   st_game_encounter_can_repeat(&trial,act) && !st_game_auto_pause(&trial,game.hull,100u) &&
                   trial.hull==game.hull && st_game_shield_total(&trial,0u)>25u && st_game_shield_total(&trial,0u)<100u &&
                   trial.encounter.session.opponent.ship.hull==s->opponent.ship.hull &&
                   trial.encounter.session.opponent.ship.shield_strength[0]<350u)break;
                continue;
            }
            if(safety){
                uint16_t hull=trial.hull,shield=st_game_shield_total(&trial,0u);
                if(st_game_encounter_action(&trial,act)!=ST_ENC_OUTCOME_STILL_FIGHTING ||
                   !st_game_encounter_can_repeat(&trial,act) ||
                   st_game_auto_pause(&trial,hull,shield))continue;
                hull=trial.hull;shield=st_game_shield_total(&trial,0u);
                if(st_game_encounter_action(&trial,act)==ST_ENC_OUTCOME_STILL_FIGHTING &&
                   st_game_encounter_can_repeat(&trial,act) &&
                   st_game_auto_pause(&trial,hull,shield)==safety)break;
                continue;
            }
            for(j=0u;j<6u;j++){
                if(st_game_encounter_action(&trial,act)!=ST_ENC_OUTCOME_STILL_FIGHTING)break;
                if(st_game_encounter_can_repeat(&trial,act)==low)break;
            }
            if(j==6u)break;
        }
        if(seed==10000u)return 1;
        if(!strcmp(type,"--continuous-expected") &&
           st_game_encounter_action(&game,act)!=ST_ENC_OUTCOME_STILL_FIGHTING)return 1;
    } else if (!strcmp(type, "--boarding-full")) {
        STEncounterSession *s=&game.encounter.session;
        game.cargo[ST_GOOD_FURS]=14u;game.cost_basis[ST_GOOD_FURS]=1400u;
        game.cargo[ST_GOOD_FOOD]=1u;game.cost_basis[ST_GOOD_FOOD]=50u;
        game.encounter.active=1u;game.encounter.kind=ST_ENC_PIRATE;
        s->opponent.kind=ST_ENC_PIRATE;s->opponent.ship.ship_type=ST_SHIP_GNAT;
        s->opponent.ship.max_hull=100u;s->opponent.ship.hull=30u;
        s->hostile=s->opponent_fleeing=s->opponent_surrendered=1u;s->player.hull=game.hull;
        s->opponent.cargo[ST_GOOD_WATER]=4u;
        s->opponent.cargo[ST_GOOD_BLASTERS]=2u;
        memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    } else if (!strcmp(type, "--wreck-jettison")) {
        game.cargo[ST_GOOD_FURS]=15u;
        game.cost_basis[ST_GOOD_FURS]=1500u;
        game.encounter.active=1u;game.encounter.kind=ST_ENC_PIRATE;
        game.encounter.session.phase=ST_ENC_WON;
        game.encounter.session.opponent.kind=ST_ENC_PIRATE;
        game.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
        game.encounter.session.opponent.cargo[ST_GOOD_WATER]=1u;
    } else if (!strcmp(type, "--save-seven-overflow")) {
        /* Codec-only boundary fixture. Include both endpoints, adjacent
         * rows and a long run, all seven canonical overflow entries. */
        static const uint8_t worlds[]={0u,1u,2u,57u,58u,118u,119u};
        uint8_t i,j;
        for(i=0u;i<sizeof(worlds);i++){
            STSystem *world=&game.galaxy.systems[worlds[i]];
            for(j=0u;j<ST_GOODS;j++)
                world->stock[j]=(uint16_t)(256u+i*512u+j*257u);
        }
    } else if (!strcmp(type, "--market-profit-terminal")) {
        /* Synthetic but valid UI boundary: all four shade classes,
         * fractional signs, exact zero, free cargo, empty and unquoted. */
        static const uint8_t owned[ST_GOODS]={2,2,2,2,1,1,1,1,0,1};
        static const uint16_t basis[ST_GOODS]={180,250,199,201,0,100,60,120,0,100};
        uint8_t i;
        game.credits=50000UL;game.debt=100u;
        game.galaxy.systems[game.current].market.status=0u;
        for(i=0;i<ST_GOODS;i++){
            game.buy_price[i]=game.sell_price[i]=(i==ST_GOOD_ROBOTS?0u:100u);
            game.cargo[i]=owned[i];game.cost_basis[i]=basis[i];
        }
        if(st_game_hold(&game)!=13u)return 1;
    } else if (!strcmp(type, "--trade-panel-review")) {
        /* UI-only valid codec fixture: every commodity has a live quote,
         * stock and one owned unit. Both Buy and Sell paths can be read
         * without actually spending anything. No production rule changes. */
        uint8_t i;
        game.credits=50000UL;game.debt=0u;game.leave_empty=0u;
        for(i=0u;i<ST_GOODS;++i){
            game.buy_price[i]=(uint16_t)(32u+23u*i);
            game.sell_price[i]=(uint16_t)(38u+23u*i);
            game.galaxy.systems[game.current].stock[i]=9u+i;
            game.cargo[i]=1u;game.cost_basis[i]=(uint32_t)game.buy_price[i];
        }
        if(st_game_hold(&game)>=st_game_cargo_bays(&game))return 1;
    } else if (!strcmp(type, "--trade-text-large")) {
        /* Codec/UI boundary only: large valid historical basis, exact
         * maximum price, and a capped-credit sale preview with asterisk. */
        game.credits=ST_MAX_CREDITS-12345UL;
        game.cargo[ST_GOOD_WATER]=10u;
        game.cost_basis[ST_GOOD_WATER]=655350UL;
        game.sell_price[ST_GOOD_WATER]=65535u;
    } else if (!strcmp(type, "--compact-stock")) {
        uint8_t next=(uint8_t)((game.current+1u)%ST_SYSTEMS);
        uint8_t other=(uint8_t)((game.current+ST_SYSTEMS-1u)%ST_SYSTEMS);
        /* Save-codec fixture only; no travel or stock regeneration. */
        game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=512u;
        game.galaxy.systems[game.current].countdown=2u;
        game.galaxy.systems[next].stock[ST_GOOD_WATER]=1025u;
        game.galaxy.systems[next].countdown=1u;
        game.galaxy.systems[other].stock[ST_GOOD_FURS]=300u;
        game.galaxy.systems[other].countdown=3u;
        if(!game.buy_price[ST_GOOD_WATER])return 1;
    } else if (!strcmp(type,"--audio-meltdown-quiet") || !strcmp(type,"--audio-meltdown-quiet-pod")) {
        uint8_t pod=(uint8_t)!strcmp(type,"--audio-meltdown-quiet-pod"),found=0u;
        uint32_t seed;
        STGame trial;
        for(seed=1u;seed<=128u && !found;seed++){
            unsigned off;
            if(!st_game_new(&game,seed,2u))continue;
            game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            game.cargo_quests.reactor=19u;
            game.services.escape_pod=pod;game.services.insurance=0u;
            for(off=1u;off<ST_SYSTEMS;off++){
                uint8_t target=(uint8_t)((game.current+off)%ST_SYSTEMS);
                if(!st_map_is_reachable(&game,target))continue;
                trial=game;
                if(st_game_travel(&trial,target)==ST_TRADE_OK && !trial.encounter.active &&
                   trial.cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN &&
                   (pod?(!trial.game_over && trial.ship_type==0u && !trial.services.escape_pod):trial.game_over))
                    found=1u;
                break; /* same first reachable target as ordinary UI */
            }
        }
        if(!found)return 1;
    } else if (!strcmp(type,"--autosave-quiet-voyage") || !strcmp(type,"--autosave-battle") ||
               !strcmp(type,"--audio-first-contact")) {
        /* Choose an actual seeded legal route. Validate its outcome in a
         * host twin, then save either the starting port or pending battle. */
        uint8_t battle=!strcmp(type,"--autosave-battle"),found=0u;
        uint8_t contact=!strcmp(type,"--audio-first-contact");
        uint32_t seed;
        STGame trial;
        for(seed=1u;seed<=128u && !found;seed++){
            unsigned off;
            if(!st_game_new(&game,seed,2u))continue;
            for(off=1u;off<ST_SYSTEMS;off++){
                uint8_t target=(uint8_t)((game.current+off)%ST_SYSTEMS);
                if(!st_map_is_reachable(&game,target))continue;
                trial=game;
                if(st_game_travel(&trial,target)!=ST_TRADE_OK || trial.game_over)continue;
                if(!battle){
                    /* First reachable destination only; controller presses A. */
                    if((trial.encounter.active!=0u)==contact)found=1u;
                    break;
                }
                if(trial.encounter.active && trial.encounter.kind==ST_ENC_PIRATE &&
                   trial.encounter.session.hostile && !trial.encounter.session.opponent_fleeing){
                    STGame step=trial;
                    if(st_game_encounter_action(&step,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING){
                        game=trial;found=1u;break;
                    }
                }
            }
        }
        if(!found)return 1;
    } else if (!strcmp(type, "--smart-service")) {
        uint8_t i,dist=255u;
        STServiceQuote q;
        game.preferences|=ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR;
        game.hull=80u;game.fuel=0u;
        for(i=0u;i<ST_SYSTEMS;i++)if(i!=game.current){
            uint8_t d=st_travel_distance(&game.galaxy.systems[game.current],&game.galaxy.systems[i]);
            if(d<dist)dist=d;
        }
        if(dist>=st_game_fuel_tanks(&game))return 1;
        for(i=0u;i<ST_GOODS;i++)game.galaxy.systems[game.current].stock[i]=0u;
        game.buy_price[ST_GOOD_WATER]=20u;
        game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=20u;
        game.credits=160u+2u*dist;
        st_game_auto_service_quote(&game,&q);
        if(q.fuel!=dist || q.hull || q.fuel_cost!=2u*dist)return 1;
        game.encounter.active=1u;game.encounter.kind=ST_ENC_TRADER;
        game.encounter.session.opponent.kind=ST_ENC_TRADER;
        game.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
        game.encounter.session.opponent.ship.hull=100u;
        game.encounter.arrival_pending=1u;
    } else if (!strcmp(type, "--service-tips")) {
        game.credits=1000u;game.fuel=9u;game.hull=80u;
        /* Two prior successful manual services of each type. */
        game.career_extension[ST_SERVICE_TIP_BYTE]=2u|(2u<<3);
    } else if (!strcmp(type, "--service-rich")) {
        /* Numeric/layout boundary fixture: maximum legal credits with
         * damaged hull and depleted tank, no pending service tip. */
        game.credits=ST_MAX_CREDITS;game.fuel=9u;game.hull=80u;
    } else if (!strcmp(type, "--quick-service")) {
        game.credits=25u;game.fuel=9u;game.hull=80u;
    } else if (!strcmp(type, "--bank-ledger-large")) {
        /* Cross the warp-debt limit and warning colors by actual input;
         * exercise exact max-width cash, loan and unsigned fees. */
        game.credits=ST_MAX_CREDITS;
        game.debt=100001UL;
        game.services.fees_paid=UINT32_MAX;
    } else if (!strcmp(type, "--market-packet-large")) {
        /* Full-width market display fixture; only the current world's
         * stock needs a sparse high-byte row. Preserve legal cargo basis. */
        game.credits=ST_MAX_CREDITS;
        game.cargo[ST_GOOD_WATER]=2u;
        game.cost_basis[ST_GOOD_WATER]=131070UL;
        game.buy_price[ST_GOOD_WATER]=65535u;
        game.sell_price[ST_GOOD_WATER]=65535u;
        game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=65535u;
        game.galaxy.systems[game.current].stock[ST_GOOD_FURS]=9999u;
    } else if (!strcmp(type, "--market-local-event") || !strcmp(type, "--market-sell-event")) {
        /* A crop failure, with either two Food quotes or only a sale
         * quote to exercise the event marker changing with the tab. */
        game.galaxy.systems[game.current].market.status=ST_STATUS_CROP_FAILURE;
        game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=20u;
        game.galaxy.systems[game.current].stock[ST_GOOD_FOOD]=3u;
        game.buy_price[ST_GOOD_WATER]=2u;game.sell_price[ST_GOOD_WATER]=1u;
        game.buy_price[ST_GOOD_FOOD]=301u;game.sell_price[ST_GOOD_FOOD]=300u;
        if(!strcmp(type,"--market-sell-event"))game.buy_price[ST_GOOD_FOOD]=0u;
    } else if (!strcmp(type, "--sale-preview")) {
        game.credits=1000u;
        game.cargo[ST_GOOD_WATER]=7u;game.cost_basis[ST_GOOD_WATER]=103u;
        game.cargo[ST_GOOD_FURS]=2u;game.cost_basis[ST_GOOD_FURS]=201u;
        game.sell_price[ST_GOOD_WATER]=21u;game.sell_price[ST_GOOD_FURS]=40u;
    } else if (!strcmp(type, "--market-restrictions")) {
        game.credits=1000u;
        game.leave_empty=14u;
        game.cargo[ST_GOOD_WATER]=1u;game.cost_basis[ST_GOOD_WATER]=10u;
        game.buy_price[ST_GOOD_WATER]=10u;
        game.buy_price[ST_GOOD_FURS]=10u;
        game.buy_price[ST_GOOD_FOOD]=0u;
        game.buy_price[ST_GOOD_ORE]=2000u;
        game.sell_price[ST_GOOD_WATER]=9u;
        game.sell_price[ST_GOOD_FURS]=9u;
        game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=20u;
        game.galaxy.systems[game.current].stock[ST_GOOD_FURS]=0u;
        game.galaxy.systems[game.current].stock[ST_GOOD_ORE]=5u;
    } else if (!strcmp(type,"--local-dense-110") || !strcmp(type,"--local-dense-132")) {
        /* Actual generated galaxies found by the host density audit.
         * Both use the real 20pc Flea, with no incompatible equipment.
         * The second fixture exposes the same three quests as Navigator. */
        uint8_t tracked=(uint8_t)!strcmp(type,"--local-dense-132");
        if(!st_game_new(&game,tracked?75UL:1UL,2u))return 1;
        game.current=tracked?9u:58u;
        game.ship_type=0u; /* Flea */
        memset(game.weapon,-1,sizeof(game.weapon));
        game.hull=st_game_hull_max(&game);
        game.fuel=st_game_fuel_tanks(&game);
        if(tracked){
            game.campaign.moon_bought=1u;game.campaign.medicine=1u;
            game.experiment_status=1u;game.experiment_offer=ST_EVENT_NO_LOCATION;
        }
        st_game_mark_visited(&game,game.current);st_game_quotes(&game);
    } else if (!strcmp(type, "--map-header-width")) {
        uint32_t seed;
        uint8_t home,found=0u,bits[ST_MAP_REACHABLE_BYTES];
        /* The longest ordinary name is not a trackable quest. Use it as
         * the current port and a real seven-character disclosed goal at
         * a three-digit distance. Keep the generated geometry intact. */
        for(home=0u;home<ST_SYSTEMS;home++)
            if(!strcmp(st_system_names[home],"Tarchannen"))break;
        if(home>=ST_SYSTEMS)return 1;
        for(seed=1UL;seed<2000UL && !found;++seed){
            if(!st_game_new(&game,seed,2u))continue;
            if(st_travel_distance(&game.galaxy.systems[home],
                                  &game.galaxy.systems[ST_EVENT_GEMULON])<100u)continue;
            game.current=home;
            if(!st_map_reachable_set(&game,bits))continue;
            found=1u;
        }
        if(!found)return 1;
        game.campaign_extra.invasion=1u;
        game.campaign_extra.invasion_location=ST_EVENT_NO_LOCATION;
        st_game_mark_visited(&game,home);st_game_quotes(&game);
    } else if (!strcmp(type, "--quest-navigator") || !strcmp(type, "--local-trade-chart") ||
               !strcmp(type, "--local-low-fuel-quest") || !strcmp(type, "--local-edge-quest")) {
        uint32_t seed;
        uint8_t home,found=0u;
        for(seed=1UL;seed<2000UL && !found;++seed){
            if(!st_game_new(&game,seed,2u))return 1;
            for(home=0u;home<ST_SYSTEMS;home++){
                const STSystem *s=&game.galaxy.systems[home],*d=&game.galaxy.systems[ST_EX_DALED];
                game.current=home;
                if(st_map_is_reachable(&game,ST_EVENT_UTOPIA) &&
                   st_map_is_reachable(&game,ST_EVENT_JAPORI) &&
                   home!=ST_EX_DALED && !st_map_is_reachable(&game,ST_EX_DALED) &&
                   (st_map_column(s)!=st_map_column(d) || st_map_row(s)!=st_map_row(d))){
                    found=1u;break;
                }
            }
        }
        if(!found)return 1;
        /* Identical generated geometry for the normal-trading comparison,
         * but do not activate quests merely to draw the chart. */
        if(strcmp(type,"--local-trade-chart")){
            game.campaign.moon_bought=1u;game.campaign.medicine=1u;
            game.experiment_status=1u;game.experiment_offer=ST_EVENT_NO_LOCATION;
            /* Retain the exact same generated galaxy and full tank
             * capacity; only current fuel differs in this comparison. */
            if(!strcmp(type,"--local-low-fuel-quest"))game.fuel=8u;
            if(!strcmp(type,"--local-edge-quest"))game.fuel=12u;
        }
        st_game_mark_visited(&game,game.current);st_game_quotes(&game);
    } else if (!strcmp(type, "--voyage-fee-preview") ||
               !strcmp(type, "--voyage-fee-blocked") || !strcmp(type, "--voyage-debt-blocked") ||
               !strcmp(type,"--voyage-large-balance")) {
        game.current=game.galaxy.wormholes[0];game.fuel=0u;
        game.credits=!strcmp(type,"--voyage-large-balance")?ST_MAX_CREDITS:
            !strcmp(type,"--voyage-fee-blocked")?49u:56u;
        game.debt=!strcmp(type,"--voyage-large-balance")?ST_BANK_MAX_DEBT_FOR_TRAVEL:
            !strcmp(type,"--voyage-debt-blocked")?100001u:100u;
        st_game_mark_visited(&game,game.current);st_game_quotes(&game);
    } else if (!strcmp(type, "--average-resource")) {
        /* All target systems have already been visited in this UI fixture.
         * Exercise the longest label with the real 20-column font. */
        uint8_t world;
        for(world=0u;world<ST_SYSTEMS;world++){
            st_game_mark_visited(&game,world);
            game.galaxy.systems[world].market.resource=4u;
        }
        game.cargo[ST_GOOD_WATER]=3u;
        game.cost_basis[ST_GOOD_WATER]=30u;
        game.leave_empty=2u;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--market-unquoted-good")) {
        /* Arrive at a low-tech port carrying one quoted and one unquoted good. */
        game.galaxy.systems[game.current].market.tech = st_goods[ST_GOOD_ROBOTS].tech_usage - 1u;
        st_game_quotes(&game);
        game.cargo[ST_GOOD_WATER] = 1u;
        game.cargo[ST_GOOD_ROBOTS] = 1u;
        game.cost_basis[ST_GOOD_WATER] = st_goods[ST_GOOD_WATER].low_tech_price;
        game.cost_basis[ST_GOOD_ROBOTS] = st_goods[ST_GOOD_ROBOTS].low_tech_price;
    } else {
        fputs("Unknown career fixture\n", stderr);
        return 1;
    }
    memset(sram, 0, ST_SAVE_RAM_BANK_BYTES);
    st_save_store_profile_slots(sram, &game, &scores);
    if(!strcmp(type,"--semantic-recovery") ||
       !strcmp(type,"--semantic-market-recovery") ||
       !strcmp(type,"--semantic-wormhole-recovery") ||
       !strcmp(type,"--semantic-cargo-recovery") ||
       !strcmp(type,"--semantic-basis-recovery")){
        if(!strcmp(type,"--semantic-recovery"))game.current=ST_SYSTEMS;
        else if(!strcmp(type,"--semantic-market-recovery"))
            game.galaxy.systems[(game.current+1u)%ST_SYSTEMS].market.politics=ST_POLITICS;
        else if(!strcmp(type,"--semantic-wormhole-recovery"))
            game.galaxy.wormholes[ST_WORMHOLES-1u]=ST_SYSTEMS;
        else if(!strcmp(type,"--semantic-cargo-recovery")){
            game.cargo[0]=UINT16_MAX;game.cargo[1]=1u;
        }else{
            game.cargo[0]=1u;game.cost_basis[0]=UINT32_MAX;
        }
        game.credits=9999u;
        st_save_store_slots(sram,&game);
        if(!st_save_slot_valid(sram+ST_SAVE_SLOT_BYTES,0) ||
           st_save_load_slots(&game,sram))return 1;
    }
    if(!strncmp(type,"--continuous-",13u) || !strncmp(type,"--local-dense-",14u) ||
       !strncmp(type,"--ship-transfer-",16u)){
        STGame restored;
        if(!st_save_load_slots(&restored,sram) ||
           (!strncmp(type,"--ship-transfer-",16u) && memcmp(&game,&restored,sizeof(game)))){
            fputs("Fixture failed production decoder\n",stderr);return 1;
        }
    }
    /* Fixtures populate career 1 and emit a full cartridge image.
     * The planner's input remains a single bank from the live emulator. */
    if(fwrite(sram,1,ST_SAVE_RAM_BANK_BYTES,stdout)!=ST_SAVE_RAM_BANK_BYTES)return 1;
    memset(sram,0,ST_SAVE_RAM_BANK_BYTES);
    for(unsigned bank=1u;bank<ST_SAVE_RAM_BANKS;bank++)
        if(fwrite(sram,1,ST_SAVE_RAM_BANK_BYTES,stdout)!=ST_SAVE_RAM_BANK_BYTES)return 1;
    return 0;
}

/* Test-only route search. Read the real generated galaxy, not fixture
 * coordinates. Each later hop assumes refueling via the real shipyard. */
static uint8_t reachable_from(const STGame *g,uint8_t from,uint8_t to){
    return from!=to && (st_is_wormhole_route(&g->galaxy,from,to) ||
        st_within_travel_range(&g->galaxy.systems[from],&g->galaxy.systems[to],
            from==g->current?g->fuel:st_game_fuel_tanks(g)));
}
static uint8_t moon_route(const STGame *g,STTestTradeRoute *route){
    uint8_t queue[ST_SYSTEMS],first[ST_SYSTEMS],target[ST_SYSTEMS]={0};
    uint8_t head=0u,tail=0u,i,j,changed;
    /* Find all worlds from which the one-way travel graph reaches Utopia.
     * Do not buy a moon on an island that cannot reach the ending. */
    target[ST_EVENT_UTOPIA]=1u;
    do{
        changed=0u;
        for(i=0u;i<ST_SYSTEMS;i++)if(!target[i])
            for(j=0u;j<ST_SYSTEMS;j++)if(target[j] && reachable_from(g,i,j)){
                target[i]=changed=1u;break;
            }
    }while(changed);
    if(!g->campaign.moon_bought){
        uint8_t goals[ST_SYSTEMS]={0};
        for(i=0u;i<4u;i++){
            j=g->campaign.locations[i];
            if(j<ST_SYSTEMS && target[j])goals[j]=1u;
        }
        memcpy(target,goals,sizeof(target));
    }else{
        memset(target,0,sizeof(target));target[ST_EVENT_UTOPIA]=1u;
    }
    memset(first,ST_SYSTEMS,sizeof(first));
    first[g->current]=g->current;queue[tail++]=g->current;
    while(head<tail){
        i=queue[head++];
        if(target[i]){
            route->destination=first[i];
            route->good=ST_GOODS;
            route->credits=g->credits;
            return 1u;
        }
        for(j=0u;j<ST_SYSTEMS;j++)if(first[j]==ST_SYSTEMS && reachable_from(g,i,j)){
            first[j]=i==g->current?j:first[i];queue[tail++]=j;
        }
    }
    return 0u;
}
int main(int argc, char *argv[]) {
    uint8_t sram[ST_SAVE_RAM_BANK_BYTES];
    STGame game;
    STTestTradeRoute route;
    unsigned offset, index = 0, count = 0;
    uint16_t endian = 1;
    if (*(const uint8_t *)&endian != 1) {
        fputs("Career planner requires a little-endian host\n", stderr);
        return 1;
    }
    { int result=st_test_terminal_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_initial_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_orbital_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_average_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_title_captain_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_departure_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_quest_navigator_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_equipment_manage_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_service_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_campaign_availability_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_encounter_guidance_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_voyage_risk_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_ship_disclosure_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_mercenary_preview_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_bounty_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_tracked_names_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_commerce_command(argc,argv);if(result>=0)return result; }
    uint8_t earn_moon=(uint8_t)(argc==2 && !strcmp(argv[1],"--earn-moon"));
    uint8_t navigate_moon=(uint8_t)(argc==2 && !strcmp(argv[1],"--moon-route"));
    uint8_t read_progress=(uint8_t)(argc==2 && !strcmp(argv[1],"--profile-progress"));
    uint8_t read_stock=(uint8_t)(argc==2 && !strcmp(argv[1],"--stock-snapshot"));
    uint8_t quest_coordinates=(uint8_t)(argc==2 && !strcmp(argv[1],"--quest-coordinates"));
    uint8_t local_coordinates=(uint8_t)(argc==2 && !strcmp(argv[1],"--local-coordinates"));
    uint8_t map_tech=(uint8_t)(argc==2 && !strcmp(argv[1],"--map-tech"));
    uint8_t map_layout=(uint8_t)(argc==2 && !strcmp(argv[1],"--map-layout"));
    uint8_t arrival_layout=(uint8_t)(argc==2 && !strcmp(argv[1],"--arrival-art-layout"));
    uint8_t quest_purchase=(uint8_t)(argc==2 && !strcmp(argv[1],"--quest-purchase-state"));
    uint8_t quest_accept=(uint8_t)(argc==2 && !strcmp(argv[1],"--quest-expected-accept"));
    uint8_t quest_save=(uint8_t)(argc==2 && !strcmp(argv[1],"--quest-expected-save"));
    uint8_t ship_transfer=(uint8_t)(argc==2 && !strcmp(argv[1],"--ship-transfer-state"));
    if (argc == 2 && !earn_moon && !navigate_moon && !read_progress && !read_stock && !map_layout && !map_tech && !quest_coordinates && !arrival_layout && !local_coordinates && !quest_purchase && !quest_accept && !quest_save && !ship_transfer)
        return write_fixture(argv[1], sram);
    if ((argc != 1 && argc != 2) || fread(sram, 1, sizeof(sram), stdin) != sizeof(sram) ||
        !st_save_load_slots(&game, sram)) {
        fputs("Could not load the cartridge snapshot with the packed Game Boy layout\n", stderr);
        return 1;
    }
    if(ship_transfer){st_test_ship_transfer_state(&game);return 0;}
    if(quest_save){
        if(st_campaign_event(&game)==ST_EVENT_MOON_CLAIM){
            STHighScores scores;
            if(!st_save_load_scores_slots(&scores,sram) ||
               !st_career_finish(&game,&scores,ST_CAREER_CHARTERED))return 1;
            st_save_store_profile_slots(sram,&game,&scores);
        }else{
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            st_save_store_slots(sram,&game);
        }
        return fwrite(sram,1,sizeof(sram),stdout)==sizeof(sram)?0:1;
    }
    if(quest_purchase || quest_accept){
        if(quest_accept && st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        printf("%lu %d %u %u %u %u %lu %lu %u %u %u %u %u %u %u %u %u %u %u %u %u %u %d %u %u %u %u %u %d %u %u %u %u %u %u %u %u\n",
            (unsigned long)game.credits,(int)game.police_score,
            (unsigned)game.commander_pilot,(unsigned)game.commander_fighter,
            (unsigned)game.commander_trader,(unsigned)game.commander_engineer,
            (unsigned long)st_tribbles(&game),(unsigned long)game.galaxy.rng_state,
            (unsigned)st_campaign_event(&game),
            (unsigned)game.campaign_extra.jarek,
            (unsigned)game.campaign.medicine,
            (unsigned)game.campaign.artifact,
            (unsigned)game.trader_skill,
            (unsigned)game.campaign_extra.invasion,
            (unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game),
            (unsigned)game.galaxy.systems[ST_EVENT_GEMULON].market.tech,
            (unsigned)game.galaxy.systems[ST_EVENT_GEMULON].market.politics,
            (unsigned)game.wild.status,(unsigned)game.wild.zeethibal[0],
            (unsigned)game.wild.zeethibal[1],(unsigned)game.cargo_quests.reactor,
            (int)game.weapon[0],(unsigned)st_game_cargo_bays(&game),
            (unsigned)game.monster_status,(unsigned)game.dragonfly_status,
            (unsigned)game.scarab_status,(unsigned)st_boss_monster_hull(&game),
            (int)game.shield[0],(unsigned)game.shield_strength[0],
            (unsigned)game.hull,(unsigned)st_game_hull_max(&game),
            (unsigned)game.lottery_location,(unsigned)game.experiment_status,
            (unsigned)game.rip_probability,(unsigned)game.experiment_news,(unsigned)game.game_over);
        return 0;
    }
    if(read_stock){
        unsigned i,j;
        printf("%u\n",(unsigned)game.current);
        for(i=0u;i<ST_SYSTEMS;i++){
            for(j=0u;j<ST_GOODS;j++)
                printf("%s%u",j?" ":"",(unsigned)game.galaxy.systems[i].stock[j]);
            putchar('\n');
        }
        return 0;
    }
    if(local_coordinates){
        const STSystem *home=&game.galaxy.systems[game.current];
        printf("HOME %s %u %u %u %u\n",st_system_names[game.current],(unsigned)home->x,(unsigned)home->y,(unsigned)game.fuel,(unsigned)st_game_fuel_tanks(&game));
        for(offset=0;offset<ST_SYSTEMS;offset++){
            const STSystem *s=&game.galaxy.systems[offset];
            printf("%s %u %u %u %u %s\n",st_system_names[offset],(unsigned)s->x,(unsigned)s->y,
                (unsigned)st_map_is_reachable(&game,(uint8_t)offset),(unsigned)s->market.tech,
                st_politics[s->market.politics].name);
        }
        return 0;
    }
    if(quest_coordinates){
        uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(&game,worlds),i;
        printf("HOME %u %u\n",(unsigned)game.galaxy.systems[game.current].x,(unsigned)game.galaxy.systems[game.current].y);
        for(i=0u;i<n;i++){
            const STSystem *s=&game.galaxy.systems[worlds[i]];
            printf("%s %u %u\n",st_system_names[worlds[i]],(unsigned)s->x,(unsigned)s->y);
        }
        return 0;
    }
    if(arrival_layout){
        for(offset=0;offset<ST_SYSTEMS;offset++){
            const STWorldMarket *m=&game.galaxy.systems[offset].market;
            printf("%s %u %u %u\n",st_system_names[offset],
                (unsigned)m->tech,(unsigned)m->politics,
                (unsigned)st_map_is_reachable(&game,(uint8_t)offset));
        }
        return 0;
    }
    if(map_tech){
        for(offset=0;offset<ST_SYSTEMS;offset++){
            const STSystem *s=&game.galaxy.systems[offset];
            printf("%s %u %u %u %u\n",st_system_names[offset],
                (unsigned)st_map_column(s),(unsigned)st_map_row(s),
                (unsigned)st_map_is_reachable(&game,(uint8_t)offset),
                (unsigned)s->market.tech);
        }
        return 0;
    }
    if(map_layout){
        /* Read-only reference for controller chart tests. Projection and
         * directed reachability are checked independently in host suites. */
        for(offset=0;offset<ST_SYSTEMS;++offset){
            const STSystem *system=&game.galaxy.systems[offset];
            printf("%s %u %u %u %u\n",st_system_names[offset],
                (unsigned)st_map_column(system),(unsigned)st_map_row(system),
                (unsigned)st_map_is_reachable(&game,(uint8_t)offset),
                (unsigned)st_is_wormhole_route(&game.galaxy,game.current,(uint8_t)offset));
        }
        return 0;
    }
    if(read_progress){
        STProfileProgress progress;
        STLegacyEntry entry;
        if(!st_save_load_progress_slots(&progress,sram))return 1;
        printf("%u %u %u %u %u\n",(unsigned)progress.completed,(unsigned)progress.endings,
            (unsigned)progress.unlock_flags,(unsigned)progress.moon_victories,(unsigned)progress.legacy_count);
        if(progress.legacy_count){
            if(!st_save_load_legacy_entry(&entry,sram,0u))return 1;
            printf("%u %u %u %u %u\n%s\n",(unsigned)entry.ending,(unsigned)entry.world,
                (unsigned)entry.days,(unsigned)entry.career_sequence,(unsigned)entry.achievements,entry.name);
        }else puts("EMPTY");
        return 0;
    }
    printf("%lu %u %u\n%s\n", (unsigned long)game.credits, (unsigned)game.days,
           (unsigned)ST_GOODS, st_system_names[game.current]);
    if(navigate_moon){
        if(!moon_route(&game,&route)){
            fputs("No reachable moon offer and Utopia route\n",stderr);return 1;
        }
        if(route.destination==game.current){
            uint8_t event=st_campaign_event(&game);
            if(event==ST_EVENT_MOON_SALE)puts("BUY MOON");
            else if(event==ST_EVENT_MOON_CLAIM)puts("CLAIM MOON");
            else return 1;
            return 0;
        }
    }else{
        if(game.credits>=(earn_moon?550000UL:ST_TEST_RETIREMENT_TARGET))return 0;
        if(!st_test_plan_trade(&game,&route)){
            fputs("No viable trading route from the saved game\n",stderr);return 1;
        }
    }
    /* The map orders reachable worlds after the current world, then wraps. */
    for (offset = 1; offset < ST_SYSTEMS; offset++) {
        uint8_t destination = (uint8_t)((game.current + offset) % ST_SYSTEMS);
        if (!st_map_is_reachable(&game, destination))
            continue;
        if (destination == route.destination)
            index = count;
        count++;
    }
    printf("%u %u %u %lu\n%s\n", (unsigned)route.good, index, count,
           (unsigned long)route.credits, st_system_names[route.destination]);
    return 0;
}
