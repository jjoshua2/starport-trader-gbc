# Career, opening, training and integrated-menu polish audit

**Audit date:** 14 December 2026. **Current main:** `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`, tree `87699ebefb9699098d60effe9f9daf5c6cd28dd7`.

**Result:** five concrete issue drafts: two misleading/missing messages and three scoped presentation improvements. No new gameplay, save-loss, broken control, clipping or animation defect was found in this domain. The NG+ presentation draft includes a measured outcome-color inconsistency. No production files were edited, no issues were filed, and no commit was made. The worktree remains clean on `audit/career-quality-20261214`.

## Findings ready for root deduplication and filing

| Order | Draft | Classification | Observed result |
|---|---|---|---|
| 1 | `drafts/01-empty-captain-name.md` | Usability bug | An all-space custom name still offers A Accept; A leaves the exact native image unchanged and provides no explanation. Reproduced in ordinary and integrated ROMs. |
| 2 | `drafts/02-achievement-context.md` | Misleading status | Records → Explorer says No active career while the same selected slot offers Continue; after resume the live Career browser shows its real 1/30. Profile-only loading is intentional, the absence wording is inaccurate. |
| 3 | `drafts/03-integrated-setup-polish.md` | Presentation enhancement | Integrated setup and unused-points confirmation retain pale, thin-heading compositions that visibly lag ordinary setup and newer authored screens. Preserve their extra budget/rule density. |
| 4 | `drafts/04-legacy-dispatch-polish.md` | Presentation enhancement | Captain/fact, route, deadline/reward and action are largely ungrouped text. Completed/expired contracts are especially sparse. Improve an existing single page without changing contracts. |
| 5 | `drafts/05-ng-rankings-polish.md` | Presentation consistency | NG+ lacks the current Classic board's heading/record treatment. Actual SHIP LOST uses Info attributes 2 in NG+ but Danger 5 in Classic. |

These are deliberately scoped. The visual enhancements are not described as broken gameplay or a blanket demand to add artwork. The message drafts state exact before/after behavior and narrow acceptance criteria. Each draft includes reproduction, source anchors, individual native images, and native/2× contact-sheet names.

## Provenance and deliverables

Evidence root: `/workspace/scratch/a1f8739fcd72/starport-navigation-controls/build/quality-career/`.

- Ordinary ROM: root `build/controls-ordinary.gbc`, SHA-256 `64bacb48863a565b2a6040e726296fc693cca3422e857cbe44e250cf15704e40`.
- Integrated ROM: this worktree `build/controls-integrated.gbc`, SHA-256 `1b70050f3fcc9d79a868812371a590c54e2f4f0bb9b7277603582bb9815e268c`.
- Both were built and bank/header verified at PR #522 commit `e5c6cd0de2e00dae35675ef134693c9c464dbcf2`. Their production source files are identical to current main. The complete diff from that build commit to audited main is only `scripts/emulator_port_test.py`; no ROM input differs.
- Integrated fixed bank 0 tail remains 11 bytes; bank 13 tail 59 bytes. Shipping builds were preserved and not rebuilt during this audit.
- The matching integrated planner is `build/achievement-quest-planner`; ordinary uses root `build/career-replay-planner`.
- `provenance.json` records ROM and fixture hashes. `capture-manifest.json` records every PNG's path, dimensions and SHA-256.
- **423 native 160×144 capture files** across the audited families; 128 Academy captures were copied byte-for-byte from the verified exact-ROM acceptance runs, and 295 were captured during this audit. Repeated screenshots are coverage/evidence files, not a claim of 423 distinct screens.
- **448 total PNG files:** native captures plus comparison sheets. Five finding-specific sheets have native and exact nearest-neighbor 2× versions. Animated evidence includes `title/title-motion.gif` and `motion/{retirement,defeat,moon-finale}.gif`, sampled from real emulator frames, without reconstructed scene frames.
- The broad composition comparison is `comparisons/career-compositions-native.png`. Additional review sheets are `academy-help-native.png`, `practice-native.png`, `opening-native.png`, `endings-native.png`, and `achievement-browser-native.png`.

### Fixture boundaries

The dedicated `build/achievement-core-review.gbc` was built only to obtain missing archive fixtures; it was not used as the UI under review. `scripts/emulator_achievement_core.py` emitted `legacy-fixture.ram` and `.courier.ram` with the real banked rules and CRC codec. Previous accomplishments are fixture boundaries. New newspaper reading, acceptance, flight, delivery, reporting, payment, NG+ creation/retirement and the fifth moon win were performed through actual shipping controller input.

