/* Real GBDK gameplay and SRAM transaction fixture; not the shipping game.
 * Keep its driver in a disposable switchable bank. The fixed ROM is
 * already crowded by the real game rules, and crt0 only needs a thunk. */
#pragma bank 68
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "sram_gb.h"
#include "career.h"
#include "campaign.h"
#include "achievement_legacy.h"
#include "achievement_live.h"
static STGame game;
static STAchievementState ach;
/* This standalone cartridge owns its fixture directly and does not link
 * the live menu controller. Supply its assignment to the shared map. */
uint8_t st_ach_live_legacy_target(const STGame *g,uint8_t *report) ST_ACH_BANKED {
    return g==&game && ach.assignment.read?st_legacy_target(&ach.assignment,report):ST_SYSTEMS;
}
static STAchAction action;
static STHighScores scores;
#define RAM ((volatile uint8_t *)0xA000u)
static void fail(uint8_t stage){gotoxy(0,1);printf("FAIL: %u",(unsigned)stage);for(;;)wait_vbl_done();}
static void check(uint8_t condition,uint8_t stage){if(!condition)fail(stage);}
/* A separate, disposable history fixture for the actual game's legacy
 * menu test. Prior accomplishment is seeded; the new career must read,
 * accept, fly and claim through real controls. */
static uint32_t legacy_seed;
static void prepare_legacy(void){
    uint32_t seed;char name[21];
    check(st_sram_select_slot(0u),20u);
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,21u);
    memcpy(name,"MIRA VOSS",10u);check(st_career_copy_name(game.commander_name,name),22u);
    st_ach_record(&ach,ST_ACH_CARTOGRAPHER);
    st_ach_record(&ach,ST_ACH_MERCHANT);
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;
    check(st_career_finish(&game,&scores,ST_CAREER_CHARTERED),23u);
    st_ach_observe(&ach,&game);
    /* Prior awards have already been viewed; fixture tests the new story. */
    memcpy(ach.acknowledged,ach.profile,ST_ACH_MASK_BYTES);
    check(st_sram_save_achievement_profile(0u,&game,&scores,&ach),24u);
    for(seed=97002UL;seed<97022UL;seed++){
        check(st_game_new(&game,seed,0u),25u);
        memcpy(name,"ORION VALE",11u);check(st_career_copy_name(game.commander_name,name),26u);
        st_ach_begin(&ach);
        /* This button script flies both legs without buying fuel. */
        if(st_sram_offer_legacy(0u,&ach,&game) &&
            st_travel_distance(&game.galaxy.systems[game.current],
                               &game.galaxy.systems[ach.assignment.target])<=game.fuel/2u)break;
    }
    check(seed<97022UL && ach.assignment.phase==ST_LEGACY_OFFER && !ach.assignment.read,27u);
    legacy_seed=seed;
    check(st_ach_capture_start(&ach,&game,20u),28u);
    game.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
    check(st_sram_save_achievement_profile(0u,&game,&scores,&ach),29u);
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK && ach.assignment.phase==ST_LEGACY_OFFER,30u);
}
/* Use the same generated shop as the host fixture. Leave the actual
 * purchase to the integrated controller test, with the hold unfitted. */
static void check_hold(void){
    uint8_t i,bought;
    uint32_t credits;
    uint16_t fine;
    check(!game.galaxy.systems[14].market.politics && game.galaxy.systems[14].market.tech==5u,47u);
    game.current=14u;st_game_mark_visited(&game,14u);st_game_quotes(&game);
    game.credits=50000UL;
    /* Save the fitted patrol encounter first and the shop second. */
    bought=st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER);
    check(bought==ST_TRADE_OK && st_game_cargo_bays(&game)==17u,49u);
    credits=game.credits;
    game.cargo[ST_GOOD_BLASTERS]=game.cargo[ST_GOOD_CRYSTALS]=1u;
    for(i=0u;i<2u;i++){
        /* Fixed host-checked 94 and 95 rolls straddle the threshold. */
        game.galaxy.rng_state=i?2802362286UL:191089423UL;
        game.encounter.kind=ST_ENC_POLICE;game.encounter.active=1u;
        game.encounter.session.phase=ST_ENC_ACTIVE;
        if(!i){
            STEncounterSession *s=&game.encounter.session;
            s->opponent.kind=ST_ENC_POLICE;s->difficulty=game.difficulty;
            s->player.ship_type=game.ship_type;s->player.hull=s->player.max_hull=game.hull;
            memcpy(s->player.weapon,game.weapon,sizeof(s->player.weapon));
            memcpy(s->player.shield,game.shield,sizeof(s->player.shield));
            s->opponent.ship=s->player;
            game.encounter.arrival_pending=1u;
            check(st_sram_save_achievement_profile(2u,&game,&scores,&ach),48u);
            check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK && game.gadget[0]==ST_GADGET_SMUGGLER,57u);
            game.encounter.arrival_pending=0u;
        }
        fine=st_game_inspection_fine(&game);
        check(fine && st_game_can_conceal(&game),50u);
        check(st_game_encounter_action(&game,ST_ENC_ACTION_INSPECT)==
            (i?ST_ENC_OUTCOME_SEIZED:ST_ENC_OUTCOME_CLEARED),51u+i);
        check(game.credits==credits-(i?fine:0u) && st_game_hold(&game)==(i?0u:2u),53u+i);
    }
    memset(&game.encounter,0,sizeof(game.encounter));
    check(st_game_sell_equipment(&game,ST_EQUIP_GADGET,0u)==ST_TRADE_OK,58u);
    game.credits=50000UL;
    check(st_sram_save_achievement_profile(2u,&game,&scores,&ach),59u);
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK && game.gadget[0]<0,55u);
}
/* Seed two Classic wins for Impossible+ and four for the final skill
 * point. Save each active career before its ending. In the latter profile
 * leave a 24-point captain at Utopia for a real button-driven fifth claim. */
