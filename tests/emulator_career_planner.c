/* Read a Game Boy cartridge snapshot and choose a route for a PyBoy test.
 * Build with a little-endian host compiler and -fpack-struct=1 to match
 * SDCC's byte-aligned STGame. The production decoder checks the payload
 * size, CRC, and key state fields before the planner uses the snapshot.
 */
#include "career.h"
#include "campaign.h"
#include "boss_quests.h"
#include "experiment.h"
#include "rare_encounters.h"
#include "cargo_quests.h"
#include "career_route.h"
#include "crew.h"
#include "map_projection.h"
#include "save_codec.h"
#include <stdio.h>
#include <string.h>

/* Construct actual v7 bytes for preview migration tests, rather than a
 * v8 save with legacy-looking fields. Preserve the original trailer offsets. */
static uint16_t crc16(uint16_t crc,const uint8_t *p,size_t n){
    while(n--){
        uint8_t bit;
        crc^=(uint16_t)*p++<<8;
        for(bit=0;bit<8u;bit++)
            crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    return crc;
}
static void downgrade_v7(uint8_t *ram){
    uint16_t crc;
    ram[4]=ST_SAVE_SERVICES_VERSION;
    crc=crc16(0xffffu,ram+4u,8u);
    crc=crc16(crc,ram+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    ram[12]=(uint8_t)crc;ram[13]=(uint8_t)(crc>>8);
    crc=crc16(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES,ST_SAVE_SCORE_BYTES);
    crc=crc16(crc,ram+ST_SAVE_SERVICES_OFFSET,ST_SAVE_SERVICE_BYTES);
    ram[14]=(uint8_t)crc;ram[15]=(uint8_t)(crc>>8);
    memset(ram+ST_SAVE_CAMPAIGN_OFFSET,0,2u*ST_SAVE_CAMPAIGN_BYTES);
}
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
    if (!st_game_new(&game, 83837UL, 2u)) {
        fputs("Could not create fixture career\n", stderr);
        return 1;
    }
    st_scores_clear(&scores);
    if (!strcmp(type, "--preview-charter")) {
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
    } else if (!strcmp(type, "--named-crew")) {
        game.current=game.mercenaries.home[0];
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK)return 1;
    } else if (!strcmp(type,"--campaign-monster-offer")) {
        game.current=game.monster_offer;
        st_game_quotes(&game);
    } else if (!strcmp(type,"--campaign-monster-fight") || !strcmp(type,"--campaign-dragonfly-fight")) {
        uint8_t i;
        uint32_t seed;
        STGame trial;
        uint8_t monster=!strcmp(type,"--campaign-monster-fight");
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
    } else if (!strcmp(type,"--campaign-dragonfly-clue")) {
        game.current=ST_BOSS_BARATAS;
        game.dragonfly_offer=ST_EVENT_NO_LOCATION;
        game.dragonfly_status=1u;st_game_quotes(&game);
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
        game.rare_seen=(uint8_t)(1u<<(kind-ST_ENC_MARIE));
        game.encounter.active=1u;game.encounter.kind=kind;
        s->opponent.kind=kind;s->opponent.ship.ship_type=kind==ST_ENC_BOTTLE_GOOD?14u:9u;
        s->opponent.ship.hull=s->opponent.ship.max_hull=kind==ST_ENC_BOTTLE_GOOD?10u:200u;
        s->player.hull=s->player.max_hull=game.hull;s->player.ship_type=game.ship_type;
        if(kind==ST_ENC_MARIE)s->opponent.cargo[ST_GOOD_CRYSTALS]=5u;
    } else if (!strcmp(type, "--campaign-experiment") || !strcmp(type, "--campaign-experiment-reward")) {
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,0u) && game.experiment_offer<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.experiment_offer;
        if(!strcmp(type,"--campaign-experiment-reward")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            game.current=ST_EX_DALED;game.fuel=0u;
        }
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-scarab-reward")) {
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.scarab_exit<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.scarab_exit;game.scarab_offer=ST_EVENT_NO_LOCATION;
        game.scarab_status=ST_SCARAB_KILLED;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-lottery")) {
        uint32_t seed;
        for(seed=1;seed<=128u;seed++){
            if(st_game_new(&game,seed,1u) && st_campaign_event(&game)==ST_EVENT_LOTTERY)break;
        }
        if(seed>128u){fputs("Could not generate lottery fixture\n", stderr);return 1;}
    } else if (!strcmp(type, "--campaign-moon")) {
        if (!moon_fixture(&game)) {
            fputs("Could not generate reachable moon fixture\n", stderr);
            return 1;
        }
    } else if (!strcmp(type, "--campaign-jarek") || !strcmp(type, "--campaign-jarek-delivery")) {
        game.current=game.campaign_extra.jarek_location;
        if(game.current>=ST_SYSTEMS)return 1;
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK)return 1;
        if(!strcmp(type,"--campaign-jarek-delivery")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            game.current=ST_EVENT_DEVIDIA;
            st_game_quotes(&game);
        }
    } else if (!strcmp(type, "--campaign-wild") || !strcmp(type, "--campaign-wild-delivery")) {
        if(!st_game_new_commander(&game,83837UL,2u,2u,3u,8u,7u))return 1;
        game.current=game.wild.location;
        if(game.current>=ST_SYSTEMS)return 1;
        game.credits=200000UL;
        game.galaxy.systems[game.current].market.tech=7u;
        st_game_quotes(&game);
        if(st_game_purchase_ship(&game,4u)!=ST_TRADE_OK ||
           st_game_buy_equipment(&game,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 1;
        st_game_set_police_score(&game,-6);
        if(!strcmp(type,"--campaign-wild-delivery")){
            if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
            game.current=ST_EVENT_KRAVAT;
            st_game_quotes(&game);
        }
    } else if (!strcmp(type, "--campaign-gemulon")) {
        uint32_t seed;
        uint8_t i;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.campaign_extra.invasion_location<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.campaign_extra.invasion_location;
        st_game_quotes(&game);
        if(st_campaign_accept(&game)!=ST_TRADE_OK)return 1;
        for(i=0u;i<6u;i++)st_campaign_advance(&game);
        game.current=ST_EVENT_GEMULON;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-tribbles")) {
        game.current=game.cargo_quests.locations[ST_TRIBBLE_OFFER];
        game.credits=2000u;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-tribble-sale")) {
        game.current=game.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER];
        game.cargo_quests.locations[ST_TRIBBLE_OFFER]=ST_EVENT_NO_LOCATION;
        st_tribbles_set(&game,100000UL);
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-reactor")) {
        uint32_t seed;
        for(seed=1u;seed<=128u;seed++){
            if(st_game_new(&game,seed,2u) && game.cargo_quests.locations[ST_REACTOR_OFFER]<ST_SYSTEMS)break;
        }
        if(seed>128u)return 1;
        game.current=game.cargo_quests.locations[ST_REACTOR_OFFER];
        game.police_score=-6;game.reputation=40u;
        st_game_quotes(&game);
    } else if (!strcmp(type, "--campaign-reactor-delivery")) {
        game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        game.cargo_quests.reactor=5u;
        game.current=ST_REACTOR_NIX;
        game.weapon[0]=-1;
        st_game_quotes(&game);
    } else if (!strncmp(type, "--enc-action-", 13u)) {
        STEncounterSession *s=&game.encounter.session;
        const char *action=type+13u;
        uint8_t kind,direction=ST_ENC_ACTION_IGNORE;
        uint16_t day;
        game.galaxy.systems[game.current].market.politics=12u; /* Blasters illegal, bribe permitted. */
        game.encounter.active=1u;
        if(!strcmp(action,"inspect") || !strcmp(action,"bribe") || !strcmp(action,"bribe-poor")){
            kind=ST_ENC_POLICE;
            if(strcmp(action,"inspect")){
                game.cargo[ST_GOOD_BLASTERS]=1u;
                game.cost_basis[ST_GOOD_BLASTERS]=675u;
                if(!strcmp(action,"bribe-poor"))game.credits=99u;
            }
        }else if(!strcmp(action,"surrender") || !strcmp(action,"blackmail") || !strcmp(action,"blackmail-poor")){
            kind=ST_ENC_PIRATE;
            if(!strcmp(action,"surrender")){
                game.cargo[ST_GOOD_WATER]=3u;
                game.cost_basis[ST_GOOD_WATER]=90u;
            }else if(!strcmp(action,"blackmail-poor"))game.credits=100u;
        }else if(!strcmp(action,"buy") || !strcmp(action,"sell")){
            kind=ST_ENC_TRADER;
            direction=!strcmp(action,"buy") ? ST_ENC_ACTION_BUY : ST_ENC_ACTION_SELL;
            /* Both possible orbital factors clamp these Water quotes to the
             * original 30-credit minimum, independent of the contact hash. */
            game.buy_price[ST_GOOD_WATER]=25u;
            game.sell_price[ST_GOOD_WATER]=25u;
            if(direction==ST_ENC_ACTION_BUY)s->opponent.cargo[ST_GOOD_WATER]=2u;
            else {game.cargo[ST_GOOD_WATER]=2u;game.cost_basis[ST_GOOD_WATER]=50u;}
        }else return 1;
        game.encounter.kind=s->opponent.kind=kind;
        s->hostile=kind==ST_ENC_PIRATE;
        s->difficulty=game.difficulty;
        s->opponent.ship.ship_type=ST_SHIP_GNAT;
        s->opponent.ship.hull=s->opponent.ship.max_hull=100u;
        s->player.hull=s->player.max_hull=game.hull;
        memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
        memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
        memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
        if(direction!=ST_ENC_ACTION_IGNORE){
            for(day=0u;day<1000u;day++){
                game.days=day;
                if(st_game_encounter_trade_direction(&game)==direction)break;
            }
            if(day==1000u || st_game_encounter_quote(&game,direction,ST_GOOD_WATER)!=30u)return 1;
        }
    } else if (!strcmp(type, "--boarding-full")) {
        STEncounterSession *s=&game.encounter.session;
        game.cargo[ST_GOOD_FURS]=15u;game.cost_basis[ST_GOOD_FURS]=1500u;
        game.encounter.active=1u;game.encounter.kind=ST_ENC_PIRATE;
        s->opponent.kind=ST_ENC_PIRATE;s->opponent.ship.ship_type=ST_SHIP_GNAT;
        s->opponent.ship.max_hull=100u;s->opponent.ship.hull=30u;
        s->hostile=s->opponent_fleeing=1u;s->player.hull=game.hull;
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
    if (!strcmp(type,"--preview-charter") || !strcmp(type,"--preview-crew"))
        downgrade_v7(sram);
    return fwrite(sram, 1, ST_SAVE_RAM_BANK_BYTES, stdout) != ST_SAVE_RAM_BANK_BYTES;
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
    if (argc == 2)
        return write_fixture(argv[1], sram);
    if (argc != 1 || fread(sram, 1, sizeof(sram), stdin) != sizeof(sram) ||
        !st_save_load_slots(&game, sram)) {
        fputs("Could not load the cartridge snapshot with the packed Game Boy layout\n", stderr);
        return 1;
    }
    printf("%lu %u %u\n%s\n", (unsigned long)game.credits, (unsigned)game.days,
           (unsigned)ST_GOODS, st_system_names[game.current]);
    if (game.credits >= ST_TEST_RETIREMENT_TARGET)
        return 0;
    if (!st_test_plan_trade(&game, &route)) {
        fputs("No viable trading route from the saved game\n", stderr);
        return 1;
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