The audit-only `ng_defeat_fixture.c` starts with the existing genuinely unlocked 21-point terminal fixture and applies the existing preterminal-contact helper. It encodes/round-trips the current codec; the shipping ROM executes the lethal round and records the loss. No outcome or display color was patched into live emulator memory.

Existing initial/terminal-save suites intentionally inject failed commit markers, and the title suite intentionally supplies its established unreadable-name negative fixture. Those captures are labeled failure/corruption cases, not ordinary play. The existing moon reduced-motion helper supplies the cartridge preference codeword as fixture metadata. No fixture or fault behavior is represented as a user-facing gameplay change.

## Complete scope ledger

“Native” below means the current shipping renderer/controller was exercised. “Source” notes a reviewed variant not separately manufactured as a screenshot.

| Family/state | Coverage and assessment | Evidence |
|---|---|---|
| Title splash | Native active, empty, result and unreadable prompts; selected slot cue; actual animated and reduced-motion states. Retain authored splash. | `title/slot-*-title.png`, `unreadable-title.png`, `reduced-motion.png`, `title-motion.gif`, `summary.json` |
| Career Menu | Native named active slots, full 20-character name, empty/result/unreadable menu; exact direct A/Start routing. Uppercase shortcut grid is intentional. | `title/slot-*-menu.png`, `unreadable-menu.png` |
| Slot picker | Native all four full-width occupied slots plus real family selection/cancel and empty/result transitions. Identity colors and arrow remain independent. | `career/ordinary-slots.png`, `title/summary.json` |
| Ordinary commander setup | Native ready/unspent point states, edit/restore, name entry and cancel. Authored helmet/sunrise is a useful quality reference. | `opening/ordinary-setup*.png` |
| Integrated setup | Native Classic 20-point, under-allocation, optional 21-point, 22-point dense rules/fixed-level and guide returns. Enhancement draft 3. | `opening/integrated-setup*.png`, `ng/ng-{optional,bonus,challenge-setup,impossible-plus-full}.png` |
| Generated name picker | Native both column styles, preview, custom entry and cancellation. Existing NG suite verifies retained-name rejection after replacement/reboot. | `opening/*-picker.png`, `ng.log` |
| Custom name | Native default draft, all-space draft, A refusal, one-character recovery/acceptance in both builds. Finding 1. | `opening/*-{custom,empty-before-a,empty-after-a,one-letter,one-letter-accepted}.png` |
| Replacement confirmation | Native ordinary and integrated warnings, exact B cancellation and preserved old record. | `opening/*-replacement.png`, `setup-extras.log`, `initial/` |
| Galaxy generation | Native real constructor progress and finished first port in both builds. Progress caption/art remain appropriate for the short transient state. | `opening/*-{generation,first-port}.png`, `generation.json` |
| First-checkpoint failure | Native empty/active/completed/bonus × reference/retry/cancel: 12 routes, same-candidate retry and durable-only entry. | `initial/*.png`, `initial/summary.json`, `initial.log` |
| Career dossier | Native ordinary maximum-width and integrated regular values; full name, balances, status, return shortcuts. No new issue. | `career/*-dossier.png` |
| Retirement proposal | Native dossier confirmation/cancel, then actual ending through terminal fixture. No irreversible action on Back. | `career/*-retire-confirm.png`, `terminal/retirement-*.png` |
| Commander Stats | Native maximum-width name/record/kill counts and normal integrated state; Base/Ship distinction intact. Efficient static data view retained. | `career/*-stats.png` |
| Lifetime | Native ordinary and integrated zero/general totals plus completed paid legacy voyage/win totals. Full-width/saturation writer source inspected; no new digit defect. | `career/*-lifetime.png`, `legacy/legacy-lifetime.png`; `src/lifetime_ui.c` |
| Classic rankings | Native empty/partial/full-width records and actual loss/moon/retirement; shared heading/outcome colors work. | `career/*-rankings.png`, `ng/ng-classic-rank.png`, `ng/classic-defeat-ranking.png` |
| NG+ rankings | Native bonus retirement, scenario retirement, Impossible+, empty rows and actual loss; confirmed Info-versus-Danger difference. Enhancement draft 5. | `ng/ng-{rank,challenge-ranking,impossible-plus-ranking,defeat-ranking}.png`, `defeat-ranking-summary.json` |
| Retirement/defeat interludes | Native sampled motion, complete summary, all three A/B/Start skip controls, unchanged committed SRAM. Full-scene treatment is intentional. Reduced-motion guard also reviewed in source. | `motion/retirement*`, `motion/defeat*`, `motion/summary.json` |
| Moon finale | Native unskipped descent, three skip buttons, held acceptance, cold mid-scene resume and reduced motion; summary/state equivalence passes. | `motion/descent*.png`, `moon-summary.png`, `moon-reduced-motion.png`, `moon-finale.gif`, `motion.log` |
| Ending summaries and shortcuts | Native retirement, defeat, Classic/NG moon, rankings/title/new-game paths. Back/shortcut chords: 12 cases passed. | `terminal/*-committed.png`, `setup-results/summary.json` |
| Unsaved ending/discard | Native four genuine ending types, retry/discard, neutral failure art, no premature victory cue or award. 8 fault routes passed. | `terminal/*-{unsaved,discard-confirmation,title}.png`, `terminal/summary.json` |
| Flight Controls / Credits | Native literal controls, return path, motion/music values and credits/license page. No new issue. | `academy/controls.png`, `opening/*-credits.png` |
| Five Academy lessons | Native every page, forward/backward transitions, actual Route review → Average Prices teaching path; exact current text and controls. | `academy/lesson-1.png` … `lesson-5.png`, `results.json`; ordinary copies under `academy-ordinary/` |
| Practice trade/travel | Native Port, market/quantity, route/confirmation, arrival and sale; simulated data clear. | `academy/*-{01-port,02-buy,03-route,04-sale,warp-confirm,arrived-port}.png` |
| Practice service/equipment | Native service, equipment market and fitted-laser panel; current staged control labels. | `academy/*-{05-service,equipment-market,laser-panel,service-complete}.png` |
| Practice manual/auto combat | Native manual round, auto running, boost and stopped state; controller/cadence gates already passed on exact ROM. | `academy/*-{06-manual,07-auto,08-paused,one-manual-round}.png`, `results.json` |
| Practice save/completion | Native ordinary no-save, integrated first-token, live-career token and durable replay. Gameplay/RNG unchanged; token is the only allowed mutation. | `academy/*-{save-simulation,09-done}.png`, `academy-ordinary/*-09-done.png`, both `results.json` |
| Flight Options | Native all selected rows, Auto speed/Select Options and zero reserve action state in ordinary/integrated; current selection/toggle distinction is clear. | `career/*-flight-options*.png`; `src/port_ui.c:211–301` |
| Combat Options | Native balanced panel/guide and practice route, with current source and exact prior acceptance captures. No regression from the recent control-teaching work. | `academy/*-combat-options.png`, `academy/lesson-4.png` |
| Integrated level guide | Native all five illustrated levels plus locked Impossible preview assertion, return without changing draft. Preserve distinct authored cards. | `ng/ng-guide-*.png`, `ng.log` |
| Challenge confirmation | Native Hard+ new/replay, four scenario cards, Impossible+ card and fixed level; held Start/cancel invariants pass. | `ng/ng-{challenge-brief,replay,rule-*,impossible-plus-brief}.png` |
| Unused points | Native ordinary bonus explanation and Purist variant, Continue/Edit, held Start/cancel safety. Presentation is paired with setup in draft 3. | `ng/ng-{unused-confirm,purist-confirm}.png`, `setup-extras.log`, `ng.log` |
| Legacy no/unread entry | Native Quest Log with no dispatch or unread origin story: Left does nothing and no unsupported entry is advertised. Defensive No dispatch page is source-only, not forced by invalid state. | `legacy/{none,unread}-*.png`, `legacy-edges.log` |
| Classic legacy survey | Native paid newspaper read, offer, accepted survey, target visit, report, return, filing, completion/cold resume; no payout remains clear. | `legacy/legacy-{newspaper,accepted,report,filing,claimed}.png`, `legacy.log` |
| Paid legacy manifest | Native offer, accepted travel, delivery action, receipt, payment invitation, completed and actual third-jump expiry. Paid route-survey wording and blocked/refuel branches reviewed in source rather than manufactured. | `legacy/legacy-contract-*.png`, `legacy/contract-*.png`, both legacy logs |
| Achievement categories/list | Native all seven categories, both pages where present, All/Unfinished/Earned/New with empty and trained profiles; empty list hides Info and A is inert. | `achievements/category-*.png`, `list-*.png`, `integrated-*-profile-*.png`, `achievements.log` |
| Achievement detail | Native earned, unearned, hidden, numeric and lifetime examples, with same-page return and all-bank isolation. Context issue reproduced separately; not every possible 64-award combination was fabricated. | `achievements/detail-*.png`, `integrated-earned-detail.png`, `context-*.png` |
| Hub achievement notice | Native genuine market award, interrupted header restoration, quiet replay, acknowledgment and no repeat. | `achievements/integrated-{trade-unlock,restored-port}.png`, `achievements.log` |
| Ending achievement notice | Native actual fifth moon → Living Legend; held input, interruption, cold replay, exact header restoration and one isolated acknowledgment. | `ng/ng-result-{unlock,restored}.png`, `result-notices.log` |

