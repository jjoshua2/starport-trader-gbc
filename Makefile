# GBDK-2020 for .gbc build; GCC/Clang for market unit tests
CC = cc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -Isrc
GBDK_HOME ?= $(HOME)/gbdk
LCC = $(GBDK_HOME)/bin/lcc
# Optional diagnostic builds: GBC_CPPFLAGS=-DST_FORCE_NORMAL_SPEED or -DST_RNG_LEGACY.
GBC_CPPFLAGS ?=
# Fresh per-source objects, linked in original order; set 1 for original serial lcc.
GBC_JOBS ?= 4
# 4 MiB stays within ordinary GBDK 8-bit MBC5 banking. For smaller
# development builds use ROM_BANKS=32/64/128 with a distinct ROM path.
ROM_BANKS ?= 256
ifeq ($(filter $(ROM_BANKS),32 64 128 256),)
$(error ROM_BANKS must be 32, 64, 128 or 256)
endif
# Proposed shipping clock: permanent native CGB double speed on the full
# 4 MiB profile. Historical test-* comparison targets and smaller diagnostic
# builds retain loading-only turbo unless explicitly overridden.
# Prefer distinct ROM paths for A/B evidence; reused paths are checked
# against their effective compiler configuration before every ROM build.
CLOCK_POLICY ?= $(if $(filter 256,$(ROM_BANKS)),$(if $(filter-out test-emulator-parallel test-career-replay test-preview-career,$(filter test-%,$(MAKECMDGOALS))),loading-only,double),loading-only)
export CLOCK_POLICY
ifeq ($(CLOCK_POLICY),double)
# Preserve the existing explicit forced-normal diagnostic and legacy
# ST_ALWAYS_DOUBLE_SPEED flag. Neither introduces a runtime setting.
ifeq (,$(filter -DST_FORCE_NORMAL_SPEED -DST_ALWAYS_DOUBLE_SPEED,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_ALWAYS_DOUBLE_SPEED
endif
else ifneq ($(CLOCK_POLICY),loading-only)
$(error CLOCK_POLICY must be double or loading-only)
endif
CLOCK_TEST_ENV = ST_TEST_ALWAYS_DOUBLE_SPEED=$(if $(filter -DST_ALWAYS_DOUBLE_SPEED,$(GBC_CPPFLAGS)),1,0)
# Full-size cartridges use the owner-approved eight landed spaceports.
# Retain an explicit legacy diagnostic and the 32-bank development build.
# Append even to command-line GBC_CPPFLAGS so unrelated A/B flags do not
# silently revert the UI. An explicit T0-only preview remains available.
ifneq ($(ROM_BANKS),32)
ifeq (,$(findstring -DST_LEGACY_PORTS,$(GBC_CPPFLAGS))$(findstring -DST_FRONTIER_PREVIEW,$(GBC_CPPFLAGS))$(findstring -DST_ALL_PORTS_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_ALL_PORTS_PREVIEW
endif
endif
# The quantity dialog shares render bank 31 in the compact build.
# Extended builds keep it in its own bank.
ifneq ($(ROM_BANKS),32)
override GBC_CPPFLAGS += -DST_TRADE_DIALOG_BANK63
endif
# Full-size production cartridges use the integrated planetary scenes and
# their shared thin/medium story font. Preserve small-ROM and explicitly
# selected legacy builds. Historical single-feature A/B review targets
# default to the legacy profile and propagate it to their recursive builds.
QUEST_ART ?= $(if $(filter test-%-review,$(MAKECMDGOALS)),0,1)
export QUEST_ART
# Full-size production profile uses the approved title. Historical A/B
# reviews keep the legacy title unless explicitly opting in.
TITLE_ART ?= $(QUEST_ART)
export TITLE_ART
# Include the Utopia descent on full-size story cartridges. Preserve the
# independent old/new ROMs and compact builds used for comparisons.
MOON_FINALE ?= $(QUEST_ART)
export MOON_FINALE
ifeq ($(ROM_BANKS):$(MOON_FINALE),256:1)
ifeq (,$(findstring -DST_MOON_FINALE_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_MOON_FINALE_PREVIEW
endif
endif
# Enable verified planet-wide idle preparation on the full production
# profile. Historical review builds retain their old feature selection;
# LOCAL_PRECACHE=0 supplies a synchronous diagnostic/control cartridge.
LOCAL_PRECACHE ?= $(QUEST_ART)
export LOCAL_PRECACHE
ifeq ($(ROM_BANKS),256)
ifeq ($(LOCAL_PRECACHE),1)
ifeq (,$(findstring -DST_LOCAL_PRECACHE_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_LOCAL_PRECACHE_PREVIEW
endif
endif
endif
# The same-clock native benchmark validated up to three bounded work
# units per idle frame. Preserve the historical one-slice control and
# loading-only fallback. Derive from the effective flag, including the
# explicit ST_ALWAYS_DOUBLE_SPEED diagnostic, not just CLOCK_POLICY.
LOCAL_PRECACHE_SLICES ?= $(if $(filter -DST_ALWAYS_DOUBLE_SPEED,$(GBC_CPPFLAGS)),3,1)
export LOCAL_PRECACHE_SLICES
ifeq ($(filter $(LOCAL_PRECACHE_SLICES),1 3),)
$(error LOCAL_PRECACHE_SLICES must be 1 or 3)
endif
ifeq ($(LOCAL_PRECACHE_SLICES),3)
ifeq ($(ROM_BANKS),256)
ifeq ($(LOCAL_PRECACHE),1)
ifneq (,$(filter -DST_ALWAYS_DOUBLE_SPEED,$(GBC_CPPFLAGS)))
ifeq (,$(filter -DST_LOCAL_PRECACHE_MULTISLICE,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_LOCAL_PRECACHE_MULTISLICE
endif
endif
endif
endif
endif
# Full production uses the tested joint map renderer.
# LOCAL_CHART_FAST=0 retains the previous layout and discard path;
# historical microbenchmarks already set LOCAL_PRECACHE=0.
LOCAL_CHART_FAST ?= $(LOCAL_PRECACHE)
export LOCAL_CHART_FAST
ifeq ($(ROM_BANKS),256)
ifeq ($(LOCAL_CHART_FAST),1)
ifeq (,$(findstring -DST_LOCAL_PACKED_CACHE_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_LOCAL_PACKED_CACHE_PREVIEW
endif
ifeq (,$(findstring -DST_LOCAL_PARTIAL_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_LOCAL_PARTIAL_PREVIEW
endif
ifeq (,$(findstring -DST_LOCAL_RESIDENT_FONT_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_LOCAL_RESIDENT_FONT_PREVIEW
endif
endif
endif
# Retain the galactic base planes during the same planet visit.
# Historical renderer comparisons use LOCAL_PRECACHE=0 and therefore
# keep the previous per-entry behavior; override explicitly if needed.
GALAXY_VISIT_CACHE ?= $(LOCAL_PRECACHE)
export GALAXY_VISIT_CACHE
ifeq ($(ROM_BANKS),256)
ifeq ($(GALAXY_VISIT_CACHE),1)
ifeq (,$(findstring -DST_MAP_VISIT_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_MAP_VISIT_PREVIEW
endif
endif
endif
ifeq ($(ROM_BANKS),256)
ifeq ($(TITLE_ART),1)
ifeq (,$(findstring -DST_TITLE_ART_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_TITLE_ART_PREVIEW
endif
endif
endif
ifeq ($(ROM_BANKS),256)
ifeq ($(QUEST_ART),1)
ifeq (,$(findstring -DST_ALL_QUEST_ART,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_ALL_QUEST_ART
endif
endif
endif
# Skip the redundant full tile-map erase for the complete market packet.
# Explicit MARKET_DIRECT=0 retains the previous entry path.
# Historical LOCAL_PRECACHE=0 microbenchmarks remain isolated.
MARKET_DIRECT ?= $(LOCAL_PRECACHE)
export MARKET_DIRECT
ifeq ($(ROM_BANKS),256)
ifeq ($(MARKET_DIRECT),1)
ifeq (,$(findstring -DST_MARKET_DIRECT_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_MARKET_DIRECT_PREVIEW
endif
endif
endif
# Newspaper row publication and regional scan are independently reversible.
# Keep historical microbenchmark profiles unchanged.
NEWS_ROW ?= $(LOCAL_PRECACHE)
NEWS_SCAN ?= $(NEWS_ROW)
export NEWS_ROW NEWS_SCAN
ifeq ($(ROM_BANKS),256)
ifeq ($(NEWS_ROW),1)
ifeq (,$(findstring -DST_NEWS_ROW_PREVIEW,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_NEWS_ROW_PREVIEW
endif
endif
ifeq ($(NEWS_SCAN),1)
override GBC_CPPFLAGS += -DST_NEWS_SCAN_PREVIEW
endif
endif
# The same explicit switch still supports all-on compact diagnostic builds.
ifneq (,$(findstring -DST_ALL_QUEST_ART,$(GBC_CPPFLAGS)))
override GBC_CPPFLAGS += -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8 -DST_WIDE_QUEST_BATCH9 -DST_WIDE_QUEST_BATCH10
# Explicit expectations, not inferred from the pixels under test. Dedicated
# A/B scripts set their own per-variant environment as before.
QUEST_TEST_ENV = STORY_FONT_REVIEW=1 STORY_WIDE_REVIEW=1 STORY_JAREK_REVIEW=1 STORY_EXPERIMENT_REVIEW=1 STORY_QUEST_OFFERS_REVIEW=1 $(foreach n,2 3 4 5 6 7 8 9 10,STORY_QUEST_BATCH$(n)_REVIEW=1)
endif
ifneq (,$(findstring -DST_MOON_FINALE_PREVIEW,$(GBC_CPPFLAGS)))
QUEST_TEST_ENV += ST_TEST_MOON_FINALE=1
endif
# Explicit font-layout expectation for gameplay tests.
ifneq (,$(findstring -DST_LOCAL_RESIDENT_FONT_PREVIEW,$(GBC_CPPFLAGS)))
ifneq (,$(findstring -DST_UI_FONT_PREVIEW,$(GBC_CPPFLAGS)))
QUEST_TEST_ENV += ST_LOCAL_RESIDENT_FONT_TEST=1
endif
endif
# Full art is capacity-dependent even in recursive A/B builds.
override GBC_CPPFLAGS := $(filter-out -DST_NEWS_FULL_ART,$(GBC_CPPFLAGS))
ifneq (,$(filter $(ROM_BANKS),128 256))
override GBC_CPPFLAGS += -DST_NEWS_FULL_ART
endif
ROM = build/starport-trader-preview.gbc
GAME_SOURCES = src/lifetime.c src/original_market.c src/galaxy.c src/galaxy_start.c src/quest_seed.c src/quest_scan.c src/game.c src/bank_rules.c \
    src/encounter_game.c src/encounter_trade.c src/encounter_policy.c src/encounter_rules.c src/opponent.c src/encounter_session.c src/arrival.c \
    src/ship_catalog.c src/shipyard.c src/service_quote.c src/crew.c src/recovery.c src/campaign.c src/news.c src/news_personal.c src/mercenary.c src/cargo_quests.c src/trade_screen.c src/boss_quests.c src/experiment.c src/rare_encounters.c
PROFILE_SOURCES = $(GAME_SOURCES) src/save_codec.c src/score_rules.c src/career.c
CAREER_ROUTE_SOURCES = src/map_projection.c src/quest_targets.c tests/career_route.c
CAREER_REPLAY_PLANNER = build/career-replay-planner
PYTHON ?= python3
.PHONY: all test test-emulator-parallel profile-startup test-quest-hash-parity test-rng-register-latency test-start-grid-latency test-quest-distance-latency test-rng-latency test-career-replay test-preview-career clean reference-check
all: $(ROM)
$(ROM): src/save_crc_table.c src/quest_seed.c src/quest_scan.c src/main_entry.c src/main_game.h src/main.c src/market_actions.c src/market_actions.h src/original_market.c src/original_market.h src/galaxy.c src/galaxy_start.c src/galaxy.h src/galaxy_grid.h src/game.c src/game.h src/bank_rules.c src/bank_rules.h src/ship_catalog.c src/ship_catalog.h src/shipyard.c src/map_projection.c src/quest_targets.c src/map_projection.h src/galaxy_render.c src/galaxy_render.h src/local_chart_font_data.c src/local_chart_font_data.h src/local_chart.c src/local_chart.h src/local_chart_pack.h src/local_chart_raster.c src/local_chart_raster.h src/local_chart_prepare.c src/local_chart_prepare.h src/local_chart_cache.c src/local_chart_cache.h src/local_chart_markers.c src/local_chart_markers.h src/local_chart_font.h src/ui_font_tiles.h src/save_codec.c src/save_codec.h src/sram_gb.c src/sram_gb.h src/sram_metadata.c src/encounter_game.c src/encounter_game.h src/encounter_rules.c src/encounter_rules.h src/opponent.c src/opponent.h src/encounter_session.c src/encounter_session.h
	mkdir -p build
	$(PYTHON) scripts/build_gbc.py --jobs $(GBC_JOBS) -- "$(LCC)" $(GBC_CPPFLAGS) -Wl-m -Wl-j -Wm-yC -Wm-ynSTARPORTTRADER -Wm-yt0x1B -Wm-yo$(ROM_BANKS) -Wm-ya4 -o $(ROM) $(filter %.c,$^)
# Reusing one output across ordinary and historical test targets must not
# silently reuse a cartridge built with different effective flags. A real
# per-output stamp changes mtime only when the compiler command changes.
# The phony prerequisite checks it on every invocation; identical config
# leaves ROM and linker outputs untouched. The stamp is not a C source.
.PHONY: FORCE_ROM_CONFIG
$(ROM).build-config: FORCE_ROM_CONFIG
	@mkdir -p "$(@D)"
	@printf '%s\n' "$(LCC)" $(GBC_CPPFLAGS) -Wm-yo$(ROM_BANKS) > "$@.tmp"
	@if cmp -s "$@.tmp" "$@"; then rm "$@.tmp"; else mv -f "$@.tmp" "$@"; fi
$(ROM): $(ROM).build-config scripts/build_gbc.py Makefile
# One player cartridge. Classic, NG+ and Frontier share the profile and ROM.
# Pre-expansion planners and A/B benchmarks use the old layout as an oracle
# only. Smaller probe cartridges cannot contain the complete bank set.
CLASSIC_REFERENCE ?= $(if $(filter test-% profile-%,$(MAKECMDGOALS)),1,0)
ifeq ($(ROM_BANKS):$(CLASSIC_REFERENCE),256:0)
override GBC_CPPFLAGS += -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW
# Separate data banks for the two sets of five 160x48 panoramas.
# These temporary C sources are compiled directly into the review ROM.
build/brief_%.c: scripts/build_briefings.py
	@mkdir -p build
	$(PYTHON) $< $* $@
build/frontier_tiles.h: scripts/frontier_tiles.py scripts/frontier_gallery.py
	@mkdir -p build
	$(PYTHON) $<
$(ROM): src/flight_loop.c src/flight_loop.h src/loop_panel.c src/loop_rules.c src/loop_rules.h
$(ROM): src/pilot_ui.c src/pilot_ui.h src/pod_ui.c src/pod_ui.h src/pod_tiles.h src/pod_rescue.c src/pod_rescue_tiles.h
$(ROM): src/frontier.c src/frontier.h src/frontier_state.h src/frontier_ui.c src/frontier_draw.c src/frontier_ui.h src/frontier_art.c src/frontier_gallery.c build/frontier_tiles.h
$(ROM): src/achievement_brief.c build/brief_classic.c build/brief_challenge.c
$(ROM): src/achievement_explore.c src/achievement_explore.h src/achievement_explore_gb.c
$(ROM): src/achievement_state.c src/achievement_state.h src/achievement_catalog.h src/achievement_catalog.def src/achievement_save.c src/achievement_save.h src/achievement_ui.c src/achievement_ui.h src/achievement_skin.c src/achievement_skin.h src/achievement_badges.c src/achievement_ui_gb.c src/achievement_ui_gb.h src/achievement_live.c src/achievement_live.h src/achievement_browser_gb.c src/achievement_notice_gb.c src/achievement_controller.c src/achievement_controller.h src/achievement_legacy.c src/achievement_legacy.h src/achievement_legacy_gb.c src/achievement_rank.c src/achievement_rank.h src/achievement_rank_gb.c
endif
$(ROM): src/lifetime.c src/lifetime.h src/lifetime_ui.c src/profile_carry.c src/profile_carry.h src/arrival.c src/encounter_policy.c src/encounter_trade.c
$(ROM): src/audio.c src/audio.h src/audio_score.h src/main_screen.h src/main_render.c
$(ROM): src/encounter_ui.c src/combat_options_ui.c src/encounter_ui.h src/wram_copy.h
ifneq (,$(findstring -DST_WIDE_DIRECT_DMA,$(GBC_CPPFLAGS)))
# The data-only bank-17 module precedes the renderer in link order.
$(ROM): src/battle_wide_data.c
endif
$(ROM): src/cinematic.c src/cinematic.h src/condition_gauge.h src/cinematic_tiles.h src/encounter_tiles.h src/battle_tiles.h src/battle_scene_art.c src/contact_sky.h src/battle_style.c src/battle_wide.c src/wide_battle_tiles.h src/wide_mask_decode.h src/tile_codec.h
ifneq (,$(findstring -DST_TITLE_ART_PREVIEW,$(GBC_CPPFLAGS)))
ifeq ($(filter $(ROM_BANKS),128 256),)
$(error Title art preview requires ROM_BANKS >= 128)
endif
$(ROM): src/title_art.c src/title_art_tiles.h
endif
$(ROM): src/arrival_vista.c src/arrival_vista.h src/arrival_vista_draw.h src/arrival_vista_1.c src/arrival_vista_2.c src/arrival_vista_3.c src/arrival_vista_0_tiles.h src/arrival_vista_1_tiles.h src/arrival_vista_2_tiles.h src/arrival_vista_3_tiles.h
$(ROM): src/hangar.c src/hangar.h src/hangar_tiles.h src/dock_hull.c src/dock_hull.h src/dock_hull_tiles.h src/dock_nameplate_tiles.h src/docked_landscape.c src/docked_landscape.h src/docked_landscape_tiles.h src/hub_terminal_data.c src/hub_landscape.c src/hub_landscape.h src/hub_landscape_tiles.h src/hub_terminal_renderer.h
ifneq (,$(findstring -DST_FRONTIER_PREVIEW,$(GBC_CPPFLAGS))$(findstring -DST_ALL_PORTS_PREVIEW,$(GBC_CPPFLAGS)))
$(ROM): src/hub_frontier_data.c src/hub_frontier.c src/frontier_port_tiles.h
endif
ifneq (,$(findstring -DST_ALL_PORTS_PREVIEW,$(GBC_CPPFLAGS)))
ifeq ($(ROM_BANKS),32)
$(error All-port review requires ROM_BANKS >= 64)
endif
# Data precedes code within each bank to retain 16-byte DMA alignment.
$(ROM): src/hub_regional_renderer.h src/hub_port_1_data.c src/hub_port_1.c src/port_1_tiles.h \
    src/hub_port_2_data.c src/hub_port_2.c src/port_2_tiles.h \
    src/hub_port_3_data.c src/hub_port_3.c src/port_3_tiles.h \
    src/hub_port_4_data.c src/hub_port_4.c src/port_4_tiles.h \
    src/hub_port_5_data.c src/hub_port_5.c src/port_5_tiles.h \
    src/hub_port_6_data.c src/hub_port_6.c src/port_6_tiles.h src/hub_regional_dispatch.c
endif
$(ROM): src/ship_showcase.c src/ship_showcase.h src/showcase_art_0.c src/showcase_art_1.c src/showcase_tiles_0.h src/showcase_tiles_1.h src/showcase_unpack.h
$(ROM): src/crew.c src/crew.h
$(ROM): src/station.c src/panels.c src/panel_draw.h src/station_tiles.h src/drill_tiles.h src/switch_tiles.h
$(ROM): src/genesis.c src/genesis_tiles.h src/approach.h src/approach.c src/sunset_tiles.h
$(ROM): src/flight_help.c src/flight_practice.c src/flight_practice.h src/story_frame.c src/story_frame.h
$(ROM): src/dry_dock.c src/dry_dock_tiles.h src/dry_dock_font.h
$(ROM): src/save_prompt.c src/terminal_details.c src/terminal_trim.h src/port_ui.c src/port_ui.h src/port_report_tiles.h src/bank_ui.c src/bank_ui.h src/finance_art.c src/bank_hall_tiles.h src/ui_colors.c src/ui_colors.h src/service_quote.c src/service_quote.h src/service_ui.c src/service_ui.h src/service_tip_ui.c src/ui_font.h
ifneq (,$(findstring -DST_UI_FONT_PREVIEW,$(GBC_CPPFLAGS)))
$(ROM): src/ui_font.c src/ui_font_tiles.h
endif
# Graphical action prompts and trade panels are used by both fonts.
$(ROM): src/ui_controls.c src/ui_controls.h src/trade_panels.h src/trade_panel_tiles.h src/equipment_panel_tiles.h
$(ROM): src/console_art.c src/console_art.h src/registry_tiles.h src/navigator_plate.h
$(ROM): src/voyage_ui.c src/public_activity.h
$(ROM): src/market_profit_ui.c src/market_profit_ui.h src/market_profit_math.h src/market_profit_tiles.h
$(ROM): src/trade_render.c src/trade_render.h src/trade_screen.c src/trade_screen.h src/trade_dialog_ui.c src/trade_dialog_ui.h src/ui_text_row.h
$(ROM): src/career.c src/career.h src/score_rules.c src/score_rules.h
$(ROM): src/ending_art.c src/ending_art.h src/ending_tiles.h src/homecoming.c src/fallout.c src/final_canvas.h src/homecoming_tiles.h src/fallout_tiles.h
$(ROM): src/captain_names.c src/captain_names.h src/captain_name_ui.c
$(ROM): src/recovery.c src/recovery.h
$(ROM): src/departure_guidance.c src/departure_guidance.h
$(ROM): src/campaign.c src/campaign.h src/campaign_ui.c src/campaign_ui.h src/quest_log_ui.c src/quest_log_tiles.h src/quest_navigation.c
$(ROM): src/event_art.c src/event_art.h src/event_tiles.h src/quest_scene_routes.h src/quest_scene_legacy_text.h src/quest_scene_dynamic.h
include scripts/quest_scene_sources.mk
QUEST_ENABLED_FLAGS := $(foreach flag,$(QUEST_SCENE_FLAGS),$(if $(findstring -D$(flag),$(GBC_CPPFLAGS)),$(flag)))
ifneq ($(strip $(QUEST_ENABLED_FLAGS)),)
ifeq ($(ROM_BANKS),32)
$(error Wide quest scenes require ROM_BANKS >= 64)
endif
ifeq (,$(findstring -DST_STORY_MEDIUM_HEADINGS,$(GBC_CPPFLAGS)))
$(error Wide quest scenes require ST_STORY_MEDIUM_HEADINGS)
endif
ifeq (,$(findstring -DST_UI_FONT_PREVIEW,$(GBC_CPPFLAGS)))
$(error Wide quest scenes require ST_UI_FONT_PREVIEW)
endif
$(ROM): src/quest_offer_draw.h $(foreach flag,$(QUEST_ENABLED_FLAGS),$(QUEST_SOURCES_$(flag)))
endif
$(ROM): src/news.c src/news.h src/news_ui.c src/news_ui.h src/news_text.h src/news_personal.c src/news_art.c src/news_art.h src/news_art_tiles.h src/news_picture.h
ifneq (,$(findstring -DST_NEWS_FULL_ART,$(GBC_CPPFLAGS)))
$(ROM): src/news_catalog_index.h $(foreach n,0 1 2 3 4 5 6 7 8 9 10,src/news_catalog_$(n).c src/news_catalog_$(n)_tiles.h)
else
$(ROM): src/news_art_compact.c src/news_art_tiles.h
endif
$(ROM): src/mercenary.c src/mercenary.h src/mercenary_ui.c src/mercenary_ui.h src/personnel_art.c src/personnel_art.h src/personnel_tiles.h src/personnel_identities.h
$(ROM): src/cargo_quests.c src/cargo_quests.h
$(ROM): src/boss_quests.c src/boss_quests.h src/experiment.c src/experiment.h src/rare_encounters.c src/rare_encounters.h src/rare_ui.c src/rare_ui.h
TEST_BINARIES := \
	build/test_audio_score \
	build/test_original_market \
	build/test_galaxy \
	build/test_game \
	build/test_save \
	build/test_ship_catalog \
	build/test_shipyard \
	build/test_trader_spread \
	build/test_commander \
	build/test_captain_names \
	build/test_achievement_lab \
	build/test_achievement_save \
	build/test_achievement_experience \
	build/test_map_projection \
	build/test_departure_guidance \
	build/test_frontier \
	build/test_flight_loop \
	build/test_departure_guidance-integrated \
	build/test_local_raster \
	build/test_live_encounter \
	build/test_bank_integration \
	build/test_encounter_save \
	build/test_gadget_integration \
	build/test_score_rules \
	build/test_career \
	build/test_recovery \
	build/test_crew \
	build/test_state_stress \
	build/test_service_save \
	build/test_bank_rules \
	build/test_encounter_rules \
	build/test_encounter_session \
	build/test_opponent \
	build/test_campaign \
	build/test_news \
	build/test_news_scan \
	build/test_advance_worlds \
	build/test_mercenary \
	build/test_wild \
	build/test_cargo_quests \
	build/test_quote_refresh \
	build/test_boss_quests \
	build/test_scarab \
	build/test_experiment \
	build/test_rare_encounters \
	build/test_ui_input \
	build/test_ui_text_row \
	build/test_playthrough \
	build/test_live_profiles \
	build/test_quest_routes \
	build/test_quest_interactions

TEST_HEADERS := $(wildcard src/*.h)
TEST_OBJDIR := build/obj
HOST_BUILD_CONFIG := build/host-build.config
# Shell-quote the complete command and flag strings, including embedded quotes.
host_config_quote = '$(subst ','"'"',$(1))'

# One-shot multi-source builds cannot share a compiler-generated .d file:
# later translation units overwrite earlier dependencies. Track all local
# headers for these targets, including nested host shims and definitions.
host_headers = $(wildcard $(1)/*.h $(1)/*.def) $(foreach d,$(patsubst %/,%,$(wildcard $(1)/*/)),$(call host_headers,$(d)))
HOST_HEADERS := $(sort $(call host_headers,src) $(call host_headers,tests))

# Keep a single shared configuration for the host objects and executable
# targets. Check on every invocation, but only change the timestamp if the
# effective compiler/flags changed. The temporary file is private to this
# recipe invocation; make -j shares one prerequisite across all targets.
.PHONY: FORCE_HOST_BUILD_CONFIG
$(HOST_BUILD_CONFIG): FORCE_HOST_BUILD_CONFIG
	@mkdir -p "$(@D)"
	@set -e; tmp="$@.$$$$.tmp"; trap 'rm -f "$$tmp"' 0; \
		printf '%s\n' $(call host_config_quote,$(CC)) $(call host_config_quote,$(CFLAGS)) > "$$tmp"; \
		if ! cmp -s "$$tmp" "$@"; then mv -f "$$tmp" "$@"; fi

# Each test binary is its own target, so `make -j4 test` builds in parallel.
# Sources are compiled once to shared objects: the old single-recipe target
# recompiled the same ~14 files into every binary (~28s serial, ~23s with
# -j4 on a 1.5-CPU box). With shared objects it is ~5s. Runs stay sequential
# in the recipe below; the tests are in-memory and take milliseconds, so
# parallel runs would gain nothing and failures stay cleanly attributed.
test: $(TEST_BINARIES)
	@set -e; for t in $(TEST_BINARIES); do ./$$t; done
	$(PYTHON) scripts/test_verify_generated_art.py
	$(PYTHON) scripts/audit_ui_text_contrast.py
	$(PYTHON) scripts/verify_screen_coverage.py

.PHONY: test-host-build-dependencies
test-host-build-dependencies:
	$(PYTHON) scripts/test_host_build_dependencies.py --cc $(call host_config_quote,$(CC))

$(TEST_OBJDIR)/%.o: src/%.c $(HOST_BUILD_CONFIG) Makefile
	mkdir -p $(TEST_OBJDIR)
	$(CC) $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -MQ $@ -c $< -o $@

$(TEST_OBJDIR)/tests/%.o: tests/%.c $(HOST_BUILD_CONFIG) Makefile
	mkdir -p $(TEST_OBJDIR)/tests
	$(CC) $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -MQ $@ -c $< -o $@

# Shared objects follow their actual includes, including test-only headers.
-include $(wildcard $(TEST_OBJDIR)/*.d $(TEST_OBJDIR)/tests/*.d)

GAME_OBJECTS := $(GAME_SOURCES:src/%.c=$(TEST_OBJDIR)/%.o)
PROFILE_OBJECTS := $(PROFILE_SOURCES:src/%.c=$(TEST_OBJDIR)/%.o)

# Real music sequencer, host register shim; no GBDK dependency.
build/test_audio_score: tests/test_audio_score.c tests/audio_host/gb/gb.h src/audio.c src/audio.h src/audio_score.h $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -Wno-unknown-pragmas -Itests/audio_host $< -o $@

build/test_original_market: $(TEST_OBJDIR)/original_market.o $(TEST_OBJDIR)/tests/test_original_market.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_galaxy: $(TEST_OBJDIR)/original_market.o $(TEST_OBJDIR)/galaxy.o $(TEST_OBJDIR)/galaxy_start.o $(TEST_OBJDIR)/quest_seed.o $(TEST_OBJDIR)/tests/test_galaxy.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_advance_worlds: $(TEST_OBJDIR)/galaxy.o $(TEST_OBJDIR)/original_market.o $(TEST_OBJDIR)/tests/test_advance_worlds.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_game: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_game.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_save: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_save.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_ship_catalog: $(TEST_OBJDIR)/ship_catalog.o $(TEST_OBJDIR)/tests/test_ship_catalog.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_shipyard: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_shipyard.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_trader_spread: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_trader_spread.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_commander: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_commander.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_captain_names: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/captain_names.o $(TEST_OBJDIR)/tests/test_captain_names.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_map_projection: $(GAME_OBJECTS) $(TEST_OBJDIR)/map_projection.o $(TEST_OBJDIR)/quest_targets.o $(TEST_OBJDIR)/tests/test_map_projection.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_departure_guidance: $(GAME_OBJECTS) $(TEST_OBJDIR)/departure_guidance.o $(TEST_OBJDIR)/map_projection.o $(TEST_OBJDIR)/quest_targets.o $(TEST_OBJDIR)/tests/test_departure_guidance.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_local_raster: tests/test_local_raster.c src/local_chart_raster.c $(TEST_OBJDIR)/galaxy.o $(TEST_OBJDIR)/original_market.o $(TEST_HEADERS) $(HOST_HEADERS)
	$(CC) $(CFLAGS) -Wno-unknown-pragmas -DST_LOCAL_PRECACHE_PREVIEW $(filter %.c %.o,$^) -o $@

build/test_live_encounter: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_live_encounter.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_bank_integration: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_bank_integration.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_encounter_save: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_encounter_save.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_gadget_integration: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_gadget_integration.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_score_rules: $(TEST_OBJDIR)/score_rules.o $(TEST_OBJDIR)/tests/test_score_rules.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_career: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/map_projection.o $(TEST_OBJDIR)/quest_targets.o $(TEST_OBJDIR)/tests/career_route.o $(TEST_OBJDIR)/tests/test_career.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_recovery: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_recovery.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_crew: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_crew.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_state_stress: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_state_stress.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_service_save: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_service_save.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

# These four suites existed in tests/ with their own mains but were never
# wired into `make test`, so CI never ran them (found by audit 2026-11-28).
build/test_bank_rules: $(TEST_OBJDIR)/bank_rules.o $(TEST_OBJDIR)/tests/test_bank_rules.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_encounter_rules: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_encounter_rules.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_encounter_session: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_encounter_session.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_opponent: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_opponent.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_campaign: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_campaign.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_news: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_news.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_mercenary: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_mercenary.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_wild: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_wild.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_cargo_quests: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_cargo_quests.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

# Compile the same source's untouched regional traversal as an independent
# reference inside this host test; rebuild it on either implementation change.
$(TEST_OBJDIR)/tests/test_news_scan.o: src/news.c
build/test_news_scan: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_news_scan.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_boss_quests: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_boss_quests.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_scarab: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_scarab.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_experiment: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_experiment.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/test_rare_encounters: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_rare_encounters.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_ui_input: $(TEST_OBJDIR)/tests/test_ui_input.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_ui_text_row: $(TEST_OBJDIR)/tests/test_ui_text_row.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

build/test_quote_refresh: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_quote_refresh.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

# PyBoy emulator tests, 4 at a time. The scripts write distinct screenshot
# names into build/smoke/, so parallel runs do not clobber each other.
# Logs land in build/emu-logs/; the run fails if any script fails.
test-emulator-parallel: $(ROM) $(CAREER_REPLAY_PLANNER)
	$(CLOCK_TEST_ENV) $(QUEST_TEST_ENV) ROM="$(ROM)" PLANNER="$(CAREER_REPLAY_PLANNER)" PYTHON="$(PYTHON)" bash scripts/run-emulator-tests-parallel.sh 4
	$(PYTHON) scripts/profile_startup.py $(ROM)
test-rng-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-legacy-rng.gbc GBC_CPPFLAGS=-DST_RNG_LEGACY
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-legacy-rng.gbc --baseline-fast
test-start-grid-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-legacy-start.gbc GBC_CPPFLAGS=-DST_START_GRID_LEGACY
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-legacy-start.gbc --baseline-fast
test-quest-distance-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-legacy-quest-distance.gbc GBC_CPPFLAGS=-DST_QUEST_DISTANCE_LEGACY
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-legacy-quest-distance.gbc --baseline-fast
test-rng-register-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-rng.gbc GBC_CPPFLAGS=-DST_RNG_C_REFERENCE
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-reference-rng.gbc --baseline-fast
.PHONY: test-quest-scan-parity
test-quest-scan-parity: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-quest-scan.gbc GBC_CPPFLAGS=-DST_QUEST_SCAN_REFERENCE
	$(PYTHON) scripts/emulator_startup_parity.py $(ROM) build/starport-trader-reference-quest-scan.gbc 32
test-stock-kernel-parity: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-stock.gbc GBC_CPPFLAGS=-DST_STOCK_KERNEL_REFERENCE
	$(PYTHON) scripts/emulator_startup_parity.py $(ROM) build/starport-trader-reference-stock.gbc 32
.PHONY: test-quest-seed-latency
test-quest-seed-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-quest-seed.gbc GBC_CPPFLAGS=-DST_QUEST_SEED_REFERENCE
	$(PYTHON) scripts/emulator_quest_seed_latency.py $(ROM) build/starport-trader-reference-quest-seed.gbc
# Legacy full-map hash implementation parity, independent of the new seed mapping.
test-quest-hash-parity:
	$(MAKE) ROM=build/starport-trader-full-quest-hash.gbc GBC_CPPFLAGS=-DST_QUEST_SEED_REFERENCE
	$(MAKE) ROM=build/starport-trader-reference-quest-hash.gbc GBC_CPPFLAGS="-DST_QUEST_SEED_REFERENCE -DST_COORD_HASH_REFERENCE"
	$(PYTHON) scripts/emulator_startup_parity.py build/starport-trader-full-quest-hash.gbc build/starport-trader-reference-quest-hash.gbc
profile-startup: $(ROM)
	$(PYTHON) scripts/profile_startup.py $(ROM)

.PHONY: test-map-bounds-latency
test-map-bounds-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-map-bounds.gbc GBC_CPPFLAGS=-DST_MAP_BOUNDS_REFERENCE
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-reference-map-bounds.gbc --baseline-fast
reference-check:
	python3 scripts/verify_upstream_tables.py original/spacetrader
$(CAREER_REPLAY_PLANNER): $(PROFILE_SOURCES) $(CAREER_ROUTE_SOURCES) src/departure_guidance.c tests/emulator_career_planner.c tests/career_route.h tests/quest_log_fixture.h tests/quest_navigator_fixture.h tests/equipment_manage_fixture.h tests/service_availability_fixture.h tests/campaign_availability_fixture.h tests/encounter_guidance_fixture.h tests/voyage_risk_fixture.h tests/ship_disclosure_fixture.h tests/mercenary_preview_fixture.h tests/bounty_feedback_fixture.h tests/tracked_names_fixture.h tests/commerce_objectives_fixture.h $(wildcard src/*.h) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -fpack-struct=1 $(filter %.c,$^) -o $@
test-career-replay: $(ROM) $(CAREER_REPLAY_PLANNER)
	$(QUEST_TEST_ENV) $(PYTHON) scripts/emulator_career_replay.py $(ROM) $(CAREER_REPLAY_PLANNER)
test-preview-career: $(ROM) $(CAREER_REPLAY_PLANNER)
	$(PYTHON) scripts/emulator_preview_career_test.py $(ROM) $(CAREER_REPLAY_PLANNER)
clean:
	rm -rf build

$(ROM): src/career_ui.c src/commander_setup.c src/commander_tiles.h src/career_ui.h src/ui_input.h src/shipyard_ui.c src/shipyard_ui.h src/yard_preview.c src/yard_preview.h src/equipment_ui.c src/equipment_ui.h src/equipment_navigation.c
$(ROM): src/commission_tiles.h src/legacy_dispatch_tiles.h
ifneq (,$(findstring -DST_MOON_FINALE_PREVIEW,$(GBC_CPPFLAGS)))
ifeq ($(ROM_BANKS),32)
$(error Moon finale requires ROM_BANKS >= 64)
endif
$(ROM): src/moon_finale_data.c src/moon_finale.c src/moon_finale.h src/moon_finale_tiles.h
endif

$(ROM): src/menu_motion.c src/menu_motion.h

# Host-only policy playtesting; no bot code is linked into the ROM.
.PHONY: test-playthrough-smoke test-playthrough-stress test-playthrough-sanitize
PLAYTHROUGH_ARGS ?= --seeds 50 --max-voyages 300 --max-days 500
build/test_playthrough: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_playthrough.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
build/achievement-quest-planner build/test_departure_guidance-integrated build/test_achievement_sram build/achievement-core-review.gbc: src/frontier.c src/frontier.h src/frontier_state.h
ACHIEVEMENT_LAB_FILES = src/achievement_state.c src/achievement_state.h src/achievement_save.c src/achievement_save.h src/achievement_rank.c src/achievement_rank.h tests/achievement_lab.h src/achievement_catalog.h src/achievement_catalog.def
build/achievement-quest-planner: tests/flight_loop_fixture.h src/loop_rules.h $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) src/map_projection.c src/quest_targets.c src/departure_guidance.c src/achievement_controller.c src/achievement_legacy.c tests/emulator_quest_planner.c tests/quest_log_fixture.h tests/quest_navigator_fixture.h tests/equipment_manage_fixture.h tests/service_availability_fixture.h tests/campaign_availability_fixture.h tests/encounter_guidance_fixture.h tests/voyage_risk_fixture.h tests/ship_disclosure_fixture.h tests/mercenary_preview_fixture.h tests/bounty_feedback_fixture.h tests/tracked_names_fixture.h tests/commerce_objectives_fixture.h tests/career_interface_fixture.h $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -fpack-struct=1 -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW $(filter %.c,$^) -o $@

build/test_flight_loop: src/loop_rules.c src/loop_rules.h tests/test_flight_loop.c
build/test_frontier: tests/test_frontier.c
build/test_frontier build/test_flight_loop: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) src/map_projection.c src/quest_targets.c src/achievement_controller.c src/achievement_legacy.c src/frontier.c src/frontier.h src/frontier_state.h $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW $(filter %.c,$^) -o $@

build/test_departure_guidance-integrated: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) src/map_projection.c src/quest_targets.c src/achievement_controller.c src/achievement_legacy.c src/departure_guidance.c tests/test_departure_guidance.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW $(filter %.c,$^) -o $@

build/test_achievement_lab: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) tests/test_achievement_lab.c tests/achievement_practice.c tests/practice_host/gb/gb.h tests/practice_host/gb/cgb.h tests/practice_host/gbdk/console.h src/flight_practice.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_LAB -Wno-unknown-pragmas -Itests/practice_host $(filter-out src/flight_practice.c,$(filter %.c,$^)) -o $@

build/test_playthrough-achievements: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) tests/test_playthrough.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_LAB $(filter %.c,$^) -o $@
# Isolated host-only lab; never share objects with the ordinary test or ROM.
# Private expanded codec; neither target can be linked into the ROM.
build/test_achievement_save: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) tests/test_achievement_save.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB $(filter %.c,$^) -o $@

ACHIEVEMENT_UI_FILES = src/achievement_ui.c src/achievement_ui.h src/achievement_skin.c src/achievement_skin.h src/achievement_badges.c src/achievement_catalog.h src/achievement_catalog.def
ACHIEVEMENT_LEGACY_FILES = src/achievement_legacy.c src/achievement_legacy.h
ACHIEVEMENT_EXPERIENCE_FILES = $(ACHIEVEMENT_LEGACY_FILES) tests/achievement_experience.c tests/achievement_experience.h $(ACHIEVEMENT_UI_FILES)
build/test_achievement_ui: $(ACHIEVEMENT_UI_FILES) tests/test_achievement_ui.c $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

# Real GBDK renderer with a disposable fixture, not a shipping ROM.
build/achievement-ui-review.gbc: $(ACHIEVEMENT_UI_FILES) src/achievement_ui_gb.c src/achievement_ui_gb.h src/ui_colors.c src/ui_colors.h src/ui_font.c src/ui_font.h src/ui_font_tiles.h src/audio.c src/audio.h src/ui_input.h tests/achievement_ui_rom.c
	mkdir -p build
	$(LCC) -Isrc -DST_ACHIEVEMENT_UI_FIXTURE -Wm-yC -Wm-yt0x19 -Wm-yo128 -o $@ $(filter %.c,$^)

# Banked rules and CRC codec exercised on actual emulated MBC5 SRAM.
build/achievement-core-review.gbc: src/save_crc_table.c src/achievement_controller.c src/achievement_controller.h src/map_projection.c src/quest_targets.c $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) $(ACHIEVEMENT_LEGACY_FILES) src/sram_gb.c src/sram_gb.h tests/achievement_core_rom.c $(TEST_HEADERS)
	mkdir -p build
	$(PYTHON) scripts/build_gbc.py --jobs $(GBC_JOBS) -- "$(LCC)" -Isrc -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW -Wl-m -Wm-yC -Wm-yt0x1B -Wm-yo128 -Wm-ya4 -o $@ $(filter %.c,$^)

build/test_achievement_sram: $(PROFILE_SOURCES) src/map_projection.c src/quest_targets.c src/achievement_explore.c src/achievement_explore.h $(ACHIEVEMENT_LAB_FILES) $(ACHIEVEMENT_UI_FILES) $(ACHIEVEMENT_LEGACY_FILES) src/sram_gb.c src/sram_gb.h src/achievement_live.c src/achievement_live.h src/achievement_controller.c src/achievement_controller.h tests/test_achievement_sram.c tests/achievement_sram_host/gb/gb.h $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB -DST_ACHIEVEMENT_REVIEW -Itests/achievement_sram_host $(filter %.c,$^) -o $@
build/test_achievement_sram: src/profile_carry.c src/profile_carry.h

build/test_achievement_experience: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) $(ACHIEVEMENT_EXPERIENCE_FILES) tests/test_achievement_experience.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB $(filter %.c,$^) -o $@

build/achievement-browser: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) $(ACHIEVEMENT_EXPERIENCE_FILES) tests/achievement_browser.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_SAVE_LAB $(filter %.c,$^) -o $@

build/test_playthrough-achievements-persist: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) tests/test_playthrough.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_ACHIEVEMENT_LAB -DST_ACHIEVEMENT_SAVE_LAB $(filter %.c,$^) -o $@

build/test_playthrough-challenge-achievements: $(PROFILE_SOURCES) $(ACHIEVEMENT_LAB_FILES) tests/test_playthrough.c tests/challenge_lab.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_CHALLENGE_LAB -DST_ACHIEVEMENT_LAB -DST_ACHIEVEMENT_SAVE_LAB $(filter %.c,$^) -o $@

# Isolated host-only lab; never share objects with the ordinary test or ROM.
build/test_playthrough-lab: $(PROFILE_SOURCES) tests/test_playthrough.c tests/challenge_lab.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_CHALLENGE_LAB $(filter %.c,$^) -o $@

build/test_challenge_lab: $(PROFILE_SOURCES) tests/test_challenge_lab.c tests/challenge_lab.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_CHALLENGE_LAB $(filter %.c,$^) -o $@

.PHONY: test-challenge-lab
test-challenge-lab: build/test_challenge_lab
	./build/test_challenge_lab

test-playthrough-smoke: build/test_playthrough
	./build/test_playthrough
test-playthrough-stress: build/test_playthrough
	./build/test_playthrough $(PLAYTHROUGH_ARGS)
# Compile directly into a separate executable, avoiding reuse of release objects.
build/test_playthrough-sanitize: $(PROFILE_SOURCES) tests/test_playthrough.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer $(filter %.c,$^) -o $@
test-playthrough-sanitize: build/test_playthrough-sanitize
	./build/test_playthrough-sanitize $(PLAYTHROUGH_ARGS)

build/test_live_profiles: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/map_projection.o $(TEST_OBJDIR)/quest_targets.o $(TEST_OBJDIR)/tests/career_route.o $(TEST_OBJDIR)/tests/test_live_profiles.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

# Directed geometry and timed-quest feasibility, independent of play policies.
.PHONY: test-quest-routes test-generation-balance test-generation-latency test-startup-kernel-latency test-sub2-latency test-startup-headroom
ROUTE_AUDIT_ARGS ?= 90000 500
build/test_quest_routes: $(GAME_OBJECTS) $(TEST_OBJDIR)/tests/test_quest_routes.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@
test-quest-routes: build/test_quest_routes
	./build/test_quest_routes $(ROUTE_AUDIT_ARGS)

# Separate baseline executable: do not mix objects compiled with different flags.
build/test_quest_routes-reference: $(GAME_SOURCES) tests/test_quest_routes.c $(TEST_HEADERS) $(HOST_HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -DST_GENERATION_REFERENCE $(filter %.c,$^) -o $@
test-generation-balance: build/test_quest_routes build/test_quest_routes-reference
	./build/test_quest_routes $(ROUTE_AUDIT_ARGS) > build/generation-candidate.txt
	./build/test_quest_routes-reference $(ROUTE_AUDIT_ARGS) > build/generation-reference.txt
	$(PYTHON) scripts/compare_generation_balance.py build/generation-reference.txt build/generation-candidate.txt
.PHONY: test-placement-parity
test-placement-parity: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-placement.gbc GBC_CPPFLAGS=-DST_PLACEMENT_REFERENCE
	$(PYTHON) scripts/emulator_startup_parity.py $(ROM) build/starport-trader-reference-placement.gbc 32
test-startup-headroom: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-headroom.gbc GBC_CPPFLAGS=-DST_HEADROOM_REFERENCE
	$(PYTHON) scripts/emulator_startup_parity.py $(ROM) build/starport-trader-reference-headroom.gbc 32
test-sub2-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-sub2.gbc GBC_CPPFLAGS=-DST_SUB2_REFERENCE
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-reference-sub2.gbc --baseline-fast
test-startup-kernel-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-startup.gbc GBC_CPPFLAGS=-DST_STARTUP_REFERENCE
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-reference-startup.gbc --baseline-fast
test-generation-latency: $(ROM)
	$(MAKE) ROM=build/starport-trader-reference-generation.gbc GBC_CPPFLAGS=-DST_GENERATION_REFERENCE
	$(PYTHON) scripts/emulator_latency_test.py $(ROM) build/starport-trader-reference-generation.gbc --baseline-fast

build/test_quest_interactions: $(PROFILE_OBJECTS) $(TEST_OBJDIR)/tests/test_quest_interactions.o
	$(CC) $(CFLAGS) $(filter %.o,$^) -o $@

# Optional comparison only. Never replace the ordinary release ROM or use
# preview flags in its build directory; fixed saved-career fixtures for A/B.
.PHONY: test-ui-font-review
test-ui-font-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/font-legacy.gbc QUEST_ART=0 GBC_CPPFLAGS="$(GBC_CPPFLAGS)"
	$(MAKE) ROM=build/starport-trader-font-review.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW"
	$(PYTHON) scripts/emulator_font_review.py build/font-legacy.gbc build/starport-trader-font-review.gbc $(CAREER_REPLAY_PLANNER) --output build/font-review

# Opt-in comparisons: ordinary ROM remains untouched.
.PHONY: test-bank-font-review
test-bank-font-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/bank-legacy.gbc QUEST_ART=0 GBC_CPPFLAGS="$(GBC_CPPFLAGS)"
	$(MAKE) ROM=build/bank-thin.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW"
	$(MAKE) ROM=build/bank-medium.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_BANK_MEDIUM_HEADINGS"
	$(PYTHON) scripts/emulator_bank_font_review.py build/bank-legacy.gbc build/bank-thin.gbc build/bank-medium.gbc $(CAREER_REPLAY_PLANNER) --output build/bank-font-review

# Draft-only real-ROM narrative typography review; normal ROM unchanged.
.PHONY: test-story-font-review
test-story-font-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/story-legacy.gbc QUEST_ART=0 GBC_CPPFLAGS="$(GBC_CPPFLAGS)"
	$(MAKE) ROM=build/story-new-font.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS"
	$(PYTHON) scripts/emulator_story_font_review.py build/story-legacy.gbc build/story-new-font.gbc $(CAREER_REPLAY_PLANNER)

.PHONY: test-moon-offer-review
test-moon-offer-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/moon-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS"
	$(MAKE) ROM=build/moon-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER"
	$(PYTHON) scripts/emulator_moon_offer_review.py build/moon-small.gbc build/moon-wide.gbc $(CAREER_REPLAY_PLANNER)

.PHONY: test-jarek-offer-review
test-jarek-offer-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/jarek-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS"
	$(MAKE) ROM=build/jarek-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER"
	$(PYTHON) scripts/emulator_jarek_offer_review.py build/jarek-small.gbc build/jarek-wide.gbc $(CAREER_REPLAY_PLANNER)

.PHONY: test-experiment-offer-review
test-experiment-offer-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/experiment-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER"
	$(MAKE) ROM=build/experiment-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER"
	$(PYTHON) scripts/emulator_experiment_offer_review.py build/experiment-small.gbc build/experiment-wide.gbc $(CAREER_REPLAY_PLANNER)

.PHONY: test-quest-offers-review
test-quest-offers-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-offers-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER"
	$(MAKE) ROM=build/quest-offers-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-offers-small.gbc build/quest-offers-wide.gbc $(CAREER_REPLAY_PLANNER)

.PHONY: test-quest-batch2-review
test-quest-batch2-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch2-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS"
	$(MAKE) ROM=build/quest-batch2-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch2-small.gbc build/quest-batch2-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 2

.PHONY: test-quest-batch3-review
test-quest-batch3-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch3-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2"
	$(MAKE) ROM=build/quest-batch3-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch3-small.gbc build/quest-batch3-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 3

.PHONY: test-quest-batch4-review
test-quest-batch4-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch4-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3"
	$(MAKE) ROM=build/quest-batch4-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch4-small.gbc build/quest-batch4-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 4

.PHONY: test-quest-batch5-review
test-quest-batch5-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch5-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4"
	$(MAKE) ROM=build/quest-batch5-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch5-small.gbc build/quest-batch5-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 5

.PHONY: test-quest-batch6-review
test-quest-batch6-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch6-small.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5"
	$(MAKE) ROM=build/quest-batch6-wide.gbc GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6"
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch6-small.gbc build/quest-batch6-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 6

.PHONY: test-quest-batch7-review
test-quest-batch7-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch7-small.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6"
	$(MAKE) ROM=build/quest-batch7-wide.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7"
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch7-wide.gbc build/quest-batch7-wide.map 55
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch7-small.gbc build/quest-batch7-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 7

.PHONY: test-quest-batch8-review
test-quest-batch8-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch8-small.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7"
	$(MAKE) ROM=build/quest-batch8-wide.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8"
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch8-wide.gbc build/quest-batch8-wide.map 55
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch8-wide.gbc build/quest-batch8-wide.map 56
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch8-small.gbc build/quest-batch8-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 8

.PHONY: test-quest-batch9-review
test-quest-batch9-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch9-small.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8"
	$(MAKE) ROM=build/quest-batch9-wide.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8 -DST_WIDE_QUEST_BATCH9"
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch9-wide.gbc build/quest-batch9-wide.map 55
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch9-wide.gbc build/quest-batch9-wide.map 56
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch9-wide.gbc build/quest-batch9-wide.map 57
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch9-small.gbc build/quest-batch9-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 9

.PHONY: test-quest-batch10-review
test-quest-batch10-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/quest-batch10-small.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8 -DST_WIDE_QUEST_BATCH9"
	$(MAKE) ROM=build/quest-batch10-wide.gbc ROM_BANKS=64 GBC_CPPFLAGS="$(GBC_CPPFLAGS) -DST_UI_FONT_PREVIEW -DST_STORY_MEDIUM_HEADINGS -DST_WIDE_MOON_OFFER -DST_WIDE_JAREK_OFFER -DST_WIDE_EXPERIMENT_OFFER -DST_WIDE_QUEST_OFFERS -DST_WIDE_QUEST_BATCH2 -DST_WIDE_QUEST_BATCH3 -DST_WIDE_QUEST_BATCH4 -DST_WIDE_QUEST_BATCH5 -DST_WIDE_QUEST_BATCH6 -DST_WIDE_QUEST_BATCH7 -DST_WIDE_QUEST_BATCH8 -DST_WIDE_QUEST_BATCH9 -DST_WIDE_QUEST_BATCH10"
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch10-wide.gbc build/quest-batch10-wide.map 55
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch10-wide.gbc build/quest-batch10-wide.map 56
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch10-wide.gbc build/quest-batch10-wide.map 57
	$(PYTHON) scripts/verify_quest_bank.py build/quest-batch10-wide.gbc build/quest-batch10-wide.map 58
	$(PYTHON) scripts/emulator_quest_offers_review.py build/quest-batch10-small.gbc build/quest-batch10-wide.gbc $(CAREER_REPLAY_PLANNER) --batch 10

.PHONY: test-moon-finale-review
# The CPU reference is diagnostic only, uses a distinct cartridge, and
# retains the identical native map, glyph, save and animation assertions.
MOON_FINALE_VARIANT ?= new
MOON_FINALE_UPLOAD_FLAGS ?=
# Historical review targets inherit legacy profile exports from their parent.
# Both sides of this comparison must use the actual current production profile.
MOON_FINALE_PROFILE = ROM_BANKS=256 QUEST_ART=1 TITLE_ART=1 LOCAL_PRECACHE=1 LOCAL_CHART_FAST=1 GALAXY_VISIT_CACHE=1 MARKET_DIRECT=1 NEWS_ROW=1 NEWS_SCAN=1
test-moon-finale-review: $(CAREER_REPLAY_PLANNER)
	$(MAKE) ROM=build/moon-finale-old.gbc $(MOON_FINALE_PROFILE) MOON_FINALE=0 GBC_CPPFLAGS="$(filter-out -DST_MOON_FINALE_PREVIEW,$(GBC_CPPFLAGS))"
	$(MAKE) ROM=build/moon-finale-$(MOON_FINALE_VARIANT).gbc $(MOON_FINALE_PROFILE) MOON_FINALE=1 GBC_CPPFLAGS="$(GBC_CPPFLAGS) $(MOON_FINALE_UPLOAD_FLAGS)"
	$(PYTHON) scripts/emulator_moon_finale_review.py build/moon-finale-old.gbc build/moon-finale-$(MOON_FINALE_VARIANT).gbc $(CAREER_REPLAY_PLANNER)

# These additional host tools compile directly with their own per-target flags.
# A normal prerequisite (not order-only) ensures a changed configuration
# relinks both object-based and direct-compile executables. Do not pass the
# stamp or Makefile to the compiler; recipes select C sources/objects above.
HOST_EXTRA_BINARIES := $(CAREER_REPLAY_PLANNER) build/achievement-quest-planner \
	build/test_achievement_ui build/test_achievement_sram build/achievement-browser \
	build/test_playthrough-achievements build/test_playthrough-achievements-persist \
	build/test_playthrough-challenge-achievements build/test_playthrough-lab \
	build/test_challenge_lab build/test_playthrough-sanitize build/test_quest_routes-reference
$(TEST_BINARIES) $(HOST_EXTRA_BINARIES): $(HOST_BUILD_CONFIG) Makefile
