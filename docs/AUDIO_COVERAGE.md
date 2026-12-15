# Gameplay audio coverage

Presentation only: preserve original gameplay, RNG, checkpoint boundaries, save layout and separate music/master sound options. Never emit sound from controller-neutral rules or speculative auto-combat preparation.

## Frontier (#557)

Frontier handles keys before the common menu handler. Its desk emits one
cue for each change, including quantity entry and cancel. Buying and selling,
installation, repair, job acceptance, combat, seizure and charter outcomes
use the matching effects. The mission uses the quest score, the sector map
uses navigation, and a duel takes encounter priority. Other tabs use dock
music. New Game+ rankings have explicit entry and back cues.
`emulator_frontier.py` traces 13 input and scene pairs at the sequencer
on a disposable Haven save. This checks routing. Speaker balance and
physical output remain listening tests.

## Ignored controls (#561)

Record pages, career slots and fixed confirmation prompts filter the shared
key sounds to their own controls. Opening Achievements from Career or
Rankings plays Confirm. The menu test checks ignored Down on Rankings,
New Game+ ranking entry and return, achievement entry and exit, and ignored
Select on the career chooser. These sound checks run without changing saves.

## Four-channel score

All eight scenes have new, original music. The boot interval D–A–E is a radio call that returns in the title, chart and dock music. The moon ending answers it in D major. The shared pulse and noise voices yield to effects on the first frame, including any rests in the effect. The melody and bass stay independent. Both outputs carry the complete mix.

Some bass notes last 96 frames. The wave channel’s length timer expires in about 60, so ties refresh the timer without restarting the waveform. The capture checks channel 3 against the total sounding frames written into each loop, including holds and rests.

| Scene | Piece | Bars | Frames per sixteenth | Loop at 59.73 Hz |
| --- | --- | ---: | ---: | ---: |
| Title | Beacon Rising | 16 | 7 | 30.0 s |
| Dock | Blue Hour on Pier Nine | 24 | 9 | 57.9 s |
| Chart | Parallax | 16 | 10 | 42.9 s |
| Encounter | Closing Speed | 16 | 6 | 25.7 s |
| Quest | Cipher | 16 | 8 | 34.3 s |
| Moon | First Light | 8 | 7 | 15.0 s |
| Retirement | Last Ferry | 8 | 11 | 23.6 s |
| Defeat | Last Known Position | 8 | 12 | 25.7 s |

Edit the bars directly in `src/audio_score.h`. Each bar shares one clock across the melody, wave bass, answering pulse and noise pattern. The chart and dock remember the next bar when you leave. Returning to the title resets both bookmarks. Music uses elapsed VBlanks in the foreground and skips stale rows after a long render or save. Long blocking work can still cause gaps in the backing music.

The cursor, confirm, cancel, skill allocation and comparison sounds wait until the next foreground tick so an actual result can replace the generic click. Held scrolling is limited to one tick every ten frames. Routine input leaves screen drawing the full VBlank budget. A result takes priority over navigation while it plays.

Longer effects start immediately. The foreground copies up to three six-byte cue descriptors from bank 2 before arming the interrupt. A temporary VBlank callback reads their notes and pitches directly from fixed ROM through redraws and saves. It never switches banks or accesses gameplay. The foreground removes the callback when idle. Hardware length limits bound noise tails. Master mute cancels playback. Music off leaves effects available.

The listening atlas records 80 scenarios covering all 57 cue types. It includes a two-second held scroll, real loans and payments, crew and ship changes, setting and clearing a route, salvage, separate fuel and repair work, and two automatic combat stops. Arrival clips include the preceding warp. The verifier expects all four voices in each new theme and preserves the original two-voice checks on archived captures. Use `--minimum-clips 76` with this score. Speaker and headphone listening on the target hardware remain open.

## Added action effects