## Timing, motion and accessibility evidence

- Title: all 20 glint columns, 16 moon phases, eight lamp states and 160 sampled shuttle frames were observed by the existing native gate. With Reduced motion on, the title image remains identical across 128 further frames. Named active slots resume with both A and Start in **12 frames**; Career Menu settles in **6–8 frames**.
- Generation: the complete Creating galaxy caption appears **7 frames** after Start in both profiles; first port appears at **72 ordinary / 75 integrated frames** in the sampled fresh starts. This is a transient construction view, not a static screen needing added motion.
- Academy: all ten full-page transitions in both verified profiles completed in **5–6 frames**, below the existing 12-frame budget. Actual practice/manual/auto controller scenarios pass.
- Retirement/defeat: source uses a 105-frame interlude, with subtle scene motion. Native sampling found five/six OAM states respectively, and A, B or Start each reached the complete summary in **5 frames** from the tested skip point. Animation and skip did not change committed SRAM.
- Moon: source defines 96 landing frames (24 positions at four-frame intervals) and a 144-frame finale. Native tests observed at least 18 distinct sampled positions, published the committed finale **11 frames after acceptance**, and completed each A/B/Start skip in **8 frames**. Held acceptance does not skip/advance accidentally; a cold resume and Reduced motion display the final summary directly, without replaying the landing or re-awarding the win.
- Notices remain optional overlays: normal input interrupts them and restores the borrowed header. The fifth-moon result notice retains all result data/footer, waits for quiet input, restores exactly, and acknowledges only through the existing isolated bookkeeping path.

