# Chromatic cartridge verification

**Hardware result pending.** The emulator checks establish ROM behavior in PyBoy. Record the checks below on the target handheld and writable cartridge before tagging a hardware-verified release.

| Record | Result |
| --- | --- |
| ROM filename, source commit and SHA-256 | |
| Chromatic model and firmware | |
| Flash cartridge model, programmer and firmware | |
| Tester and date | |

Use a cartridge and programmer that support the build’s MBC5 mapper, the exact candidate ROM size (4 MiB by default) and 32 KiB battery-backed SRAM (four distinct 8 KiB banks). Download the ROM artifact from a successful Actions run for the exact candidate commit; extract the .gbc and compute its SHA-256 before programming. A passing emulator run is not a physical result. Follow the cartridge maker’s programming instructions and back up existing SRAM before replacing either the ROM or a saved career. Keep the checked ROM and a copy of its SRAM together.

### Before programming: match the software-accepted candidate

Download `v1-software-acceptance` and the appropriate package
(`starport-trader-tested-gbc` for ordinary play or
`starport-trader-achievement-review-tested-gbc` for achievements and NG+)
from the **same successful aggregate acceptance run**. Extract each cartridge
into its own directory. Each needs a separate disposable save. Substitute
the desired package directory for `distribution` below. From the repository,
run the read-only preflight (no programmer or SRAM dumps required):

```sh
python3 scripts/verify_chromatic_readback.py distribution \
  --preflight --acceptance-record acceptance/software-acceptance.json
```

This checks the package SHA-256 manifest, declared mapper/size/header
checksum, source commit, ROM and source ZIP hashes against the downloaded
software acceptance record, all nine required workflows, and the selected
cartridge's native capture count. The integrated check also matches
`review-build.json` with the record. Older eight-workflow records apply only
to their original ordinary cartridges. A mismatch means stop and retrieve the matching artifacts.
The result includes the record hash and run URL; keep it with the tester's
log. It is a local consistency check, not authentication of the CI record,
physical readback, or visual approval. Retrieve evidence directly from the
trusted GitHub run. The later full readback command also accepts
`--acceptance-record acceptance/software-acceptance.json` to bind both
reports to the same candidate. Back up the cartridge before programming.

