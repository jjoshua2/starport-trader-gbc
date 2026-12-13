/* Native GBC rare encounter captions and action warnings. GPL-2.0-or-later. */
#pragma bank 23 /* Share the terminal details bank. Bank 9 is full. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ui_controls.h"
#include <gbdk/console.h>
#include <stdio.h>
#include "rare_ui.h"
#include "rare_encounters.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "ui_text_row.h"

void st_draw_rare_contact(const STGame *g,uint8_t action) ST_GAME_BANKED {
    uint8_t kind=g->encounter.kind;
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
        /* Remove the longer neutral-contact status before the short quote. */
        fill_bkg_rect(0u,11u,20u,1u,0u);
        gotoxy(0,10);printf(kind==ST_ENC_AHAB?"Reflective shield":"Military laser");
        gotoxy(0,11);printf("For %s +%u ",kind==ST_ENC_AHAB?"Pilot":kind==ST_ENC_CONRAD?"Repair":"Trade",(unsigned)st_rare_training_gain(g,kind));
    }else if(kind==ST_ENC_BOTTLE_OLD || kind==ST_ENC_BOTTLE_GOOD){
        gotoxy(0,11);printf("Marmoset's tonic   ");
    }else if(kind==ST_ENC_CUSTOMS && !g->encounter.session.hostile){
        gotoxy(0,10);printf("%s",g->wild.status==1u || st_reactor_active(g) ?
            "Arrest if you yield" : g->cargo[ST_GOOD_BLASTERS] ? "Yield both goods" : "Surrender crystals");
        gotoxy(0,11);printf("Cannot bribe        ");
    }
}

static void show_fine(uint32_t fine){
    uint8_t row[20]={0};
    uint8_t x=st_text_append(row,0u,"Fine ");
    x=st_text_u32(row,x,fine);
    st_text_append(row,x," cr");
    set_bkg_tiles(0u,11u,20u,1u,row);
}

/* These rows replace the contact's status, never the selected action.
 * Only the second A accepts. No speculative turn or scratch STGame. */
static const char *show_consequences(const STGame *g,uint8_t action){
    uint8_t wild=g->wild.status==1u,reactor=st_reactor_active(g);
    uint8_t blasters=g->cargo[ST_GOOD_BLASTERS]!=0u;
    uint16_t inspection=action==ST_ENC_ACTION_INSPECT?st_game_inspection_fine(g):0u;
    fill_bkg_rect(0u,10u,20u,2u,0u);
    gotoxy(0,10);
    if(action==ST_ENC_ACTION_SURRENDER){
        uint16_t ransom=st_game_encounter_blackmail(g);
        if(ransom){
            printf("Ransom: %u cr",(unsigned)ransom);
            gotoxy(0,11);
            if(g->credits<ransom){
                uint16_t added=(uint16_t)(ransom-g->credits);
                if(added>ST_MAX_CREDITS-g->debt)added=(uint16_t)(ST_MAX_CREDITS-g->debt);
                printf("Debt: +%u cr",(unsigned)added);
            }else printf("Paid from credits");
        }else{
            printf("Cargo at risk");
            gotoxy(0,11);printf("Allow plunder?");
        }
        if(st_game_surrender_loses_wild(g))return "Wild leaves ship";
    }else if(action==ST_ENC_ACTION_GIVE_ARTIFACT){
        printf("Lose the artifact");
        gotoxy(0,11);printf("Delivery canceled");
    }else if(action==ST_ENC_ACTION_INSPECT && !wild){
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_game_can_conceal(g)){
            printf("95%% hide cargo");
            show_fine(inspection);
            return reactor?"Reactor always lost":"Fine if caught";
        }
#endif
        if(reactor)printf(inspection?"Goods + reactor lost":"Reactor confiscated");
        else if(blasters && g->cargo[ST_GOOD_CRYSTALS])printf("Lose both goods");
        else printf(blasters?"Lose Blasters":"Lose Alien Crystals");
        if(inspection)show_fine(inspection);
        else{gotoxy(0,11);printf("No fine or arrest");}
    }else if(g->encounter.kind==ST_ENC_CUSTOMS && !g->encounter.session.hostile && !wild && !reactor){
        printf("Lose Alien Crystals");
        gotoxy(0,11);printf(blasters?"Also lose Blasters":"No fine");
        if(g->police_score> -5)return "Record to Dubious";
    }else{
        STArrestQuote arrest;
        st_campaign_arrest_quote(g,inspection,&arrest);
        printf("Jail %u days",(unsigned)arrest.days);
        show_fine(arrest.fine);
        if(g->credits<arrest.fine)return "Ship will be sold";
        if(wild)return "Wild arrested too";
        if(reactor)return "Reactor lost";
    }
    return "START SAVE";
}

void st_draw_encounter_confirmation(const STGame *g,uint8_t action) ST_GAME_BANKED {
    const char *prompt,*footer="START SAVE";
    if(action==ST_ENC_ACTION_MEET){
        /* The contact rows already show the item and capped skill gain. */
        prompt="A ACCEPT? B CANCEL";
        footer="Give up equipment";
    }else if(action==ST_ENC_ACTION_ATTACK)prompt="A ATTACK? B CANCEL";
    else if(action==ST_ENC_ACTION_FLEE)prompt="A FLEE? B CANCEL";
    else if(action==ST_ENC_ACTION_BRIBE)prompt="A BRIBE? B CANCEL";
    else{
        footer=show_consequences(g,action);
        prompt="A ACCEPT? B CANCEL";
    }
    gotoxy(0,12);printf("%s",prompt);
    gotoxy(0,17);printf("%s",footer);
    set_bkg_tile_xy(0u,12u,ST_CTL_A_TILE);
    set_bkg_tile_xy(action==ST_ENC_ACTION_FLEE?8u:action==ST_ENC_ACTION_BRIBE?9u:10u,12u,ST_CTL_B_TILE);
    fill_bkg_rect_attributes(0u,10u,20u,2u,7u);
    fill_bkg_rect_attributes(0u,12u,20u,1u,0u);
    fill_bkg_rect_attributes(0u,17u,20u,1u,7u);
    VBK_REG=VBK_TILES;
}
