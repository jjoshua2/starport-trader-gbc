/* Private controller/render boundary. No persistent fields or copied game state.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ST_MAIN_SCREEN_H
#define ST_MAIN_SCREEN_H
#include "game.h"
#include "bank_ui.h"
#include "main_game.h"

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP, PAGE_SHIP_LIST, PAGE_SHIP_CONFIRM, PAGE_GEAR_LIST, PAGE_GEAR_CONFIRM, PAGE_GEAR_SELL, PAGE_GEAR_SELL_CONFIRM, PAGE_SETUP, PAGE_ENCOUNTER, PAGE_ENDING, PAGE_BANK, PAGE_CAREER, PAGE_RETIRE, PAGE_RANKINGS, PAGE_RESTART, PAGE_COVERAGE };
enum { PAGE_PORT_REPORT = 30, PAGE_FLIGHT_HELP, PAGE_CREW, PAGE_SPECIAL, PAGE_QUEST_LOG, PAGE_NEWS, PAGE_ROSTER, PAGE_AVERAGE, PAGE_FLIGHT_OPTIONS, PAGE_NAME, PAGE_STATS, PAGE_SLOT_SELECT, PAGE_EQUIPMENT_OVERVIEW, PAGE_BANK_AMOUNT, PAGE_SERVICE, PAGE_SERVICE_TIP, PAGE_TRACK };
#ifdef ST_ACHIEVEMENT_REVIEW
#define PAGE_LEGACY 48u
#define PAGE_NG_RANKINGS 49u
#define PAGE_BONUS_CONFIRM 50u
#define PAGE_CHALLENGE_CONFIRM 51u
#define PAGE_LEVEL_GUIDE 52u
#define PAGE_POD 59u
#define PAGE_QUICK 60u
#define PAGE_SELL_ALL 61u
#define PAGE_SWAP 62u
extern uint8_t st_main_guide_level;
void st_refresh_setup_limits(void) ST_MAIN_BANKED;
void st_setup_next_captain(void) ST_MAIN_BANKED;
uint8_t st_setup_valid(void) ST_MAIN_BANKED;
uint8_t st_edit_setup(uint8_t key,uint8_t previous) ST_MAIN_BANKED;
extern uint8_t st_main_setup_budget,st_main_setup_max_difficulty;
extern uint8_t st_main_setup_choices,st_main_setup_choice,st_main_setup_scenario;
#endif
#define PAGE_LIFETIME 53u
#define PAGE_RESULT_UNSAVED 54u
#define PAGE_RESULT_DISCARD 55u
extern STGame st_main_game;
extern STHighScores st_main_scores;
extern uint8_t st_main_page;
extern uint8_t st_main_menu_item;
extern uint8_t st_main_good;
extern uint8_t st_main_target;
extern uint8_t st_main_tab_sell;
extern uint8_t st_main_market_profit;
extern uint8_t st_main_quantity;
#ifdef ST_TITLE_ART_PREVIEW
extern uint8_t st_main_title_menu;
#endif
extern uint8_t st_main_jump_mode;
extern uint8_t st_main_average_difference;
extern uint8_t st_main_map_local;
extern uint8_t st_main_track_cursor;
extern uint8_t st_main_tracked_world;
extern uint8_t st_main_dumping;
extern uint8_t st_main_setup_difficulty;
extern uint8_t st_main_setup_selection;
extern uint8_t st_main_setup_skills[4];
extern char st_main_setup_name[ST_SCORE_MAX_NAME+1u];
extern uint8_t st_main_saved_game_status;
extern uint8_t st_main_resume_failed;
extern uint8_t st_main_slot_cursor;
extern uint8_t st_main_restart_origin;
extern uint8_t st_main_arrival_frames,st_main_final_frames;
extern uint8_t st_main_terminal_report_roundtrip;
extern uint16_t st_main_drawn_encounter_round;
extern uint8_t st_main_enc_feedback;
extern uint8_t st_main_enc_choice;
extern uint8_t st_main_enc_good;
extern uint8_t st_main_enc_confirm;
extern uint8_t st_main_enc_auto;
extern uint8_t st_main_enc_last_action;
extern uint8_t st_main_bank_feedback;
extern uint8_t st_main_warp_error;
extern STBankAmount st_main_bank_edit;
extern uint8_t st_main_coverage_feedback;
extern uint8_t st_main_ship_menu;
extern uint8_t st_main_chosen_ship;
extern uint8_t st_main_gear_category;
extern uint8_t st_main_gear_item;
extern uint8_t st_main_gear_slot;
/* Separate from the fitted-overview caller: Sell may return to Buy. */
extern uint8_t st_main_gear_manage_return;
extern uint8_t st_main_ship_feedback;
extern uint8_t st_main_ship_keep;
extern uint8_t st_main_ship_details;
extern uint8_t st_main_service_choice;
extern uint8_t st_main_service_done;
extern uint8_t st_main_tip_yes;
extern uint8_t st_main_sell_category;
extern uint8_t st_main_crew_role;
extern uint8_t st_main_campaign_feedback;
extern uint8_t st_main_quest_cursor;
extern uint8_t st_main_quest_count;
extern uint8_t st_main_quest_id;
extern uint8_t st_main_quest_return;
/* Only the Quest Log's temporary Navigator visit returns to its card. */
extern uint8_t st_main_quest_map_return;
#ifdef ST_ACHIEVEMENT_REVIEW
extern uint8_t st_main_legacy_return;
#endif
extern uint8_t st_main_news_index;
extern uint8_t st_main_news_feedback;
extern uint8_t st_main_flight_option;
extern uint8_t st_main_roster_selected;
extern uint8_t st_main_roster_confirm;
extern uint8_t st_main_roster_feedback;

uint8_t st_main_setup_points_remaining(void) ST_MAIN_BANKED;
uint8_t st_main_ship_item_count(void) ST_MAIN_BANKED;
uint8_t st_main_max_trade_quantity(void) ST_MAIN_BANKED;
uint16_t st_main_trade_price(void) ST_MAIN_BANKED;
void st_main_menu_audio(uint8_t key) ST_MAIN_BANKED;
void st_main_draw(void) ST_MAIN_BANKED;
void st_main_quest_key(uint8_t key) ST_MAIN_BANKED;
#endif