static void prepare_history(uint8_t slot,uint8_t wins){
    STProfileProgress progress;
    uint8_t run,budget;
    char name[10];
    check(st_sram_select_slot(slot),31u);
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,32u);
    st_scores_clear(&scores);
    memcpy(name,"ORBITAL A",sizeof(name));
    for(run=0u;run<=wins;run++){
        if(run==wins && wins==2u)
            check(st_game_new_commander_budget(&game,98014UL,2u,6u,5u,5u,5u,21u),33u);
        else if(run==wins)
            check(st_game_new_commander_budget(&game,97100UL+run,0u,9u,5u,5u,5u,24u),33u);
        else check(st_game_new(&game,97100UL+run,0u),33u);
        name[8]=(char)('A'+run);
        check(st_career_copy_name(game.commander_name,name),34u);
        st_ach_begin(&ach);
        budget=20u;
        if(run==wins && wins==2u){
            /* Allow the controller to inspect each scenario briefing. */
            budget=21u;
            ach.discovered_core=ST_ACH_CORE_SCENARIOS;
            st_ach_record(&ach,ST_ACH_EXPERIMENT);
        }else if(run==wins)budget=24u;
        check(st_ach_capture_start(&ach,&game,budget),35u);
        if(run<wins || wins==4u){
            game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;
            game.days=200u;
        }
        memcpy(ach.acknowledged,ach.profile,ST_ACH_MASK_BYTES);
        check(st_sram_save_achievement_profile(slot,&game,&scores,&ach),36u);
        if(run<wins){
            check(st_career_finish(&game,&scores,ST_CAREER_CHARTERED),37u);
            st_ach_observe(&ach,&game);
            check(st_sram_save_achievement_profile(slot,&game,&scores,&ach),38u);
        }
    }
    ENABLE_RAM;SWITCH_RAM(slot);
    check(st_save_load_progress_slots(&progress,RAM) && progress.moon_victories==wins,39u);
    DISABLE_RAM;
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK && !game.game_over,40u);
    check(!st_ach_has(ach.profile,ST_ACH_LEGEND) && ach.starting_budget==budget,42u);
    if(wins==2u)check_hold();
    check(st_sram_select_slot(0u),41u);
}
/* Slot two has a pending training award. Start at the last hostile
 * contact of a Beginner route. Only the player can earn Close Call. */
