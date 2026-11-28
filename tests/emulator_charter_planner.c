/* Read a Game Boy cartridge snapshot and choose a route for a PyBoy test.
 * Build with a little-endian host compiler and -fpack-struct=1 to match
 * SDCC's byte-aligned STGame. The production decoder checks the payload
 * size, CRC, and key state fields before the planner uses the snapshot.
 */
#include "career.h"
#include "charter_route.h"
#include "map_projection.h"
#include "save_codec.h"
#include <stdio.h>

int main(void) {
    uint8_t sram[ST_SAVE_RAM_BANK_BYTES];
    STGame game;
    STTestTradeRoute route;
    unsigned offset, index = 0, count = 0;
    uint16_t endian = 1;
    if (*(const uint8_t *)&endian != 1 ||
        fread(sram, 1, sizeof(sram), stdin) != sizeof(sram) ||
        !st_save_load_slots(&game, sram)) {
        fputs("Could not load the cartridge snapshot with the packed Game Boy layout\n", stderr);
        return 1;
    }
    printf("%lu %u %lu %u\n%s\n", (unsigned long)game.credits, (unsigned)game.days,
           (unsigned long)ST_CAREER_CHARTER_COST, (unsigned)ST_GOODS,
           st_system_names[game.current]);
    if (st_career_can_charter(&game))
        return 0;
    if (!st_test_plan_trade(&game, &route)) {
        fputs("No viable charter trading route from the saved game\n", stderr);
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