| Check | Pass condition | Result |
| --- | --- | --- |
| CGB speed | Confirm title, ordinary play, audio, menu transitions and autosaves run normally. Create, replace and resume careers; verify the selected clock policy for flicker, freezes or lost input on Chromatic and original GBC if available. For loading-only, cover both transitions; for permanent double speed, cover startup and sustained ordinary play. | |
| Cold boot | The title art and animation display. On the splash, A/START starts or resumes the selected career or views its completed result. SELECT opens Career Menu; there SELECT opens commander setup, UP opens the four-career selector, DOWN opens shared rankings, B toggles sound and LEFT returns to the splash. | |
| Cartridge preferences | Disable sound, disable music, enable reduced motion (splash SELECT → Career Menu RIGHT opens Flight Controls; A toggles motion, SELECT toggles music), select another career, and power cycle without START. Verify all three presentation preferences and selected career restore; re-enable sound without re-enabling music. Career records must remain unchanged by these global UI settings. | |
| Start and trade | From the splash, SELECT then SELECT opens commander setup; allocate all points, choose difficulty and start with A/START. Buy water, confirm that the credits and cargo change, then sell it through the market’s Sell tab. | |
| Deferred autosave | Buy or sell twice quickly at a port; leave the controls untouched for at least six seconds. Power cycle without pressing START; verify both trades. Repeat with a manual START save or hold START for two seconds to save and return to title immediately after trading. Hold a direction during a pending save and check navigation remains responsive. | |
| Port save | Record current system, credits, day, fuel and cargo. Press START at the spaceport, wait for the screen to settle, then turn the handheld off and back on. Continue restores the recorded values. | |
| Warp | Confirm a reachable route. Observe the planetary approach, skip it with A or B on another trip, and verify the destination and fuel. | |
| Encounter save | Play several rounds, power cycle without START and verify the last voyage checkpoint resumes (not unsaved rounds). Repeat using START, verify exact round/hulls and no automatic resume. Verify landing, arrest, escape pod and defeat persist without START. | |
| Flight Academy | From the splash, SELECT opens Career Menu; RIGHT opens Flight Controls, then RIGHT opens the Academy. Read each of five lessons with A/LEFT; B or Done returns to Career Menu. At port SELECT then UP, highlight Auto combat and press SELECT for Combat Options, then SELECT for its lesson. B returns through Combat Options to the same setting without a change. Check speed, hold Right, release and stop instructions at native size. | |
| Combat art | Verify ordinary contacts display recognizable hull shapes with faction colors and special contacts keep unique art. Watch attack pulse and retreat turn/thrust in manual and automatic rounds; cancel before a round and verify no new effect. Reduced motion keeps ships static. Check long labels do not overlap art. | |
| Combat safety | Choose all presets, edit 15/25/35/50% and both observed-event switches; verify per-career persistence and no auto bypass when holding RIGHT. A on a chosen action performs exactly one round. Verify H/S graphical bars and S current/max H-loss text match actual revealed values and pause reason; no false promise of survival. | |
| Continuous combat timing | Select Fast/Medium/Slow on Auto combat. Measure successive visible results (~0.25/0.5/0.75 s). Hold D-pad Right to boost and release to restore speed. Tap another button during hidden WRAM preparation and just before reveal, including with Right held: no extra round or revealed damage may occur after a successful cancel. Verify low hull/surrender still stop. No mid-voyage SRAM writes or queued catch-up turns; manual/arrival/defeat saves persist. | |
| Services | Open Bank → Coverage with Right and install a pod, then enable the policy. Save and power cycle. Verify that both services persist and a completed warp increases Fees paid. | |
| Saved crew | Hire an original named mercenary on a compatible ship at their home world using Port Report → Personnel. Check skills and wages, power cycle, dismiss, and power cycle again to verify the dismissal. | |
| Pod recovery | Lose the hull of a ship with a pod fitted. Verify that the career continues three days later with a bare Flea, insurance payout if applicable, a 500-credit charge (or debt), and the pod, policy, cargo and equipment removed. | |
| Career save | Confirm retirement on a disposable career, record the score, then power cycle. The title offers **A: LAST RESULT**. Open it and verify the ending and score, then check that the rankings show the score once. | |
| Moon result | With a current-format completed moon career, select **A: LAST RESULT** and verify that the result, balance and ranking survive a cold boot. | |
| Replace career | Start a new career with a saved one present. Cancel the first confirmation, then confirm on a second attempt. Power cycle and verify the new career and the prior rankings. | |
| Four careers | In each slot start a differently named captain, record distinct credits and days, hold START for two seconds at port to save and return to title, and select the next slot. Cold boot, select all four, verify each name, credits and days. Replace only slot 2 and check slots 1/3/4 and prior rankings remain. Verify 32 KiB SRAM readback and independent banks 0–3. | |
| Unsupported preview SRAM | On a backed-up older preview save, program the candidate ROM while preserving SRAM. Verify that Continue is not offered, then start a new career, save and power cycle. Verify the current-format career restores. | |

Link the recorded result from the release issue. Include the failing step, observed behavior and affected ROM or SRAM if a check fails.

## Read-only SRAM evidence for the physical gate

After the four-career test, save each career at least twice and power-cycle the device. Use the cartridge programmer to read all 32,768 raw SRAM bytes to a new file. Keep the original backup separately. Obtain the exact candidate's schema and record size from the `SRAM BUDGET` line in its successful GBC emulator log. For example, for a candidate whose log reports schema 19 and record 2989:

