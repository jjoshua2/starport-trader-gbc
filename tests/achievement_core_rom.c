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
static STGame game;
static STAchievementState ach;
static STAchAction action;
static STHighScores scores;
#define RAM ((volatile uint8_t *)0xA000u)
static void fail(uint8_t stage){gotoxy(0,1);printf("FAIL: %u",(unsigned)stage);for(;;)wait_vbl_done();}
static void check(uint8_t condition,uint8_t stage){if(!condition)fail(stage);}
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
    DISABLE_RAM;gotoxy(0,1);printf("ACH CORE PASS");
    gotoxy(0,3);printf("4 PROFILES / 2 COPIES");gotoxy(0,5);printf("165 BYTE EXTENSION");
    for(;;)wait_vbl_done();
}

void main(void) __nonbanked {
    st_ach_core_fixture();
    for(;;)wait_vbl_done();
}
