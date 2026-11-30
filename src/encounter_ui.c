/* Controller encounter rendering, original GBC interface. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 7
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <string.h>
#include <stdio.h>
#include "encounter_ui.h"
#include "cinematic.h"
#include "rare_ui.h"

static const char *const enc_action_names[]={
    "PASS","FLEE","ATTACK","ALLOW INSPECTION","OFFER BRIBE","SURRENDER CARGO","BUY CARGO","SELL CARGO",
    "SALVAGE HOLD","BOARD FOR CARGO","SURRENDER TO LAW","GIVE ARTIFACT","JETTISON CARGO",
    "MEET CAPTAIN","DRINK TONIC","TAKE ONE CRYSTAL","TAKE CARGO"
};
static const char *encounter_notice(uint8_t feedback){
    switch(feedback){
    case ST_ENC_OUTCOME_INVALID:return "Action unavailable";
    case ST_ENC_OUTCOME_CLEARED:return "Inspection cleared";
    case ST_ENC_OUTCOME_SEIZED:return "Cargo seized / fine";
    case ST_ENC_OUTCOME_BRIBED:return "Patrol let you pass";
    case ST_ENC_OUTCOME_SURRENDERED:return "Cargo surrendered";
    case ST_ENC_OUTCOME_BLACKMAIL:return "Ransom paid/owed";
    case ST_ENC_OUTCOME_TRADED:return "Cargo transferred";
    case ST_ENC_OUTCOME_SALVAGED:return "Cargo recovered";
    case ST_ENC_OUTCOME_RESCUED:return "Escape pod recovered";
    case ST_ENC_OUTCOME_ARRESTED:return "Arrested by police";
    case ST_ENC_OUTCOME_ARTIFACT_LOST:return "Artifact lost";
    case ST_ENC_OUTCOME_JETTISONED:return "Cargo jettisoned";
    case ST_ENC_OUTCOME_LITTERING:return "Caught littering";
    case ST_ENC_OUTCOME_TRAINED:return "Training complete";
    case ST_ENC_OUTCOME_TONIC_GOOD:return "Skill tonic taken";
    case ST_ENC_OUTCOME_TONIC_OLD:return "Strange tonic taken";
    case ST_ENC_OUTCOME_BOARDED:return "Boarding complete";
    case ST_ENC_OUTCOME_ESCAPED:return "Escaped";
    case ST_ENC_OUTCOME_WON:return "Opponent defeated";
    default:return 0;
    }
}

void st_draw_encounter_notice(uint8_t feedback,uint8_t row) ST_GAME_BANKED {
    const char *notice=encounter_notice(feedback);
    if(notice){gotoxy(0,row);printf("%s",notice);}
}
void st_draw_encounter(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t confirm) ST_GAME_BANKED {
    uint8_t i;
    const STEncounterSession *enc=&g->encounter.session;
    const char *notice=encounter_notice(feedback);
    uint8_t actions[4],count=st_game_encounter_options(g,actions,good),action;
    st_cinematic_contact(g->encounter.kind,feedback==ST_ENC_OUTCOME_STILL_FIGHTING &&
                         enc->rounds>(*drawn_round),g->ship_type);
    (*drawn_round)=enc->rounds;
    if((*choice)>=count)(*choice)=0u;
    action=actions[(*choice)];
    gotoxy(0,3);printf("SPACE ENCOUNTER");
    gotoxy(0,4);
    if(g->encounter.kind==ST_ENC_PIRATE)printf("PIRATE SHIP");
    else if(g->encounter.kind==ST_ENC_POLICE)printf("POLICE PATROL");
    else if(g->encounter.kind==ST_ENC_MANTIS)printf("ALIEN MANTIS");
    else if(g->encounter.kind>=ST_ENC_MONSTER && g->encounter.kind<ST_ENC_MARIE)printf("QUEST ENCOUNTER");
    else if(g->encounter.kind>=ST_ENC_MARIE){}
    else printf("TRADING VESSEL");
    gotoxy(0,5);
    for(i=0;i<11u && st_shiptypes[enc->opponent.ship.ship_type].name[i];++i)
        putchar(st_shiptypes[enc->opponent.ship.ship_type].name[i]);
    gotoxy(0,7);printf("Your hull: %u",(unsigned)g->hull);
    gotoxy(0,8);printf("Enemy hull: %u",(unsigned)enc->opponent.ship.hull);
    gotoxy(0,9);printf("Battle round: %u",(unsigned)enc->rounds);
    gotoxy(0,11);
    if(action==ST_ENC_ACTION_JETTISON || action==ST_ENC_ACTION_PLUNDER){
        if(st_game_encounter_select_good(g,action,1u,0u,good))printf("%s < >",st_goods[(*good)].name);
    }else if(action==ST_ENC_ACTION_BUY || action==ST_ENC_ACTION_SELL){
        if(st_game_encounter_select_good(g,action,1u,0u,good)){
            printf("%s",st_goods[(*good)].name);
            gotoxy(0,10);printf("%u cr / unit",(unsigned)st_game_encounter_quote(g,action,(*good)));
        }else printf("No cargo offered");
    }else if(action==ST_ENC_ACTION_BRIBE){
        printf("Cost: %u cr",(unsigned)st_game_encounter_bribe(g));
    }else if(action==ST_ENC_ACTION_SURRENDER && !st_game_hold(g)){
        printf("Ransom: %u cr",(unsigned)st_game_encounter_blackmail(g));
    }else if(action==ST_ENC_ACTION_BOARD){
        printf("Board: choose loot");
    }else if(enc->phase==ST_ENC_WON){
        i=st_game_encounter_wreck_good(g);
        printf("%s",i<ST_GOODS?st_goods[i].name:"Drifting cargo");
    }else{
        printf("%s",enc->opponent_surrendered ? "Opponent surrenders" :
                      enc->opponent_fleeing ? "Opponent fleeing" :
                      (enc->hostile ? "Hostile contact" :
                       (g->encounter.kind==ST_ENC_POLICE && !enc->police_pass ?
                        "Inspection requested" : "Contact is neutral")));
    }
    if(g->encounter.kind>=ST_ENC_MARIE)st_draw_rare_contact(g,action);
    if(confirm){gotoxy(0,12);printf("%s",confirm==ST_ENC_ACTION_ATTACK+1u ?
        "A ATTACK? B CANCEL" : confirm==ST_ENC_ACTION_FLEE+1u ?
        "A FLEE? B CANCEL" : "A BRIBE? B CANCEL");}
    else if(notice){gotoxy(0,12);printf("%s",notice);}
    for(i=0;i<count;i++){
        gotoxy(0,(uint8_t)(13u+i));printf("%c %s",i==(*choice)?'>':' ',
            actions[i]==ST_ENC_ACTION_SURRENDER && !st_game_hold(g)?"PAY RANSOM":enc_action_names[actions[i]]);
    }
    action=st_game_encounter_back_action(actions,count);
    gotoxy(0,17);printf("%s",action==ST_ENC_ACTION_IGNORE ? "A OK B PASS ST SAVE" :
        action==ST_ENC_ACTION_FLEE ? "A OK B FLEE ST SAVE" : "A OK ST SAVE");
}

/* The auto screen uses the normal console font (space = tile 0).
 * Three rows fit in a small buffer; building them is not a visible write.
 * Same-contact continuing rounds need no cls(), sprite uploads or menu
 * layout rebuild. Copy only at the authorized reveal boundary. */
static uint8_t auto_hud[60];
static void auto_line(uint8_t *dst,const char *label,uint16_t value){
    uint8_t i=0u,n=0u,digits[5];
    while(*label)dst[i++]=(uint8_t)(*label++-32);
    do{digits[n++]=(uint8_t)(value%10u+'0'-32);value/=10u;}while(value);
    while(n)dst[i++]=digits[--n];
}
void st_prepare_auto_hud(const STGame *g) ST_GAME_BANKED {
    memset(auto_hud,0,sizeof(auto_hud));
    auto_line(auto_hud,"Your hull: ",g->hull);
    auto_line(auto_hud+20u,"Enemy hull: ",g->encounter.session.opponent.ship.hull);
    auto_line(auto_hud+40u,"Battle round: ",g->encounter.session.rounds);
}
void st_publish_auto_hud(void) ST_GAME_BANKED {
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,7u,20u,3u,auto_hud);
}
