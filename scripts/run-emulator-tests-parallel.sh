#!/usr/bin/env bash
# Run the PyBoy emulator tests in parallel (default 4 workers).
# Usage: run-emulator-tests-parallel.sh [jobs]
# Env: ROM (default build/starport-trader-preview.gbc),
#      PLANNER (default build/career-replay-planner), PYTHON (default python3).
# Each script logs to build/emu-logs/<name>.log; the run exits non-zero if
# any script fails, and the failed logs are printed. The scripts write
# distinct screenshot names into build/smoke/, so parallel runs are safe.
set -uo pipefail
JOBS=${1:-4}
ROM=${ROM:-build/starport-trader-preview.gbc}
PLANNER=${PLANNER:-build/career-replay-planner}
PYTHON=${PYTHON:-python3}
mkdir -p build/emu-logs
rm -f build/emu-logs/*.failed
printf '%s\n' \
  "smoke:$PYTHON scripts/emulator_smoke.py $ROM" \
  "latency:$PYTHON scripts/emulator_latency_test.py $ROM" \
  "save-slots:$PYTHON scripts/emulator_save_slots.py $ROM" \
  "autosave:$PYTHON scripts/emulator_autosave_test.py $ROM $PLANNER" \
  "interrupted-save:$PYTHON scripts/emulator_interrupted_save.py $ROM $PLANNER" \
  "compact-save:$PYTHON scripts/emulator_compact_save_test.py $ROM $PLANNER" \
  "defeat:$PYTHON scripts/emulator_defeat_test.py $ROM" \
  "identity:$PYTHON scripts/emulator_identity_test.py $ROM" \
  "captain-picker:$PYTHON scripts/emulator_captain_picker.py $ROM" \
  "preview-career:$PYTHON scripts/emulator_preview_career_test.py $ROM $PLANNER" \
  "career-replay:$PYTHON scripts/emulator_career_replay.py $ROM $PLANNER" \
  "moon-replay:$PYTHON scripts/emulator_career_replay.py $ROM $PLANNER --moon" \
  "audio:$PYTHON scripts/emulator_audio_test.py $ROM" \
  "audio-combat:$PYTHON scripts/emulator_audio_combat_test.py $ROM $PLANNER" \
  "flight-practice:$PYTHON scripts/emulator_flight_practice.py $ROM" \
  "crew:$PYTHON scripts/emulator_crew_test.py $ROM $PLANNER" \
  "recovery:$PYTHON scripts/emulator_recovery_test.py $ROM" \
  "port:$PYTHON scripts/emulator_port_test.py $ROM" \
  "market-map:$PYTHON scripts/emulator_market_map_test.py $ROM $PLANNER" \
  "average-browse:$PYTHON scripts/emulator_average_browse.py $ROM $PLANNER --output build/average-browse" \
  "trade-panels:$PYTHON scripts/emulator_trade_panel_review.py $ROM $PLANNER build/smoke" \
  "navigation:$PYTHON scripts/emulator_navigation_test.py $ROM" \
  "bank-ui:$PYTHON scripts/emulator_bank_ui_test.py $ROM" \
  "menu-motion:$PYTHON scripts/emulator_menu_motion.py $ROM $PLANNER" \
  "service-ui:$PYTHON scripts/emulator_service_test.py $ROM $PLANNER" \
  "ui-layout:$PYTHON scripts/emulator_ui_layout_test.py $ROM $PLANNER" \
  "idle-timing:$PYTHON scripts/emulator_idle_timing.py $ROM $PLANNER" \
  "showroom-response:$PYTHON scripts/emulator_showroom_response.py $ROM $PLANNER --output build/showroom-response" \
  "ship-transfer:$PYTHON scripts/emulator_ship_transfer.py $ROM $PLANNER --output build/ship-transfer" \
  "cancel-matrix:$PYTHON scripts/emulator_cancel_matrix.py $ROM $PLANNER" \
  "setup-results-back:$PYTHON scripts/emulator_setup_results_back.py $ROM $PLANNER --output build/setup-results-back" \
  "terminal-save:$PYTHON scripts/emulator_terminal_save.py $ROM $PLANNER --output build/terminal-save" \
  "initial-save:$PYTHON scripts/emulator_initial_save.py $ROM $PLANNER --output build/initial-save" \
  "tracking-response:$PYTHON scripts/emulator_tracking_response.py $ROM $PLANNER --output build/tracking-response" \
  "combat-options-response:$PYTHON scripts/emulator_combat_options_response.py $ROM $PLANNER --output build/combat-options-response" \
  "campaign:$PYTHON scripts/emulator_campaign_test.py $ROM $PLANNER" \
  "arrival-vistas:$PYTHON scripts/emulator_arrival_vistas.py $ROM $PLANNER" \
  "encounter-actions:$PYTHON scripts/emulator_encounter_actions.py $ROM $PLANNER --output build/orbital-confirm" \
  "continuous-combat:$PYTHON scripts/emulator_continuous_combat.py $ROM $PLANNER" \
  "cinematic-transitions:$PYTHON scripts/emulator_cinematic_transitions.py $ROM $PLANNER" \
  "commerce-objectives:$PYTHON scripts/emulator_commerce_objectives.py $ROM $PLANNER --output build/commerce-objectives" \
  "career-interface:$PYTHON scripts/emulator_career_interface.py $ROM $PLANNER --output build/career-interface" \
| xargs -P "$JOBS" -I{} bash -c '
    name="${1%%:*}"; cmd="${1#*:}"
    if eval "$cmd" > "build/emu-logs/$name.log" 2>&1; then
      echo "PASS $name"
      if [ "$name" = smoke ] || [ "$name" = captain-picker ] || [ "$name" = save-slots ] || [ "$name" = latency ] || [ "$name" = ui-layout ] || [ "$name" = market-map ] || [ "$name" = interrupted-save ] || [ "$name" = compact-save ] || [ "$name" = bank-ui ] || [ "$name" = continuous-combat ] || [ "$name" = audio-combat ]; then cat "build/emu-logs/$name.log"; fi
    else
      echo "FAIL $name (see build/emu-logs/$name.log)"
      touch "build/emu-logs/$name.failed"
      exit 1
    fi
  ' _ {}
runner_status=$?
if [ "$runner_status" -ne 0 ] || compgen -G 'build/emu-logs/*.failed' >/dev/null; then
  echo "--- failed logs ---"
  for f in build/emu-logs/*.failed; do
    [ -f "$f" ] || continue
    echo "=== ${f%.failed}.log ==="
    cat "${f%.failed}.log"
  done
  exit 1
fi
echo "All emulator tests passed."