| Event | Cue |
| --- | --- |
| Free a skill point, assign one, finish all 20 | Descending fourth, rising fifth, three-note ready signal |
| Switch between showroom and comparison | Paired chimes |
| Market and orbital purchases | Trade |
| Market and orbital sales, equipment sale | Sell |
| Loan, payment | Borrow, repay |
| Wreck salvage, boarding | Salvage |
| Blocked trade/equipment/warp, invalid encounter | Denied |
| Manual fuel, repair, combined service | Fuel, repair, service |
| Fitted equipment, upgrades | Equipment |
| Escape pod installation | Pod |
| Insurance, music, reduced motion, flight and combat switches | Rising on or falling off pair |
| Ship purchase, crew changes | Ship, hire, dismiss |
| Route target set or cleared | Track, untrack |
| Manual newspaper purchase and page turns | Paper |
| Patrol inspection, seizure, bribe, blackmail | Clearance, fine, bribe, ransom |
| Captain training and beneficial tonic | Skill |
| Strange tonic | Unstable pitch after the same two opening notes |
| Quest pickup, Dragonfly clue, ordinary reward, lottery, failed quest | Assignment, clue, quest, jackpot, failed |
| Arrest, surrender, artifact loss, littering, automatic safety stop | Alert |
| Committed attack with pulse, beam, military or Morgan laser | Descending chirp, sustained beam, broken pulse or rising sweep |
| Retreat and revealed damage | Evade, hit or shield |
| Singularity transport | Falling sweep, pause and two high pulses |
| First moon claim and retirement | Major resolution and reversed launch call |
| Opponent defeated, player destroyed, escape pod rescue | Win, loss, rescue |
| End of animated approach; passive pass to next contact or port | Landing or contact |
| Manual save | Save |
| Jettison and dumping | Discard |

The strongest fitted class selects the attack sound, matching the displayed volley. The two bottles give no hint about their contents before the drink action. Moon, retirement and defeat themes wait for the corresponding ending cue to finish. Restoring a completed career starts the theme without replaying the cue.

In a continuing round, the attack or retreat leads into a shield or hull impact, then the safety alert when applicable. Hull damage takes priority over shield damage. A decisive outcome has its own cue after the checkpoint. Reduced-motion travel uses the warp cue without a second arrival cue. Idle autosaves and automatic service/news remain quiet. No audio for unpublished combat rounds or redraws.

## Historical development notes

The following sections describe earlier revisions, including the prior two-voice score and foreground-only effects. The current arrangement and capture requirements are above.

### Listening acceptance at the time
- Flight Academy now uses the same navigation, transaction, warp, service, equipment, combat and simulated-save cues, with no writes to gameplay or SRAM.
- Achievement jingle when the achievement branch lands (not on base main at audit time).
- Channel 4 now adds short original noise bursts for lasers, shield/hull impacts, explosions, warp/retreat, landing, service, equipment, cargo ejection and newspaper. The 256-Hz length counter stops noise even if the foreground stalls.
- The sequencer now advances by delivered VBlank deltas, not sampled main-loop calls. It discards expired notes (and skips whole music loops) without replaying a backlog or changing ROM banks in an interrupt. Short pulse and noise sounds have hardware length limits. A render/save can still leave an audible gap; continuous ISR music is not implemented. Measure real cadence and latency in CI and on hardware.
- Emulator tests check title/menu, settings, dock/encounter tracks and actual bank success, denial and manual save sound. Add scenario coverage for other effects and all endings.
- Listen on Chromatic speaker and headphones: distinctness, volume, fast combat, reduced motion, mute and resumed careers. Intended coverage is not listening acceptance.

## Bank placement
The controller bank (5) exceeded 16 KiB by about 300 bytes after the result cues. The renderer now lives in bank 31, which had 13,090 contiguous free bytes in the green soundtrack build. Shared transient UI fields stay in one instance in main.c; no save layout change or extra copy of STGame. The existing fatal bank-overlap check and all latency comparisons remain enabled. Combined ROM/latency verification pending.

