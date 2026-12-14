#ifndef ST_CAREER_UI_H
#define ST_CAREER_UI_H
#include "career.h"
#ifdef ST_MOON_FINALE_PREVIEW
void st_draw_credit_amount(uint32_t value) __banked;
#endif
void st_draw_save_slots(uint8_t selected) __banked;
void st_draw_rankings(const STHighScores *scores) __banked;
void st_draw_score_percent(int32_t points) __banked;
#ifdef ST_ACHIEVEMENT_REVIEW
/* Bridge to the standard circular action footer until the shared
 * trade-panel controls land on main. No caller-bank string pointers. */
enum { ST_SETUP_FOOTER_BLOCKED,ST_SETUP_FOOTER_REVIEW,ST_SETUP_FOOTER_CONFIRM,ST_SETUP_FOOTER_UNUSED,ST_SETUP_FOOTER_GUIDE };
void st_draw_setup_action_footer(uint8_t prompt) __banked;
void st_draw_challenge_brief(void) __banked;
void st_draw_unused_points(void) __banked;
#endif
void st_draw_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t selection,uint8_t remaining,const char *name) __banked;
void st_update_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t previous,uint8_t selection,uint8_t remaining,uint8_t old_remaining) __banked;
void st_draw_career(const STGame *game,uint8_t retire) __banked;
/* Neutral failed-result view; discard selects the explicit leave prompt.
 * The saved checkpoint is loaded only by Continue after returning to Title. */
void st_draw_unsaved_result(uint8_t discard,uint8_t has_checkpoint) __banked;
void st_draw_career_ending(const STGame *g) __banked;
void st_draw_lifetime(const STGame *g) __banked;
void st_draw_commander_stats(const STGame *game) __banked;
void st_draw_installed_gear(const STGame *game) __banked;
void st_name_editor_begin(uint32_t seed) __banked;
void st_name_picker_prepare(char *name,uint32_t seed,uint8_t has_save) __banked;
/* Same-mode edits publish only the changed fields; rebuild on mode change. */
enum { ST_NAME_STAY,ST_NAME_EXIT,ST_NAME_REBUILD };
uint8_t st_name_editor_key(char *name,uint8_t key) __banked;
void st_draw_name_editor(void) __banked;
#endif
