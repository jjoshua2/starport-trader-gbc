/* Starport Trader port report and control reference.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 9

#include <gbdk/console.h>
#include <stdio.h>
#include "audio.h"
#include "career.h"
#include "cinematic.h"
#include "crew.h"
#include "port_ui.h"

void st_draw_port_report(const STGame *game) __banked {
    const STSystem *system = &game->galaxy.systems[game->current];
    const STWorldMarket *market = &system->market;
    const STPolitics *government = &st_politics[market->politics];
    const char *condition = "Disrupted";
    uint8_t good;
    uint8_t stocked = 0u;

    for (good = 0; good < ST_GOODS; ++good) {
        if (game->buy_price[good] && system->stock[good]) ++stocked;
    }
    if (market->status == ST_STATUS_UNEVENTFUL) condition = "Steady";
    else if (market->status == ST_STATUS_WAR) condition = "Conflict";
    else if (market->status == ST_STATUS_DROUGHT) condition = "Drought";

    gotoxy(0, 3); printf("PORT REPORT");
    gotoxy(0, 4); printf("Government");
    gotoxy(0, 5); printf("%s", government->name);
    gotoxy(0, 6); printf("Tech level: %u/%u", (unsigned)market->tech,
                        (unsigned)(ST_TECH_LEVELS - 1u));
    gotoxy(0, 8); printf("Market: %s", condition);
    gotoxy(0, 9); printf("Goods in stock: %u", (unsigned)stocked);
    gotoxy(0, 11); printf("Police patrols: %u/7", (unsigned)government->police);
    gotoxy(0, 12); printf("Pirate activity: %u/7", (unsigned)government->pirates);
    gotoxy(0, 13); printf("Cargo rules");
    gotoxy(0, 14); printf("%s Blasters", government->blasters_ok ? "OK:" : "Ban:");
    gotoxy(0, 15); printf("%s Alien Crystals", government->crystals_ok ? "OK:" : "Ban:");
    gotoxy(0, 17); printf("A SERVICES  B BACK");
}

void st_draw_flight_help(void) __banked {
    gotoxy(0, 0); printf("FLIGHT CONTROLS");
    gotoxy(0, 2); printf("D-PAD   MOVE / EDIT");
    gotoxy(0, 3); printf("A       OPEN / ACT");
    gotoxy(0, 4); printf("B       BACK / FLEE");
    gotoxy(0, 5); printf("START   SAVE");
    gotoxy(0, 6); printf("SELECT  CONTEXT");
    gotoxy(0, 8); printf("Port SELECT: report");
    gotoxy(0, 9); printf("Market L/R: buy/sell");
    gotoxy(0, 10); printf("Map UP/DN: target");
    gotoxy(0, 13); printf("Reduced motion: %s",
                          st_cinematic_reduced_motion() ? "ON" : "OFF");
    gotoxy(0, 14); printf("A: TOGGLE MOTION");
    gotoxy(0, 15); printf("SEL: MUSIC %s", st_audio_music_enabled() ? "ON" : "OFF");
    gotoxy(0, 16); printf("Saved on cartridge");
    gotoxy(0, 17); printf("B: TITLE");
}

void st_draw_beacon(const STGame *game, uint8_t feedback) __banked {
    uint8_t destination = st_game_beacon_destination(game);

    gotoxy(0, 3); printf("RETURN BEACON");
    gotoxy(0, 5); printf("Save this port as");
    gotoxy(0, 6); printf("a one-use waypoint.");
    gotoxy(0, 8);
    if (destination < ST_SYSTEMS) printf("%s", st_system_names[destination]);
    else printf("No port registered");
    if (destination == game->current) {
        gotoxy(0, 10); printf("Beacon is here");
    } else if (destination < ST_SYSTEMS) {
        gotoxy(0, 10); printf("Dispatch: %u cr", (unsigned)ST_BEACON_FEE);
        gotoxy(0, 11); printf("Crew/cover: %u cr", (unsigned)st_game_next_service_cost(game));
        gotoxy(0, 12); printf("Does not use fuel");
        gotoxy(0, 15); printf("A: JUMP TO BEACON");
        gotoxy(0, 16); printf("SELECT: REPLACE");
    } else {
        gotoxy(0, 15); printf("A: SET BEACON");
    }
    gotoxy(0, 13);
    if (feedback == ST_TRAVEL_DEBT_LIMIT) printf("DEBT LIMIT: NO JUMP");
    else if (feedback == ST_TRAVEL_NO_FUNDS) printf("CANT PAY TRIP COSTS");
    else if (feedback == ST_TRAVEL_INVALID) printf("JUMP UNAVAILABLE");
    gotoxy(0, 17); printf("B: SERVICES");
}

void st_draw_habitat(const STGame *game) __banked {
    gotoxy(0, 3); printf("HABITAT REGISTRY");
    gotoxy(0, 5); printf("Fund an independent");
    gotoxy(0, 6); printf("orbital settlement.");
    gotoxy(0, 8); printf("Deed: 500000 cr");
    gotoxy(0, 10); printf("Ends this career");
    gotoxy(0, 12);
    if (game->debt) printf("Pay loans first");
    else if (game->credits < ST_HABITAT_COST) printf("NOT ENOUGH CREDITS");
    else {
        gotoxy(0, 15); printf("A: SIGN THE DEED");
    }
    gotoxy(0, 17); printf("B: CAREER");
}

void st_draw_crew(const STGame *game,uint8_t selected,uint8_t feedback) __banked {
    static const char *const roles[ST_CREW_ROLES]={"PILOT","FIGHTER","TRADER","ENGINEER"};
    const char *action="B BACK";
    STCrewOffer offer;
    uint8_t role;

    gotoxy(0, 3); printf("CREW CONTRACTS");
    gotoxy(0, 5); printf("Berths: %u/%u", (unsigned)st_crew_count(game),
                        (unsigned)st_crew_capacity(game->ship_type));
    gotoxy(0, 6); printf("Wages: %u cr/warp", (unsigned)st_crew_wages(game));
    for (role = 0u; role < ST_CREW_ROLES; ++role) {
        gotoxy(0, (uint8_t)(8u + role)); printf("%c%s", role == selected ? '>' : ' ', roles[role]);
        gotoxy(11, (uint8_t)(8u + role));
        if (st_crew_has_role(game, role)) printf("ABOARD");
        else if (st_crew_candidate_at_port(game, role)) printf("AT PORT");
    }
    st_crew_describe(game, selected, &offer);
    gotoxy(0, 12); printf("%s", offer.name);
    gotoxy(0, 13); printf("Current skill: %u", (unsigned)st_game_effective_skill(game, selected));
    gotoxy(0, 14); printf("+%u skill, %u cr/warp", (unsigned)offer.bonus, (unsigned)offer.wage);
    gotoxy(0, 15);
    if (feedback == ST_TRADE_OK) printf("DONE");
    else if (feedback == ST_TRADE_NO_SLOT) printf("NO FREE BERTH");
    else if (feedback == ST_TRADE_NO_FUNDS) printf("NOT ENOUGH CREDITS");
    if (st_crew_has_role(game, selected)) action="A DISMISS  B BACK";
    else if (st_crew_candidate_at_port(game, selected)) action="A HIRE    B BACK";
    gotoxy(0, 17); printf("%s", action);
}
