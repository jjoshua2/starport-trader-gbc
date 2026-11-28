# GBDK-2020 for .gbc build; GCC/Clang for market unit tests
CC = cc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -Isrc
GBDK_HOME ?= $(HOME)/gbdk
LCC = $(GBDK_HOME)/bin/lcc
ROM = build/starport-trader-preview.gbc
.PHONY: all test clean reference-check
all: $(ROM)
$(ROM): src/main.c src/original_market.c src/original_market.h src/galaxy.c src/galaxy.h src/game.c src/game.h src/ship_catalog.c src/ship_catalog.h src/shipyard.c src/map_projection.c src/map_projection.h src/galaxy_render.c src/galaxy_render.h src/save_codec.c src/save_codec.h src/sram_gb.c src/sram_gb.h
	mkdir -p build
	$(LCC) -Wm-yC -Wm-ynSTARPORTTRADER -Wm-yt0x1B -Wm-yo4 -Wm-ya3 -o $(ROM) src/main.c src/original_market.c src/galaxy.c src/game.c src/ship_catalog.c src/shipyard.c src/map_projection.c src/galaxy_render.c src/save_codec.c src/sram_gb.c
test:
	mkdir -p build
	$(CC) $(CFLAGS) src/original_market.c tests/test_original_market.c -o build/test_original_market
	./build/test_original_market
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c tests/test_galaxy.c -o build/test_galaxy
	./build/test_galaxy
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/game.c src/ship_catalog.c src/shipyard.c tests/test_game.c -o build/test_game
	./build/test_game
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/game.c src/ship_catalog.c src/shipyard.c src/save_codec.c tests/test_save.c -o build/test_save
	./build/test_save
	$(CC) $(CFLAGS) src/ship_catalog.c tests/test_ship_catalog.c -o build/test_ship_catalog
	./build/test_ship_catalog
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/ship_catalog.c src/shipyard.c src/game.c tests/test_shipyard.c -o build/test_shipyard
	./build/test_shipyard
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/ship_catalog.c src/shipyard.c src/game.c tests/test_trader_spread.c -o build/test_trader_spread
	./build/test_trader_spread
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/game.c src/ship_catalog.c src/shipyard.c src/save_codec.c tests/test_commander.c -o build/test_commander
	./build/test_commander
	$(CC) $(CFLAGS) src/original_market.c src/galaxy.c src/ship_catalog.c src/shipyard.c src/game.c src/map_projection.c tests/test_map_projection.c -o build/test_map_projection
	./build/test_map_projection
reference-check:
	python3 scripts/verify_upstream_tables.py original/spacetrader
clean:
	rm -rf build
