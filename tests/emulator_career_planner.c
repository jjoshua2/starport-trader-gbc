/* Read a Game Boy cartridge snapshot and choose a route for a PyBoy test.
 * Build with a little-endian host compiler and -fpack-struct=1 to match
 * SDCC's byte-aligned STGame. The production decoder checks the payload
 * size, CRC, and key state fields before the planner uses the snapshot.
 */
#include "career.h"
#include "career_route.h"
#include "crew.h"
#include "map_projection.h"
#include "save_codec.h"
#include <stdio.h>
#include <string.h>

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