## APU pass verification
Original score tables were checked for equal melody/bass lengths (dock 960, encounter 320, title 400, navigation 384, quest 448, victory 384, retirement/defeat 512 frames). The expanded actual-ROM test exercises noise/pulse overlap, bounded noise length and no music/SRAM changes through the deterministic warp/combat practice actions. CI and real listening remain outstanding.

### Follow-up on the first APU CI run
The initial all-on visual review passed its native art, quest, and training checks but one START edge was captured at sample 480 in the combined build and 479 in the baseline at nominal delay 59. The test now logs a one-sample boundary mismatch and retries at a neighboring delay to match the *actual captured* START sample. Every tested neighborhood must still produce identical complete save records at an identical sample, preserve the two-second startup gate, and use distinct samples; no seed/SRAM writes or tolerance of mismatched saves. The note sequencer's normal-frame fast path and compact channel-4 cue lookup also reduce foreground work. Title music's initial delay starts when the title cue actually plays after loading the mural. New regressions validate every score loop's length and confirm noise is muted by master sound. Fresh CI is required.

## Actual ROM listening atlas
The **Actual ROM audio listening atlas** workflow builds the ordinary production ROM and existing deterministic scenario planner. It exports original stereo APU samples as unnormalized 16-bit PCM WAV from PyBoy 2.9.0 (signed 8-bit samples scaled by 256). No alternate score synthesizer or test-only ROM is used. All eight music scenes are recorded for at least one loop; bank actions, menu navigation, Flight Academy simulated buy/sell/warp/service/equipment/laser, actual shield impact and destruction, mixed automatic combat, and master-mute warp are recorded separately. Production-codec fixtures identify prepared encounter/ending boundaries rather than claiming a fresh-career playthrough.

Download **starport-trader-audio-atlas** from the Actions run and open its README and manifest. The manifest binds every clip hash, sample count, peak/RMS, PCM rail counts, APU channel activity, and before/after screen labels to the exact source commit and ROM checksum. PCM rail counts are diagnostics, not physical clipping or subjective quality acceptance. No new ROM code or save fields. Locally, after installing the pinned emulator and building the default ROM and planner:

```sh
make all build/career-replay-planner
python scripts/emulator_audio_atlas.py build/starport-trader-preview.gbc build/career-replay-planner build/audio-atlas --commit "$(git rev-parse HEAD)"
```

Human listening on the generated files and physical Chromatic acceptance remain separate gates. The first atlas run is pending.

The atlas also includes real market buy/sell, real combined service and a real quest reward, with the resulting stock, cargo, condition or credit change asserted. Extract the ZIP and open `listen.html` for a local-only listening page with original WAV playback and per-clip level diagnostics. Active RMS excludes entirely silent 20 ms windows to compare short effects without trailing-silence bias. Whole-clip RMS, PCM rail counts and exact SHA-256 provenance remain available. The page never autoplays or normalizes a clip. Native capture CI is still required.

### First capture evidence and recovery
The first atlas run ([48590375747](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48590375747)) verified the ROM header/bank budget, then captured the title motif, title/dock/navigation/encounter loops and mixed continuous combat with no PCM rail hits. Active RMS: title -35.45, dock -35.52, navigation -36.21, encounter -36.37, and mixed combat -31.41 dBFS. It stopped at the illustrated moon claim because the shared screen decoder did not have the default production quest flags enabled. This is a capture-harness failure, not evidence of an invalid quest or bad audio. The new script reuses the exact all-ten-batch decoder configuration from `emulator_production_quests.py`, retains every real screen/outcome/APU assertion, isolates independent scenario failures, checks all 28 expected names, and writes an explicitly incomplete diagnostic manifest/page on failure. CI still fails if any scenario is incomplete; the separately named partial artifact preserves completed WAVs instead of losing them. The fully verified atlas remains pending.

