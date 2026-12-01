/* Native GBC rare encounter captions. GPL-2.0-or-later. */
#pragma bank 14
#include <gbdk/console.h>
#include <stdio.h>
#include "rare_ui.h"
void st_draw_rare_contact(const STGame *g,uint8_t action) ST_GAME_BANKED {
    uint8_t kind=g->encounter.kind,bonus=g->difficulty<3u?2u:1u;
    gotoxy(0,3);
    switch(kind){
        case ST_ENC_MARIE:printf("MARIE CELESTE");break;
        case ST_ENC_AHAB:printf("CAPTAIN AHAB");break;
        case ST_ENC_CONRAD:printf("CAPTAIN CONRAD");break;
        case ST_ENC_HUIE:printf("CAPTAIN HUIE");break;
        case ST_ENC_CUSTOMS:printf("CUSTOMS POLICE");break;
        default:printf("FLOATING BOTTLE");break;
    }
    if(kind==ST_ENC_MARIE && action!=ST_ENC_ACTION_JETTISON){
        gotoxy(0,10);printf("Abandoned ship");
        gotoxy(0,11);printf("Alien Crystals: %u ",(unsigned)g->encounter.session.opponent.cargo[ST_GOOD_CRYSTALS]);
    }else if(action==ST_ENC_ACTION_MEET){
        gotoxy(0,10);printf(kind==ST_ENC_AHAB?"Reflective shield":"Military laser");
        gotoxy(0,11);printf("For %s +%u ",kind==ST_ENC_AHAB?"Pilot":kind==ST_ENC_CONRAD?"Repair":"Trade",(unsigned)bonus);
    }else if(kind==ST_ENC_BOTTLE_OLD || kind==ST_ENC_BOTTLE_GOOD){
        gotoxy(0,11);printf("Marmoset's tonic   ");
    }else if(kind==ST_ENC_CUSTOMS && !g->encounter.session.hostile){
        gotoxy(0,10);printf("Surrender crystals");
        gotoxy(0,11);printf("Cannot bribe        ");
    }
}
