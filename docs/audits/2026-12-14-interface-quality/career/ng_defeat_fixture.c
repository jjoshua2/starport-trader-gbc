/* Audit-only fixture adapter; unmodified shipping renderer and rules.
 * Start from the existing genuine 21-point NG+ terminal fixture and apply
 * the same preterminal contact helper as the ordinary native defeat suite.
 * The actual ROM must perform the lethal round, finish and rank the loss. */
#define main st_audit_original_planner_main
#include "../../tests/emulator_quest_planner.c"
#undef main
int main(void){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES*ST_SAVE_RAM_BANKS];
    STGame g,restored;
    STAchievementState ach,checked;
    STHighScores scores;
    if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) ||
       !st_save_recover_achievements(&g,&ach,ram) ||
       !st_save_load_scores_slots(&scores,ram) || ach.starting_budget!=21u ||
       !st_test_terminal_defeat(&g))return 1;
    st_ach_observe(&ach,&g);
    memcpy(ach.acknowledged,ach.profile,ST_ACH_MASK_BYTES);
    if(!st_save_store_achievement_slots(ram,&g,&scores,&ach) ||
       !st_save_store_achievement_slots(ram,&g,&scores,&ach) ||
       !st_save_recover_achievements(&restored,&checked,ram) ||
       memcmp(&g,&restored,sizeof(g)) || memcmp(&ach,&checked,sizeof(ach)))return 1;
    return fwrite(ram,1,sizeof(ram),stdout)==sizeof(ram)?0:1;
}
