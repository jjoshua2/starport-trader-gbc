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
    "Relay Survey","Cold Courier","Rust Corsair"
};
static const char *const contract_rewards[ST_CAMPAIGN_CONTRACTS]={
    "Fuel Compactor","Lightning Shield","Special Laser"
};
static const char *const phases[]={"OFFER","ACTIVE","REPORT","DONE"};
static const char *const contract_actions[ST_CAMPAIGN_CONTRACTS]={
    "A: CHECK IN","A: ANSWER BEACON","A: ENGAGE CORSAIR"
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
    uint8_t i,phase=game->campaign.phases[selection];
    uint8_t world=st_campaign_world(game,selection);
    const char *action=0;
    gotoxy(0,3);printf("FLIGHT CONTRACTS");
    for(i=0u;i<ST_CAMPAIGN_CONTRACTS;i++){
        gotoxy(0,(uint8_t)(5u+i));
        printf("%c %s",i==selection?'>':' ',contract_names[i]);
    }
    gotoxy(0,9);printf("Status: %s",phases[phase]);
    if(world<ST_SYSTEMS){
        gotoxy(0,11);printf("Next stop:");
        gotoxy(0,12);printf("%s",st_system_names[world]);
    }
    if(world==game->current){
        if(phase==ST_CAMPAIGN_OFFER)action="A: ACCEPT CONTRACT";
        else if(phase==ST_CAMPAIGN_ACTIVE)action=contract_actions[selection];
        else if(phase==ST_CAMPAIGN_REPORT)action="A: FIT REWARD";
    }
    gotoxy(0,13);printf("%s",contract_rewards[selection]);
    if(feedback==ST_TRADE_NO_SLOT){gotoxy(0,14);printf("Free a gear slot");}
    if(action){gotoxy(0,15);printf("%s",action);}
    gotoxy(0,17);printf("UP/DN MOVE  B BACK");
}

void st_draw_port_news(const STGame *game) __banked {
    static const char *const conditions[]={
        "Port traffic normal","Conflict reported","Outbreak watch","Drought advisory",
        "Leisure demand up","Cold weather alert","Crop losses reported","Staffing shortage"
    };
    static const char *const bulletin[ST_CAMPAIGN_CONTRACTS][4]={
        {"Relay survey open","Relay survey active","Relay survey logged","Relay survey paid"},
        {"Courier calls open","Courier overdue","Recorder recovered","Courier reward paid"},
        {"Corsair watch open","Corsair at large","Corsair defeated","Corsair reward paid"}
    };
    uint8_t i,status=game->galaxy.systems[game->current].market.status;
    gotoxy(0,3);printf("PORT NEWS");
    gotoxy(0,5);printf("Day %u",(unsigned)game->days);
    if(status<sizeof(conditions)/sizeof(conditions[0])){
        gotoxy(0,6);printf("%s",conditions[status]);
    }
    for(i=0u;i<ST_CAMPAIGN_CONTRACTS;i++){
        gotoxy(0,(uint8_t)(9u+i));
        printf("%s",bulletin[i][game->campaign.phases[i]]);
    }
    if(game->beacon_arrival){gotoxy(0,14);printf("Beacon jump logged");}
    gotoxy(0,17);printf("B: SERVICES");
}
