/* Source: Space Trader 1.2.2 Src/SystemInfoEvent.c
 * Copyright (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later.
 * Isolated from the newspaper renderer so text can be checked by host tests.
 */
#ifdef __SDCC
#pragma bank 11
#endif
#include "news.h"
#include <string.h>

uint8_t st_news_detail_text(const STGame *g,const STNewsStory *story,char text[ST_NEWS_DETAIL_BYTES]) ST_GAME_BANKED {
    static const char *const local[]={
        "", "War News: Offensives Continue!", "Plague Spreads! Outlook Grim.",
        "No Rain in Sight!", "Editors: Won't Someone Entertain Us?",
        "Cold Snap Continues!", "Serious Crop Failure! Must We Ration?",
        "Jobless Rate at All-Time Low!"
    };
    static const char *const villain[]={
        "Police Warning: ", "Notorious Criminal ",
        "Locals Rally to Deny Spaceport Access to ", "Terror Strikes Locals on Arrival of "
    };
    static const char *const hero[]={
        "Locals Welcome Visiting Hero ", "Famed Hero ",
        "Large Turnout At Spaceport to Welcome "
    };
    static const char *const captain[]={
        "Thug Assaults Captain Ahab!", "Captain Conrad Comes Under Attack By Criminal!",
        "Famed Captain Huie Attacked by Brigand!", "Destruction of Captain Ahab's Ship Causes Anger!",
        "Captain Conrad's Ship Destroyed by Villain!", "Citizens Mourn Destruction of Captain Huie's Ship!"
    };
    uint8_t prefix=story->prefix;
    if(story->kind>=1u && story->kind<=7u && story->world==g->current){
        strcpy(text,local[story->kind]);return 1u;
    }
    if(story->kind==ST_NEWS_CAPTAIN && prefix<6u){
        strcpy(text,captain[prefix]);return 1u;
    }
    if(story->kind==ST_NEWS_EVENT && prefix==ST_PORT_LITTER){
        strcpy(text,"Police Trace Orbiting Space Litter to ");
        strcat(text,g->commander_name);strcat(text,".");return 1u;
    }
    if(story->kind==ST_NEWS_VILLAIN && prefix<4u){
        strcpy(text,villain[prefix]);strcat(text,g->commander_name);
        if(prefix<2u){
            strcat(text,prefix?" Sighted in ":" Will Dock At ");
            strcat(text,st_system_names[g->current]);
        }
        strcat(text,"!");return 1u;
    }
    if(story->kind==ST_NEWS_HERO && prefix<3u){
        strcpy(text,hero[prefix]);strcat(text,g->commander_name);
        strcat(text,prefix==1u?" to Visit System!":"!");return 1u;
    }
    return 0u;
}