static void prepare_escape(void){
    STEncounterSession *s=&game.encounter.session;
    check(st_sram_select_slot(1u),43u);
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,44u);
    check(!st_ach_has(ach.profile,ST_ACH_CLOSE_CALL),45u);
    game.hull=10u;
    game.encounter.active=game.encounter.arrival_pending=1u;
    game.encounter.kind=s->opponent.kind=ST_ENC_PIRATE;
    s->hostile=1u;s->phase=ST_ENC_ACTIVE;s->police_record=game.police_score;
    s->player.ship_type=game.ship_type;s->player.ship_size=1u;
    s->player.hull=game.hull;s->player.max_hull=st_game_hull_max(&game);
    s->player.pilot=s->player.fighter=s->player.engineer=5u;
    memcpy(s->player.weapon,game.weapon,sizeof(s->player.weapon));
    memcpy(s->player.shield,game.shield,sizeof(s->player.shield));
    s->opponent.ship=s->player;
    s->opponent.ship.hull=s->opponent.ship.max_hull;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    check(st_sram_save_achievement_profile(1u,&game,&scores,&ach),46u);
}
void st_ach_core_fixture(void) __banked {
    uint8_t slot,good,marker;uint32_t first,second;
    DISPLAY_ON;
    check(sizeof(STAchAction)<=36u && ST_SAVE_ACH_BYTES==165u && 2u*ST_SAVE_SLOT_BYTES<=8190u,1u);
    ENABLE_RAM;
    /* Disposable emulator cartridge. Only invalidate commit markers. */
    for(slot=0u;slot<4u;slot++){SWITCH_RAM(slot);RAM[0]=0u;RAM[ST_SAVE_SLOT_BYTES]=0u;}
    DISABLE_RAM;st_sram_restore_selected_slot();
    for(slot=0u;slot<4u;slot++){
        check(st_sram_select_slot(slot),18u);st_sram_restore_selected_slot();
        check(st_sram_selected_slot()==slot,19u);
        memset(&ach,0xff,sizeof(ach));st_scores_clear(&scores);
        check(!st_sram_read_achievements(&ach) && st_ach_state_valid(&ach),2u);
        check(st_game_new(&game,93490u+slot,0u),3u);
        check(st_ach_capture_start(&ach,&game,20u),4u);
        check(ST_GADGET_OFFERS(&game)==5u &&
              st_game_equipment_buy_status(&game,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_UNAVAILABLE,56u);
        /* The banked name helper cannot read a literal in bank 68.
         * Stage it in caller WRAM, then verify the actual copied bytes. */
        {
            char name[10];
            memcpy(name,"CORE TEST",sizeof(name));
            check(st_career_copy_name(game.commander_name,name) &&
                  strcmp(game.commander_name,name)==0,5u);
        }
        check(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&ach),6u);
        ENABLE_RAM;SWITCH_RAM(slot);check(st_save_slot_valid(RAM,&first),6u);DISABLE_RAM;
        st_ach_action_capture(&action,&game,ST_ACH_ACT_SELL,ST_GOODS);
        check(st_game_sell(&game,ST_GOODS,1u)!=ST_TRADE_OK,7u);
        st_ach_action_commit(&ach,&action,&game,0u,0u,0);
        check(!st_ach_has(ach.profile,ST_ACH_OPEN_BUSINESS),8u);
        if(slot&1u){st_ach_training_complete(&ach);}
        else{
            for(good=0u;good<ST_GOODS;good++){
                st_ach_action_capture(&action,&game,ST_ACH_ACT_BUY,good);
                if(st_game_buy(&game,good,1u)==ST_TRADE_OK)break;
            }
            check(good<ST_GOODS,9u);
            st_ach_action_commit(&ach,&action,&game,1u,0u,0);
            check(st_ach_has(ach.profile,ST_ACH_OPEN_BUSINESS),10u);
        }
        check(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&ach),11u);
        ENABLE_RAM;SWITCH_RAM(slot);
        check(st_save_slot_valid(RAM+ST_SAVE_SLOT_BYTES,&second) && second==first+1u,11u);
        marker=RAM[ST_SAVE_SLOT_BYTES+3u];RAM[ST_SAVE_SLOT_BYTES+3u]=0u;DISABLE_RAM;
        check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,12u);
        check(!st_ach_has(ach.profile,ST_ACH_OPEN_BUSINESS) && !st_ach_has(ach.profile,ST_ACH_FLIGHT_SCHOOL),13u);
        ENABLE_RAM;SWITCH_RAM(slot);RAM[ST_SAVE_SLOT_BYTES+3u]=marker;DISABLE_RAM;
        check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,14u);
        check(st_ach_has(ach.profile,slot&1u?ST_ACH_FLIGHT_SCHOOL:ST_ACH_OPEN_BUSINESS),15u);
    }
    for(slot=0u;slot<4u;slot++){
        check(st_sram_select_slot(slot) && st_sram_read_achievements(&ach),16u);
        check(st_ach_has(ach.profile,ST_ACH_FLIGHT_SCHOOL)==(slot&1u) &&
              st_ach_has(ach.profile,ST_ACH_OPEN_BUSINESS)==!(slot&1u),17u);
    }
    prepare_escape();
    prepare_legacy();
    prepare_history(2u,2u);
    prepare_history(3u,4u);
    DISABLE_RAM;gotoxy(0,1);printf("ACH CORE PASS");
    gotoxy(0,3);printf("4 SLOTS / 2 COPIES");gotoxy(0,5);printf("165 BYTE EXTENSION");
    gotoxy(0,7);printf("LEGACY READY        "); /* erase galaxy progress suffix */
    gotoxy(0,9);printf("IMP+ READY          ");
    /* Emit a second, assisted start for the dispatch controller test.
     * Keep the same map and the original Classic fixture available. */
    while(!(joypad()&J_A))wait_vbl_done();
    check(st_sram_load_achievement_profile(&game,&ach)==ST_RESTORE_OK,60u);
    st_ach_begin(&ach);
    check(st_game_new_commander_budget(&game,legacy_seed,0u,6u,5u,5u,5u,21u),64u);
    strcpy(game.commander_name,"ORION VALE");
    game.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
    check(st_ach_capture_start(&ach,&game,21u),61u);
    check(st_sram_offer_legacy(0u,&ach,&game) && st_legacy_delivery(&ach.assignment),62u);
    check(st_sram_save_achievement_profile(0u,&game,&scores,&ach),63u);
    gotoxy(0,11);printf("COURIER READY");
    for(;;)wait_vbl_done();
}

void main(void) __nonbanked {
    st_ach_core_fixture();
    for(;;)wait_vbl_done();
}