```sh
python3 scripts/inspect_sram.py before.sav --schema 19 --record-bytes 2989 --require-redundant > before.json
```

The JSON lists header/CRC status and the wrap-safe newest record for each career, the dump SHA-256, and decoded global settings. Then make a distinct, visible change to career 2, save it, power-cycle and read a second dump. With the same candidate schema and size:

```sh
python3 scripts/inspect_sram.py after.sav --schema 19 --record-bytes 2989 --require-redundant --before before.sav --only-career 2 > after.json
```

The second command fails if another career's bytes change (only the two documented global metadata bytes are excluded and reported separately), if career 2 did not change, or if a record fails its header/CRC check. Repeat for the other banks as needed. Attach the reports and record the visible captain names and balances; a CRC-valid record can still be semantically invalid, so verify cold Continue as well. The utility never writes to the dump or cartridge; it is not a programmer and cannot establish physical results without actual hardware readbacks. Use the exact candidate values, not these example numbers.

## Optional full four-bank evidence chain

If the programmer supports raw ROM readback, read the full flashed candidate ROM
back to a separate file and use this offline verifier. It complements the
simpler one-bank check above; do not repeat the entire gameplay checklist
just to produce it. On a backed-up disposable cartridge:

1. Create four distinguishable captains and make two completed saves in
   each slot. Read the complete 32 KiB SRAM as `baseline.sav`.
2. In each of the four slots, make one distinct visible change (e.g. a
   small purchase), save, power cycle, confirm Continue restores it, and
   read the full SRAM. Keep the dumps in chronological order. Do not make
   other career changes between those captures.
3. Finally cold boot, verify the four careers without editing them, and
   read `cold.sav`. Keep programmer, cartridge/firmware, tester, date and
   visible observations in the checklist.

For an extracted tested package directory `distribution` and a candidate
reporting schema 19 and record size 2989 (substitute actual candidate values):

```sh
python3 scripts/verify_chromatic_readback.py distribution \
  --rom-readback flashed.gbc --baseline baseline.sav \
  --step 1 after-1.sav --step 2 after-2.sav \
  --step 3 after-3.sav --step 4 after-4.sav \
  --cold cold.sav --schema 19 --record-bytes 2989 > readback-evidence.json
```

Each `--step` describes exactly one changed career in the actual capture
order (any slot order is permitted). The verifier checks the ROM readback
against the package and its SHA-256 manifest, all eight CRC records, distinct
newest payloads, wrap-safe sequence progress, actual payload changes, no
stray writes to other banks, and retention across the final cold readback.
Global selector/settings changes are reported separately. It never edits the
dumps. If a programmer cannot read ROM, use the original procedure and
record that limitation instead of fabricating a readback.

Attach the JSON and link the exact tested Actions run. A successful byte
comparison is **not** proof of physical origin or game semantics; the output
deliberately leaves `hardware_verified` false. The tester must still record
actual device behavior and the remaining checklist results. Do not upload
private family SRAM files publicly without the owner's permission.

## Optional double-speed A/B power measurement

The loading-only control temporarily uses native CGB double-speed mode during new-career initialization and resume, not a firmware overclock. Boot, ordinary play and routine autosaves run at normal speed in that control. Switch near VBlank, restore normal speed even when loading fails. Original CGB hardware can briefly disrupt video during a switch; Chromatic FPGA behavior requires physical verification. For a diagnostic normal-speed ROM from the **same commit and save schema**, use:

```sh
make ROM=build/starport-normal.gbc GBC_CPPFLAGS=-DST_FORCE_NORMAL_SPEED
make ROM=build/starport-fast.gbc CLOCK_POLICY=loading-only
python3 scripts/emulator_latency_test.py build/starport-fast.gbc build/starport-normal.gbc
```