## Extended native arrangements and uncommon-effect evidence
The first complete 28-clip atlas passed both workflows in #395 (see [artifact](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48609786686/artifacts/16435962320)); all eight themes were distinct and none of the 28 recordings had PCM rail samples. Master mute was exact digital silence. The new musical pass preserves each original A phrase and its envelope, adding an original contrasting B phrase for the five recurring themes (dock 1920 frames/32.1 s, encounter 640/10.7 s, title 800/13.4 s, navigation 768/12.9 s, quest 896/15.0 s). Three short ending themes remain unchanged. Both voices have an exact A/B boundary and identical total durations, validated by the source regression. All new durations are checked against the atlas metadata; no new audio settings, scene switching, gameplay changes or SRAM writes. The atlas grows to 32 clips with manual newspaper purchase, paid cargo disposal, manual retreat and pirate surrender, all performed through real controller actions and existing codec fixtures. Fresh native ROM/latency tests and listening review are required. Escape-pod rescue, additional police outcomes, and physical listening are still outstanding.

## Arrival outcome precedence (reactor meltdown)
The final route action can return ADVANCED, TRADED or another ordinary encounter outcome even though the original rules subsequently resolve the reactor's fatal arrival or escape-pod rescue. At the actual committed arrival, the controller now prefers the meltdown outcome cue to landing, generic trade, or warp. For normal animated quiet rescue, warp still plays on departure and rescue plays at approach reveal; reduced motion plays rescue directly. Terminal encounter feedback is dispatched after the existing checkpoint so the initial note is not consumed by save latency. No route, quest, save, RNG, or economic rule is changed. Eight new actual-ROM atlas scenarios cover final-contact pass, orbital buy, orbital cancel, quiet warp, with/without pod and reduced motion. Host fixtures validate the actual outcome using the existing rules before writing the initial record. Native CI is pending. The 32-clip extended soundtrack baseline (#398) is merged and passed both workflows; physical listening remains outstanding.

## Integrated audio acceptance and independent verification
PR #402 is merged after all 21 workflows passed on the integrated head including #401. The [final 40-clip native atlas](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48662399070/artifacts/16464711071) contains 9,483,925 stereo sample frames (197.5818 s), peak -17.54 dBFS, zero rail samples and exact master-mute silence. The matching [tested ROM](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48662399204/artifacts/16462791985) has SHA-256 `91796890a44140b871f3028ce5912b0e68db644761f0728917dba2304e4a3ae4`.

A separate verifier now reopens the actual WAV files from the artifact, recalculates integer PCM energy, peak, RMS, 20-ms active-window energy, sample counts, channel means and rail counts, checks WAV hashes, eight distinct themes, the complete scenario inventory and exact mute silence, and optionally binds the report to a local ROM and source commit. It rejects partial atlases and digital rail hits; this is a conservative digital headroom gate, not an assessment of analog speaker clipping or listening quality. Manifest channel-activity fields are checked for internal consistency, not independently observed by the offline verifier. For current CI use:

```sh
python scripts/verify_audio_atlas.py build/audio-atlas --rom build/starport-trader-preview.gbc --commit "$(git rev-parse HEAD)" --minimum-clips 40 --report build/audio-atlas/verification.json
````

The same command accepts a downloaded ZIP without extracting it. For historical archives omit the minimum or set 28/32 as appropriate. NumPy is the only nonstandard dependency (already installed with PyBoy in CI). Local verification passed all 100 WAVs from the 28-, 32-, and 40-clip archives; the latest ROM hash also matched. Nine deliberate negative cases were rejected (partial, false metric, duplicate, unverified scenario, false hardware claim, corrupted WAV, extra WAV, wrong source commit, valid-hash PCM rail hit). The verifier does not authenticate a modified manifest and cannot establish human or physical acceptance. Use a trusted CI artifact; physical listening remains open.
