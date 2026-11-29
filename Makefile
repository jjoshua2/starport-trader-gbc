# GBDK-2020 for .gbc build; GCC/Clang for market unit tests
CC = cc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -Isrc
GBDK_HOME ?= $(HOME)/gbdk
LCC = $(GBDK_HOME)/bin/lcc
ROM = build/starport-trader-preview.gbc
GAME_SOURCES = src/original_market.c src/galaxy.c src/game.c src/bank_rules.c \
    src/encounter_game.c src/encounter_rules.c src/opponent.c src/encounter_session.c \
    src/ship_catalog.c src/shipyard.c src/crew.c src/recovery.c src/campaign.c
PROFILE_SOURCES = $(GAME_SOURCES) src/save_codec.c src/score_rules.c src/career.c
CAREER_ROUTE_SOURCES = src/map_projection.c tests/career_route.c
CAREER_REPLAY_PLANNER = build/career-replay-planner
PYTHON ?= python3
.PHONY: all test test-career-replay test-preview-career clean reference-check
all: $(ROM)
$(ROM): src/main_entry.c src/main_game.h src/main.c src/original_market.c src/original_market.h src/galaxy.c src/galaxy.h src/game.c src/game.h src/bank_rules.c src/bank_rules.h src/ship_catalog.c src/ship_catalog.h src/shipyard.c src/map_projection.c src/map_projection.h src/galaxy_render.c src/galaxy_render.h src/save_codec.c src/save_codec.h src/sram_gb.c src/sram_gb.h src/encounter_game.c src/encounter_game.h src/encounter_rules.c src/encounter_rules.h src/opponent.c src/opponent.h src/encounter_session.c src/encounter_session.h
	mkdir -p build
	$(LCC) -Wl-m -Wl-j -Wm-yC -Wm-ynSTARPORTTRADER -Wm-yt0x1B -Wm-yo16 -Wm-ya1 -o $(ROM) $(filter %.c,$^)
$(ROM): src/audio.c src/audio.h
$(ROM): src/cinematic.c src/cinematic.h src/cinematic_tiles.h
$(ROM): src/hangar.c src/hangar.h src/hangar_tiles.h
$(ROM): src/crew.c src/crew.h
$(ROM): src/port_ui.c src/port_ui.h
$(ROM): src/trade_render.c src/trade_render.h
$(ROM): src/career.c src/career.h src/score_rules.c src/score_rules.h
$(ROM): src/recovery.c src/recovery.h
$(ROM): src/campaign.c src/campaign.h src/campaign_rules.h src/campaign_ui.c src/campaign_ui.h
test:
	mkdir -p build
	$(CC) $(CFLAGS) src/original_market.c tests/test_original_market.c -o build/test_original_market
	./build/test_original_market
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c tests/test_galaxy.c -o build/test_galaxy
	./build/test_galaxy
	$(CC) $(CFLAGS) $(GAME_SOURCES) tests/test_game.c -o build/test_game
	./build/test_game
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_save.c -o build/test_save
	./build/test_save
	$(CC) $(CFLAGS) src/ship_catalog.c tests/test_ship_catalog.c -o build/test_ship_catalog
	./build/test_ship_catalog
	$(CC) $(CFLAGS) $(GAME_SOURCES) tests/test_shipyard.c -o build/test_shipyard
	./build/test_shipyard
	$(CC) $(CFLAGS) $(GAME_SOURCES) tests/test_trader_spread.c -o build/test_trader_spread
	./build/test_trader_spread
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_commander.c -o build/test_commander
	./build/test_commander
	$(CC) $(CFLAGS) $(GAME_SOURCES) src/map_projection.c tests/test_map_projection.c -o build/test_map_projection
	./build/test_map_projection
	$(CC) $(CFLAGS) $(GAME_SOURCES) tests/test_live_encounter.c -o build/test_live_encounter
	./build/test_live_encounter
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_bank_integration.c -o build/test_bank_integration
	./build/test_bank_integration
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_encounter_save.c -o build/test_encounter_save
	./build/test_encounter_save
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_gadget_integration.c -o build/test_gadget_integration
	./build/test_gadget_integration
	$(CC) $(CFLAGS) src/score_rules.c tests/test_score_rules.c -o build/test_score_rules
	./build/test_score_rules
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) $(CAREER_ROUTE_SOURCES) tests/test_career.c -o build/test_career
	./build/test_career
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_recovery.c -o build/test_recovery
	./build/test_recovery
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_crew.c -o build/test_crew
	./build/test_crew
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_state_stress.c -o build/test_state_stress
	./build/test_state_stress
	$(CC) $(CFLAGS) $(PROFILE_SOURCES) tests/test_service_save.c -o build/test_service_save
	./build/test_service_save
	$(CC) $(CFLAGS) $(GAME_SOURCES) tests/test_campaign.c -o build/test_campaign
	./build/test_campaign
reference-check:
	python3 scripts/verify_upstream_tables.py original/spacetrader
$(CAREER_REPLAY_PLANNER): $(PROFILE_SOURCES) $(CAREER_ROUTE_SOURCES) tests/emulator_career_planner.c tests/career_route.h $(wildcard src/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -fpack-struct=1 $(filter %.c,$^) -o $@
test-career-replay: $(ROM) $(CAREER_REPLAY_PLANNER)
	$(PYTHON) scripts/emulator_career_replay.py $(ROM) $(CAREER_REPLAY_PLANNER)
test-preview-career: $(ROM) $(CAREER_REPLAY_PLANNER)
	$(PYTHON) scripts/emulator_preview_career_test.py $(ROM) $(CAREER_REPLAY_PLANNER)
clean:
	rm -rf build
