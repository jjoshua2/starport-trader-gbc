/* Starport Trader contract board, port news and dock services.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 14

#include <gbdk/console.h>
#include <stdio.h>
#include "campaign_rules.h"
#include "campaign_ui.h"

static const char *const service_names[ST_SERVICE_COUNT]={
    "CONTRACTS","NEWS","CARGO RECYCLE","NAV BEACON"
};
static const char *const contract_names[ST_CAMPAIGN_CONTRACTS]={
    "Relay Survey","Cold Courier","Rust Corsair",
    "Glasswater Convoy","Echo Relay Array","Lantern Dispatch"
};
static const char *const gear_rewards[ST_CAMPAIGN_BASE_CONTRACTS]={
    "Fuel Compactor","Lightning Shield","Special Laser"
};
static const char *const phases[]={"OFFER","ACTIVE","REPORT","DONE","EXPIRED"};
static const char *const objectives[ST_CAMPAIGN_CONTRACTS]={
    "Survey a relay","Find flight log","Defeat Rust Corsair",
    "4 Water at 2 ports","Calibrate 3 relays","Rescue outpost crew"
};
static const char *const contract_actions[ST_CAMPAIGN_CONTRACTS]={
    "A: CHECK IN","A: ANSWER BEACON","A: ENGAGE CORSAIR",
    "A: UNLOAD 4 WATER","A: CALIBRATE RELAY","A: LAUNCH SHUTTLE"
};

void st_draw_services(uint8_t selection) __banked {
    uint8_t i;
    gotoxy(0,3);printf("DOCK SERVICES");
    for(i=0u;i<ST_SERVICE_COUNT;i++){
        gotoxy(0,(uint8_t)(6u+2u*i));
        printf("%c %s",i==selection?'>':' ',service_names[i]);
    }
    gotoxy(0,17);printf("A OPEN  B REPORT");
}

void st_draw_contracts(const STGame *game,uint8_t selection,uint8_t feedback) __banked {
    uint8_t i,completed=0u,phase=game->campaign.phases[selection];
    uint8_t world=st_campaign_world(game,selection);
    uint8_t edition=selection/ST_CAMPAIGN_PAGE_SIZE;
    uint8_t start=edition*ST_CAMPAIGN_PAGE_SIZE;
    uint8_t steps=selection<ST_CAMPAIGN_BASE_CONTRACTS ? 0u :
                  game->campaign.steps[selection-ST_CAMPAIGN_BASE_CONTRACTS];
    const char *action=0;
    gotoxy(0,3);printf("FLIGHT CONTRACTS");
    for(i=0u;i<ST_CAMPAIGN_CONTRACTS;i++)if(game->campaign.phases[i]==ST_CAMPAIGN_DONE)++completed;
    gotoxy(0,4);printf("%u/%u  %u/%u complete",(unsigned)(edition+1u),
                      (unsigned)ST_NEWS_PAGE_COUNT,(unsigned)completed,(unsigned)ST_CAMPAIGN_CONTRACTS);
    for(i=start;i<start+ST_CAMPAIGN_PAGE_SIZE && i<ST_CAMPAIGN_CONTRACTS;i++){
        gotoxy(0,(uint8_t)(5u+i-start));
        printf("%c %s",i==selection?'>':' ',contract_names[i]);
    }
    gotoxy(0,9);printf("Status: %s",phases[phase]);
    gotoxy(0,10);
    if(phase==ST_CAMPAIGN_REPORT)printf("Return for reward");
    else if(phase==ST_CAMPAIGN_EXPIRED)printf("Return to try again");
    else if(phase==ST_CAMPAIGN_ACTIVE && selection==ST_CAMPAIGN_LANTERN){
        if(steps)printf("Escort to safe port");
        else if(world==game->current)printf("Evacuate the crew");
        else printf("Pickup: %u days left",(unsigned)game->campaign.dispatch_days);
    }else printf("%s",objectives[selection]);
    if(world<ST_SYSTEMS){
        gotoxy(0,11);printf("Next stop:");
        gotoxy(0,12);printf("%s",st_system_names[world]);
    }
    if(world==game->current){
        if(phase==ST_CAMPAIGN_OFFER)action="A: ACCEPT CONTRACT";
        else if(phase==ST_CAMPAIGN_ACTIVE)
            action=(selection==ST_CAMPAIGN_LANTERN && steps) ? "A: CONFIRM ARRIVAL" : contract_actions[selection];
        else if(phase==ST_CAMPAIGN_REPORT)
            action=selection<ST_CAMPAIGN_BASE_CONTRACTS ? "A: FIT REWARD" : "A: CLAIM REWARD";
        else if(phase==ST_CAMPAIGN_EXPIRED)action="A: RESET DISPATCH";
    }
    gotoxy(0,13);
    if(selection<ST_CAMPAIGN_BASE_CONTRACTS)printf("%s",gear_rewards[selection]);
    else printf("Reward: %u cr",(unsigned)st_campaign_cash_reward(selection));
    gotoxy(0,14);
    if(feedback==ST_TRADE_NO_SLOT)printf("Free a gear slot");
    else if(feedback==ST_CAMPAIGN_NEED_CARGO)printf("Need %u Water",(unsigned)ST_CAMPAIGN_WATER_UNITS);
    else if(selection==ST_CAMPAIGN_GLASSWATER){
        if(phase==ST_CAMPAIGN_ACTIVE)printf("Stops:%u/2 Water:%u",(unsigned)steps,(unsigned)game->cargo[ST_GOOD_WATER]);
        else printf("Stops: %u/2",(unsigned)steps);
    }else if(selection==ST_CAMPAIGN_ECHO)printf("Relays: %u/3",(unsigned)steps);
    else if(selection==ST_CAMPAIGN_LANTERN)printf("Stops: %u/2",(unsigned)steps);
    if(action){gotoxy(0,15);printf("%s",action);}
    if(world<ST_SYSTEMS && world!=game->current){gotoxy(0,16);printf("SEL: PLOT ON CHART");}
    gotoxy(0,17);printf("UP/DN MOVE  B BACK");
}

void st_draw_port_news(const STGame *game,uint8_t edition) __banked {
    static const char *const conditions[]={
        "Port traffic normal","Conflict reported","Outbreak watch","Drought advisory",
        "Leisure demand up","Cold weather alert","Crop losses reported","Staffing shortage"
    };
    static const char *const bulletin[ST_CAMPAIGN_CONTRACTS][ST_CAMPAIGN_DONE+1u]={
        {"Relay survey open","Relay survey active","Relay survey logged","Relay survey paid"},
        {"Courier calls open","Courier overdue","Recorder recovered","Courier reward paid"},
        {"Corsair watch open","Corsair at large","Corsair defeated","Corsair reward paid"},
        {"Water convoy open","Convoy underway","Water delivered","Convoy reward paid"},
        {"Relay work open","Array crew working","Array calibrated","Array reward paid"},
        {"Rescue signup open","Rescue in progress","Crew delivered","Rescue reward paid"}
    };
    uint8_t i,status=game->galaxy.systems[game->current].market.status;
    uint8_t start=edition*ST_CAMPAIGN_PAGE_SIZE;
    gotoxy(0,3);printf("PORT NEWS");
    gotoxy(0,4);printf("Edition %u/%u",(unsigned)(edition+1u),(unsigned)ST_NEWS_PAGE_COUNT);
    gotoxy(0,5);printf("Day %u",(unsigned)game->days);
    if(status<sizeof(conditions)/sizeof(conditions[0])){
        gotoxy(0,6);printf("%s",conditions[status]);
    }
    for(i=start;i<start+ST_CAMPAIGN_PAGE_SIZE && i<ST_CAMPAIGN_CONTRACTS;i++){
        uint8_t phase=game->campaign.phases[i];
        gotoxy(0,(uint8_t)(9u+i-start));
        printf("%s",phase==ST_CAMPAIGN_EXPIRED ? "Dispatch expired" : bulletin[i][phase]);
    }
    if(game->beacon_arrival){gotoxy(0,14);printf("Beacon jump logged");}
    gotoxy(0,17);printf("L/R NEWS  B BACK");
}
