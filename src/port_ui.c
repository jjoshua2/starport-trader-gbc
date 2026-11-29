/* Starport Trader port report and control reference.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 9

#include <gbdk/console.h>
#include <stdio.h>
#include "audio.h"
#include "cinematic.h"
#include "port_ui.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "experiment.h"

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
    gotoxy(0, 7); printf("LEFT: CREW ROSTER");
    gotoxy(0, 8); printf("Market: %s", condition);
    gotoxy(0, 9); printf("Goods in stock: %u", (unsigned)stocked);
    gotoxy(0, 10);
    if(game->experiment_news & ST_EX_NEWS_RIP)printf("Warp redirected!");
    else if(game->experiment_news & ST_EX_NEWS_FAILURE)printf("Experiment failed!");
    else if(game->experiment_news & ST_EX_NEWS_JUMP)printf("Singularity used");
    else switch(game->cargo_quests.notice){
        case ST_CARGO_NOTICE_REACTOR:printf("Reactor uses fuel");break;
        case ST_CARGO_NOTICE_DANGER:printf("REACTOR DANGER!");break;
        case ST_CARGO_NOTICE_MELTDOWN:printf("Reactor melted down");break;
        case ST_CARGO_NOTICE_FOOD:printf("Tribbles ate food");break;
        case ST_CARGO_NOTICE_CRYSTALS:printf("Tribbles ate crystal");break;
        case ST_CARGO_NOTICE_RADIATION:printf("Tribbles irradiated");break;
        case ST_CARGO_NOTICE_OG:printf("Og: Lightning Shield");break;
    }
    gotoxy(0, 11); printf("Police patrols: %u/7", (unsigned)government->police);
    gotoxy(0, 12); printf("Pirate activity: %u/7", (unsigned)government->pirates);
    gotoxy(0, 13); printf("Cargo rules");
    gotoxy(0, 14); printf("%s Blasters", government->blasters_ok ? "OK:" : "Ban:");
    gotoxy(0, 15); printf("%s Alien Crystals", government->crystals_ok ? "OK:" : "Ban:");
    gotoxy(0, 16); printf("%s",st_campaign_event(game) ? "A SPECIAL R QUESTS" : "RIGHT: QUEST LOG");
    gotoxy(0, 17); printf("SEL NEWS  B BACK");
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
    gotoxy(0, 16); printf("Until power off");
    gotoxy(0, 17); printf("B: TITLE");
}