On a Chromatic, compare the same cartridge/firmware, brightness, volume, and starting state. Use a USB power meter with batteries removed and direct USB-C power (supported by ModRetro), so battery charging does not confound the measurement. Record average watts over a stable title, idle spaceport and repeatable trading/warp sequence; separately record new-game and resume wall time and energy per operation (including the first completed restored screen and return to normal speed). USB input power is a proxy, not a direct battery-runtime measurement. Do not infer a Chromatic power delta from original GBC silicon. Only loading intervals should differ in speed, so compare energy per new career and resume rather than extrapolating a continuous turbo penalty. Retest audio, display, input and SRAM on the physical device.

### Permanent double-speed experiment (separate from release acceptance)

Compare the loading-only control against permanent native CGB double speed (`ST_ALWAYS_DOUBLE_SPEED`), **not** the `ST_FORCE_NORMAL_SPEED` diagnostic above. The proposed 4 MiB default is permanent double speed; do not merge the activation change until physical compatibility and power have been accepted. From a successful [Permanent double-speed native benchmark](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/clock-policy-benchmark.yml) run, download `clock-policy-tested-pair` after all eleven matrix jobs pass. It contains the two same-build 4 MiB ROMs, their SHA-256 checksums and the tested checkout commit; both use the production feature profile with the optional moon finale off. From the extracted directory:

```sh
sha256sum -c clock-roms.sha256
cat clock-pair.txt
```

Use `clock-normal.gbc` for the loading-only control and `clock-double.gbc` for permanent double speed. For a local build, use the same checkout and toolchain with fresh, distinct ROM paths: `make ROM=build/clock-normal.gbc CLOCK_POLICY=loading-only` and `make ROM=build/clock-double.gbc CLOCK_POLICY=double`. Do not mix older reference cartridges or different feature profiles. Each ROM path has a build-configuration stamp: changing effective compiler flags or ROM bank count rebuilds the same output, while identical configuration retains it. Separate paths are still preferred for preserving both physical A/B cartridges.