No additional animation issue is recommended here. Static statistics/rankings and brief confirmations need good composition and legibility, not automatic animation. The existing title, sunset/defeat panoramas, short lander descent and Academy emblems give these flows distinct identities without delaying ordinary actions.

## Intentional differences and limits to retain

- Preserve the illustrated location, framed narrative and efficient instrument/data families. Uppercase authored splash/shortcut labels, thin tabular text, selected-category weight, and documented dense `SEL`/`L/R` hints are not blanket font defects.
- Integrated setup has more fields and different eligibility than the ordinary editor; polish must fit that content rather than copying a large illustration over it. The current layout was intentional and the new draft requests an enhancement.
- Lifetime right alignment, saturation marker and separate sign handling are correct in source/current native samples. Do not reopen the previously disproved lifetime-digit concern.
- Profile-only Records browsing must remain passive and selected-player scoped. The new status issue asks for accurate context text, not automatic gameplay loading.
- Practice is a simulation: ordinary saves nothing; integrated may persist only Flight School's real completion token. Those intentionally different completion explanations are correct.
- Public versus hidden achievement information, existing rank/scenario separation, contract deadlines and no-payout Classic rules remain unchanged.
- This audit primarily exercised ordinary and integrated **always-double** current shipping binaries. Exact-head loading-only acceptance was already completed before this audit; these presentation proposals still require both integrated clocks when implemented. No new hardware/Chromatic acceptance is claimed.
- Not every numerical boundary, every possible achievement mask, or every blocked contract permutation was newly forced into a screenshot. The ledger distinguishes tested views from reviewed source branches. The five findings depend only on the explicitly reproduced native states above.

## Reproduction entry points

Use the matching verified ROMs/planners and `ST_TEST_ALWAYS_DOUBLE_SPEED=1`. Existing suites: `emulator_title_slots.py`, `emulator_setup_results_back.py`, `emulator_initial_save.py`, `emulator_terminal_save.py`, `emulator_achievement_core.py`, and the integrated/NG/Legacy modules. `audit_capture.py` invokes these existing helpers with isolated temporary copies and adds the narrowly scoped opening/career/context/expiry/motion captures. Its modes are `opening`, `career`, `achievements`, `ng`, `legacy`, `motion`, `generation`, `achievement_context`, `legacy_edges`, `ng_loss`, `result_notices`, and `setup_extras`.

The one audit-driver mismatch encountered was attempting ordinary-only `--ui-layout-extremes` through the integrated planner; the audit used its matching integrated `--ship-quote-clean` fixture instead. This was a fixture-interface correction, not a product failure. All final logs cited above pass. `make_sheets.py` composes the unchanged native screenshots and exact nearest-neighbor 2× evidence.
