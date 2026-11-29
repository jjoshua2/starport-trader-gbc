/* Original names and roster layout adapted for GBC.
 * Original names from Space Trader 1.2.2 Src/Global.c (Pieter Spronck).
 * GPL-2.0-or-later.
 */
#pragma bank 13
#include <gbdk/console.h>
#include <stdio.h>
#include "crew.h"
#include "mercenary_ui.h"
static const char *const names[ST_MERC_ZEETHIBAL]={
    "Alyssa","Armatur","Bentos","C2U2","Chi'Ti","Crystal","Dane","Deirdre",
    "Doc","Draco","Iranda","Jeremiah","Jujubal","Krydon","Luis","Mercedez",
    "Milete","Muri-L","Mystyc","Nandi","Orestes","Pancho","PS37","Quarck",
    "Sosumi","Uma","Wesley","Wonton","Yorvick","Zeethibal"
};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}
void st_draw_mercenary_roster(const STGame *g,uint8_t selected,uint8_t confirm,uint8_t feedback) ST_GAME_BANKED {
    uint8_t id,offer=st_mercenary_offer(g),i;
    line(3,"PERSONNEL ROSTER");
    gotoxy(0,4);printf("Berths: %u/%u",(unsigned)st_crew_occupied_berths(g),(unsigned)st_crew_capacity(g->ship_type));
    gotoxy(0,5);printf("Wages: %u cr/warp",(unsigned)st_crew_wages(g));
    for(i=0;i<3u;i++){
        id=i==0u ? offer : g->mercenaries.aboard[i-1u];
        gotoxy(0,(uint8_t)(7u+i));
        printf("%c%s %s",selected==i?'>':' ',i==0u?"Hire:":"Crew:",id ? names[id-1u] : "None");
    }
    id=selected==0u ? offer : g->mercenaries.aboard[selected-1u];
    if(id){
        gotoxy(0,11);printf("Pilot %u Fighter %u",(unsigned)st_mercenary_skill(g,id,ST_SKILL_PILOT),(unsigned)st_mercenary_skill(g,id,ST_SKILL_FIGHTER));
        gotoxy(0,12);printf("Trade %u Repair %u",(unsigned)st_mercenary_skill(g,id,ST_SKILL_TRADER),(unsigned)st_mercenary_skill(g,id,ST_SKILL_ENGINEER));
        gotoxy(0,13);printf("Daily pay: %u cr",(unsigned)st_mercenary_wage(g,id));
    }
    if(confirm){
        line(15,"Confirm dismissal?");line(17,"A YES  B CANCEL");
    }else{
        if(feedback==ST_TRADE_NO_SLOT)line(15,"No free berth");
        else if(feedback==ST_TRADE_OK)line(15,"Roster updated");
        else if(feedback==ST_TRADE_UNAVAILABLE)line(15,"Unavailable");
        line(17,id ? (selected==0u?"A HIRE  B BACK":"A DISMISS  B BACK"):"B: BACK");
    }
}