- Back up the cartridge and use the same disposable initial SRAM state for both runs; power off before removing or reprogramming it. Match device/firmware, brightness, audio settings, cartridge and power source.
- Alternate A/B/A/B/A/B to reduce warm-up and measurement drift. With a USB power meter (if available), record average power over identical 60-second idle title and landed-port intervals, then energy and elapsed time for the same repeatable trading, navigation and service sequence. Restore the initial state for each trial. Record raw measurements and units; compare median watts for idle and median energy per completed sequence. USB input power is only a proxy for battery draw.
- On both ROMs, check cold start/resume, market/shipyard/port transitions, immediate and prepared local-chart entry, held input, audio cadence, ordinary save/cold resume and four-career isolation. Note any flicker, missed input, audio change, freeze or save mismatch. Repeat on original GBC if available.
- Record tester/device/firmware, run link, both verified hashes, power measurements and observations in [#301](https://github.com/jjoshua2/starport-trader-gbc/issues/301). Missing meter readings are unmeasured, not zero; emulator timings are not hardware measurements. Do not promote the clock policy on this checklist alone, or treat the pair as the software-accepted release package.


### Controller repeat and quantity shortcut (pending physical verification)
- [ ] Check tap vs held D-pad in the market, map, catalogs and name editor; release and reverse without overshoot. Verify market tabs toggle once per hold.
- [ ] Hold A/B/START/SELECT across screens; actions must remain single-shot. Verify SELECT max/one in quantity dialogs, B cancellation and confirmed quantities within available stock, credits and cargo space.

### Fitted equipment (pending physical verification)
- [ ] Shipyard SELECT shows all nine positions without clipping; check empty/unavailable slots, partial shield strength and special equipment. A does not modify equipment. B returns to the shipyard.
- [ ] Check buy catalog selection survives closing and sell browsing, and ship browsing starts at the current hull.

### Session selection memory (pending physical verification)
- [ ] Reopen the market after switching tabs, travel, and encounter cargo dialogs; verify the last market commodity remains selected. Switch careers and verify the default Water/Buy selection.
- [ ] Reopen the Navigator after selecting a destination; verify the route and confirmation agree. Travel to a new port or change ships/fuel and verify only valid normal routes can be confirmed.

### Quest log pagination (pending physical verification)
- [ ] With seven or more active missions/rewards, use UP/DOWN to reach every entry. Verify reserved bays, passenger notes and remaining warps stay visible; B returns and reopening starts on page one.

### Singularity quick navigation (pending physical verification)
- [ ] With the portable singularity active, tap or hold LEFT/RIGHT to skip ten destinations per action. UP/DOWN still selects one; returning to normal warp restores ordinary route constraints. A must show a confirmation before a jump is committed.

### Layout and partial redraws (pending physical verification)
- [ ] Browse quickly through normal and singularity routes; no stale route tiles, clipped names, palette changes, or flickering commodity art. Compare back/reopen with the selected target unchanged.
- [ ] During one ordinary landed trading loop, tap B at the port to open the local chart; START switches between local and galaxy views, SELECT changes galaxy mode, and B from either chart returns to the port. Compare immediate entry after landing with reopening after trading/idle time. With a disclosed quest selected for tracking (Port Report → Quest Log → SELECT), check the complete goal name/distance, gold quest marks and white selection cues, including a distant goal if available. Confirm and cancel a warp; refuel or travel and recheck actual reachability. Watch for lost input, interrupted audio, flicker, or stale sprite/color data after returning to the port/market. Record observed behavior on the candidate hardware, not emulator frame counts. The existing automated Tarchannen/Gemulon width fixture covers the exact longest-name case; no special trip to those planets or additional hardware matrix is required.
- [ ] Check fully populated save slots, long commander names, large balances/day counts, fitted shields, and long newspaper headlines. Blocked equipment purchase shows its reason without a confirmation; valid purchases still require A twice.

### Existing interrupted-save regression
- Automated PyBoy test: `python3 scripts/emulator_interrupted_save.py build/starport-trader-preview.gbc build/career-replay-planner`. It captures SRAM from actual controller-driven commits and cold-boots representative pre-commit, interrupted and committed snapshots, verifying account balances, debt, rankings, and foreign-bank isolation.
- For ordinary physical acceptance, use the normal save and cold-boot steps above, including a completed result and career replacement. Wait for the operation to finish, turn the handheld off before removing the cartridge, and keep backups. No deliberate hot cartridge removal or precisely timed interruption is required. The automated regression already checks interrupted publication in the emulator; it does not establish electrical write behavior.

### Controller convenience (pending physical verification)
- [ ] Hold a direction in commander setup, shipyard, quantity, exact bank amount and cargo-reserve settings. Release stops movement. Holding A, B, START or SELECT must never commit multiple transactions.
- [ ] Verify correct market reasons while changing goods, switching Buy/Sell and reopening. Exercise the debt limit, no stock, full/reserved hold and no owned goods.
- [ ] Enable continuous combat and interrupt with each button; check low-hull/surrender/retreat pauses and cold resume without restarting auto mode.

### Docking dashboard
- [ ] Verify the owned hull silhouette on the hub and Service Ship, fuel/hull bar fill and readability on the Chromatic LCD. Scroll through all six hub actions and the three service modes; no flashing, stale selection or art bleeding into the market, map, shipyard or encounter.

### Optional Flight Drill (pending physical)

From the splash, SELECT then RIGHT opens Flight Controls; DOWN enters the simulation; it is also available from any Flight Academy lesson. Try a canceled purchase, held quantity, route selection/confirmation, partial sale, service/equipment, one-round A, auto SELECT/hold RIGHT/release/B stop, retreat and simulated START. B exits. Confirm all four saved careers, rankings and cartridge preferences are unchanged; repeat with reduced motion and from the live port's combat lesson. The physical test is not yet recorded.
