# Achievement prototype (#159, #79)

Host-only experiment. No changes to v1 gameplay, save bytes, SRAM ownership,
career IDs, ROM menus or NG+ unlock rules. The 64 IDs in src/achievement_catalog.def are all meaningful player goals.
There are no disabled, retired, or experimental achievements. The two obsolete modifier badges are replaced with Peaceful Prosperity (a moon victory without destroying a ship) and The Purist (unmodified Impossible with a 20-point starting allocation).
No released save exists, so there is no compatibility obligation. Titles fit 20 columns. Hidden titles
and descriptions are revealed only after earning the achievement.

Three 8-byte masks distinguish lifetime unlocks, accomplishments by this
captain, and first-ever unlocks in this career. A repeat feat can matter in
news even when the achievement is already unlocked. An in-memory signed
counter tracks net port-sale margin (including zero-cost acquired cargo).
Named story snapshots contain only story-worthy facts from that specific
victorious/lost captain, plus a subset of newly earned facts. Retirements
are not legacy archive entries. No additional captain ID. A separate opt-in native experience prototype can generate news and a follow-up assignment from these snapshots. Mastery aggregates into the profile and
never pretends that one captain cleared five difficulties.

Use confirmed living arrival for visited/wealth milestones and proven quest
states, or accepted delivery events where terminal flags are ambiguous.
Use actual successful commands for trade, repayment, equipment, newspaper,
and encounter outcomes. A purchased moon is not a completed victory. Only
an unmodified career can award base-difficulty clears. Actual modifier
victories are tested in the separate host lab. Tutorial completion is tested
with the actual flight-practice controller in a native fixture.
Wormhole completion waits for surviving arrival; pirate bounty and pirate kills use the accepted ordinary pirate victory outcome and pre-kill eligibility. Fleet mastery uses actual purchased models, not the starting Gnat.

Build: make -j4 build/test_achievement_lab build/test_playthrough-achievements
Run: build/test_playthrough-achievements --competitive --seed 96000 --seeds 50 --max-voyages 600 --max-days 1000 --max-commands 60000 --save-every 0 --corrupt-every 0 > observed.jsonl
Report: python3 scripts/summarize_achievements.py observed.jsonl

CI compares 1000 fresh careers (50 seeds, four roles, five difficulties)
against the uninstrumented runner; excluding new achievement fields, all
telemetry must match. GCC and Clang use the same seeds, not 2000 independent
careers. Unit fixtures test thresholds and ending gates; synthetic fixtures
are never used as frequency samples. Profiles are in memory, four isolated
roles. The separate private persistence runner below compares the same
observations across CRC checkpoints. No new gameplay RNG calls or rules.

The owner requested the complete achievement experience directly, without
waiting for v1 acceptance or maintaining pre-release compatibility.
Use the final catalog, atomic persistence, actual controller UI, gameplay
event hooks, challenge completion and named legacy integration on this PR.
No existing saves need migration; remove the offline importer and its
extra history-incomplete state. Protect released saves after release.
Preserve the four player banks and both save copies. #168 historically
measured 2958 cartridge bytes per record and 1137 bytes of headroom per
copy; current native host fixtures measure 2971 bytes before the trailer.
These are different ABIs, not a cartridge layout promise.

## Private CRC persistence experiment

A second host executable uses an explicitly non-cartridge format marker
0xA817 and appends 165 bytes to each CRC-covered record: 85 bytes of
explicit little-endian achievement state (three 8-byte masks, signed
64-bit port margin, two purchased-model masks, pirate count, pending
wormhole flag, 8-byte acknowledged mask and 27-byte assignment snapshot and 3-byte mode metadata, one discovery mask, four highest-difficulty bytes, controlled-cargo proof byte, immutable starting budget and sticky opponent-destroyed proof), plus 80 bytes for five pairs of story/new-story masks.
The archive uses the existing corresponding captain names and rotates
with the existing five-entry legacy history. There is no new captain ID.
The real schema-17 cartridge and default host codec retain their existing
layout; the current achievement format is separate until integrated.

The experiment serializes achievements with the same record CRC and
commit magic as the game, rankings and progress. An invalid proposed
achievement state cannot publish a new record. The decoder rejects
invalid aggregate flags and inconsistent mask subsets; read state only
after successful game recovery. Test both CRC copies, cancelled commits,
corruption in the achievement bytes, replay of final results, profile
isolation, signed margin, bounded history rotation and repeated feats.
One thousand full careers must produce identical in-memory versus
persisted achievement telemetry, plus 100 careers with repeated
checkpoints and simulated interrupted writes. These runs use the same
rules and seed pairs, not extra independent samples. The proposed
165-byte addition fits the measured 1,137-byte per-copy headroom, but
actual SDCC encoding and UI integration still require validation.

New criteria: Fleet Collector (all ten actual ship purchases across the
profile), Through the Gate (completed wormhole, not rescued/arrested/lost),
First Bounty, Ace (25 ordinary pirate victories, not aggregate kills),
and Small Ship Big Dream (moon win without ever buying beyond Flea/Gnat).
Living Legend unlocks at the fifth committed moon victory using the existing
progress count and the 25-point budget rule. The private writer stages the
profile-only award with the same CRC/commit marker as the fifth result,
never on a purchase or re-observation. Retirement, repeat result saves,
rollback to four wins and other profiles cannot earn it. The ordinary
observer derives it from the committed count too. No extra bytes
or named-career story fact.
This is the complete intended catalog; balance thresholds remain subject to
measured attainability and playtesting, not compatibility constraints.

## Flight School and Starport Legend

Flight School is a profile-only award from the actual transition into DRILL
COMPLETE, not opening help, skipping out or replaying a finished drill. A
native input fixture includes the real practice controller with no-op video
and simulated button/time inputs. Tests cover cancellation, trade, flight,
service, equipment, auto-combat and retreat, simulated save and replay. The
future cartridge adapter must commit the selected profile even before a real
career exists. This is not yet a live ROM hook.

Starport Legend automatically unlocks when all 63 other achievements
are present in one profile, excluding only itself. Both
career and profile-wide award paths update this aggregate. Browser progress
shows the earned prerequisite count. Neither new achievement is a named
career fact. Tests leave each possible prerequisite missing in turn and
check repeat awards, decoding and profile isolation. These synthetic complete
profiles test the aggregate, not the rarity or balance of individual goals.
No new save bytes or gameplay rewards.

## Silent Cargo (transport evidence)

Blasters and Crystals are controlled cargo during orbital police inspections
even where port trade is legal. The provisional criterion is a positive
realized port-sale margin on a stack demonstrably aboard when departing
a different living port. A surviving arrival must be complete before selling.
The two proof bits track unchanged quantity and cost basis from the accepted
warp or singularity jump, clearing on mixing, loss, seizure, arrest, rescue
or destruction; accepted partial port sales preserve proof for the remainder.
This is cargo margin, not total voyage profit after fees or bribes. No award
for merely buying, same-port resale, or an in-flight trade. A later proven
journey can qualify previously acquired cargo, including zero-basis salvage.
The private CRC trailer gains one byte; old experimental saves are intentionally
not compatible; no old-format migration or speculative backfill is needed. No production hooks or cartridge changes.

## Victory-style fairness calibration

Keep exactly 64 achievements. Peaceful Prosperity and The Purist replace the simpler crew/trust milestones, since the victory styles reward meaningful alternative play. Capture the starting skill allocation once at successful career creation, independently of later training; Purist requires unmodified Impossible and exactly 20 starting points. Peaceful Prosperity uses committed encounter evidence, including rare ships and mutual destruction (even if the player survives via an escape pod); relying on the original kill counter alone would be insufficient. Both require a legitimate moon victory.

Matched seeds 122000–122079, mask-19 merchant policy, actual engine commands:

| Build | Wins / 80 | Peaceful | Purist |
| --- | ---: | ---: | ---: |
| Beginner 20 | 79 | 9 | 0 |
| Impossible 20 (engineer) | 47 | 47 | 47 |
| Impossible 20 (trader) | 48 | 48 | 48 |
| Impossible 25 (engineer) | 52 | 52 | 0 |

All 320 replayed careers retained identical gameplay results and other 62 achievement flags. Unfinished careers are not deaths, and matched-seed bot results are not human completion-rate estimates. A new CI job repeats the victory-style test with explicit award predicates. Native tests cover lottery availability and claim semantics for 64 seeds at each of the five difficulties (128 guaranteed eligible starts and 192 ineligible starts), immutable start evidence, mutual destruction/rescue, retirement/defeat, and CRC rollback.

Lucky Day is a scripted starting-port reward below Normal, not a random lottery roll. Keep original rarity rules: generic merchant runs demonstrate frequent bottle encounters, but cannot establish attainable rare-captain training because of skill, gear and record requirements. Target those eligible playstyles explicitly.

A 32-career ordinary Beginner explorer sample reached a maximum of 86/120 worlds (median 68.5); this is not an all-world exploration policy and does not prove the goal impossible. Require targeted legitimate full-map completion evidence before release. The real cartridge chart should clearly distinguish visited worlds, show remaining count, and support finding reachable unvisited destinations without exposing hidden quest or price information.

## Moonshot (speed-victory calibration)

Provisional **200 days inclusive**, any original difficulty or supported
scenario (not obsolete diagnostic variants). This is a completed moon
victory, not buying the moon, retirement, or defeat. Existing recorded days
prove the milestone; no extra timer, save bytes, economy or RNG changes.
The atomic result commit and rollback carry the award and named story together.

Measured on the corrected engine at `56fe30d`, before enabling the award.
Use the provisional risk-reserve/news/finance merchant (`--focus-growth 19`),
`--competitive --diagnose-stalls --policy merchant --seeds 200 --max-voyages 1000
--max-days 1500 --max-commands 100000 --save-every 0 --corrupt-every 0`.
Calibration block 120000 used Beginner/Normal/Hard (20 points, skills
10,1,5,4) and classic Impossible (25 points, 10,1,5,9). Victories and
qualifying quick wins: 192/37, 147/0, 84/0, 126/9 respectively, each
out of 200 careers. Choose 200 days for an optional attainable but distinct
speed objective. The separate 121000 block adds Easy; each row uses the same
200 seeds within that block (not five independent seed populations).

| Original difficulty | Starting points | Victories | Within 200 days | Unfinished |
| --- | ---: | ---: | ---: | ---: |
| Beginner | 20 | 195 | 41 | 5 |
| Easy | 20 | 184 | 10 | 16 |
| Normal | 20 | 138 | 0 | 62 |
| Hard | 20 | 86 | 0 | 114 |
| Impossible | 25 | 125 | 20 | 75 |

The existing achievement workflow reruns the fixed holdout, requiring
actual per-career award bits to agree with ending and days. Do not tune the
threshold repeatedly on this holdout. Stalls and budget stops are unfinished
runs, not deaths; the policy's rates are not human completion probabilities.
The owner can revise the provisional threshold after human playtesting.

## Browser, notifications and first returning-captain quest

The native read-only browser accepts a private lab save (one bank or the
full four-bank dump): `make build/achievement-browser`, then
`build/achievement-browser SAVE [1..4]`. The view model uses 20-column
rows, categories, unlocked/implemented totals, hidden requirements,
and progress on tracked goals. Every catalog entry is shown exactly once. Victories, challenges and hidden discoveries
have distinct categories; unearned secrets show only ??? with no numeric hints.
It never writes the save. Safe-port notification batches distinguish
unseen lifetime unlocks from repeated feats, and their acknowledgment
mask is CRC-covered. The caller must acknowledge only after displaying
the batch; rollback may naturally replay an uncommitted notification.
No notices interrupt an unresolved encounter.

After a committed moon victory, the selected player's CRC-checked archive
can supply one assignment per career. It needs a different named captain.
New facts take priority, then recent entries. The dispatch copies the name,
ending and achievement at creation. It selects the nearest reachable
non-wormhole route without consuming gameplay RNG.

Buy the newspaper at the starting port and press Select. B leaves the job
unaccepted and the clock stopped. Left in the Quest Log reopens the story.
Classic keeps its untimed survey and earns badges without a cash reward.

In a bonus-point or scenario career, a Merchant or Emergency Delivery
achievement prompts a sealed manifest job. The document occupies no cargo
space. Travel to the named port and confirm the handoff in the dispatch.
For a survey, landing automatically prepares the report. The offer checks
fuel, conflicting destinations and active invasion, reactor or experiment
deadlines. Both jobs require filing at the starting port within three jumps.
Successful departures count once, including singularities. Contacts and
rejected travel attempts consume no extra jumps. Arriving home on the third
jump still allows filing. Leaving again forfeits the payment.

The existing 600-credit reward is capped by available credit headroom.
No skill points are awarded. The result appears in the newspaper and at
career end. The review format 0xAA1B packs jumps into bits 1 and 2 of the
read flag byte. Payment and status share the career's redundant CRC record.
The ordinary game keeps its own version 19 format.

The selected-player host test compares 20 matched round trips, exercises
a torn claim and checks expiry. The GBDK core fixture supplies Classic and
assisted starts for the controller test. The latter flies both legs, reloads
with the receipt, verifies a single payment and checks the lifetime page
and retirement result.

## Challenge mastery

The combined host target `build/test_playthrough-challenge-achievements`
uses real selected modifier mechanics from the difficulty lab and stores
the selected mode, modifier mask and base difficulty with achievement
state. A completed modified moon victory awards only its actual modifier
flags plus the appropriate Hard+/Impossible+ achievement; no classic
difficulty clear. Completing the three core scenarios unlocks profile-wide
All-Rounder, not a single captain's accomplishment; the bonus network is separate. Legacy diagnostic
profiles do not award modifier or classic mastery. Final tuning and live
NG+ access and balance still require cartridge integration and human
playtesting. No automatic rewards for achievements.

## Revised scenario progression (supersedes the six-knob product proposal)

Use `st_ach_prepare_career` to stage new career setup without changing the
old profile. Commit its returned snapshot in the same CRC transaction as
the actual newly created game; discarding the candidate cancels discovery.
With no completed moon victories, all ordinary difficulties except Impossible
are selectable in the proposed **post-v1** menu. One completed moon victory
unlocks Hard+, original Impossible, and a 21-point maximum budget. Two moon
victories unlock the ultimate preset at a 22-point maximum; voluntary lower
allocations remain legal. Max budget is 25, and defeat/retirement does not add
points. The original v1 cartridge continues to expose all five difficulties.

Hard+ previews one undiscovered core scenario selected independently of game
RNG. A committed start discovers it even if the career later loses or is
abandoned. No repeats until exhausted; after all three, Hard+ draws from
all three core scenarios again. A player who loses every initial discovery
can still earn Roll the Dice. Custom mode also remains available. The optional Wormhole Network is unlocked by Time and Space (successful
singularity experiment), once NG+ is available. Ordinary wormhole traversal
remains an introductory achievement and does not unlock the scenario. It is not in the Hard+ random pool.
Four per-scenario highest clear fields distinguish discovery from victory;
0 means never won and 1..5 means the highest original difficulty plus one.
All-Rounder requires the three core clears, not the bonus or combinations.
Impossible+ is its own victory badge and does not implicitly award scenario
or classic difficulty clears. Earlier diagnostic flags are not awards.

The strict staging API and private CRC tests demonstrate the access rules;
calibration runners deliberately bypass gates and draw random Hard+ scenarios
independently for matched-seed experiments. They do not simulate the unlock
progression or a live cartridge menu. The production adapter must read the
actual committed moon count, verify the staged game allocation and scenario,
and commit both together. Resume must restore rules from the saved metadata
rather than rerolling. No pre-release save migration is needed.

## Cartridge-facing achievement UI implementation

The shared production-facing controller and row renderer live in src/achievement_ui.c and src/achievement_ui.h. The terminal browser now uses these exact functions instead of a second navigation implementation. The compact view copies the selected profile's earned/acknowledged flags and relevant progress only; it never requires copying STGame or reading SRAM from a drawing routine. The seven categories provide full 20-column titles and word-wrapped descriptions, All/Unfinished/Earned/New filters, and career eligibility for Peaceful Prosperity, The Purist, Moonshot and Small Ship Big Dream. B returns through the detail/list/overview hierarchy, and an overview exit is returned to the caller.

Timed notices capture at most two named awards at a time. They require 180 safe displayed VBlanks before acknowledgment; aborting or changing profiles leaves the awards unseen. Later awards are not implicitly acknowledged with the displayed pair. The existing CRC-backed acknowledgement bits are reused; no additional saved bytes. The GBC renderer has a gold-accented text banner and uses the original achievement chime on the effects channel. The caller must provide a safe text-only region and restore its prior screen on cancellation or expiry.

The actual native renderer has a dedicated disposable GBDK fixture, build/achievement-ui-review.gbc, with controller-driven emulator coverage and screenshots in the achievement workflow. It is **not** the shipping game or proof of live gameplay integration. Host GCC/Clang controller and experience tests passed; the real GBDK fixture still needs CI verification. Actual menu entries, selected-profile SRAM loading and committed gameplay awards, tutorial/NG+ wiring, safe overlay restoration within live port scenes, and final trophy art remain part of this PR's integrated acceptance gate.

## Banked achievement core and SRAM codec integration foundation

The reusable achievement state and rules now reside in src/achievement_state.c (bank 66) rather than a test translation unit. The ordinary gameplay runner captures a bounded STAchAction before the real command and commits it only when the command succeeds. It retains two controlled-goods stacks, the selected sale stack, credits and a handful of event predicates, not the full galaxy/ship state. The host tests enforce a maximum 36-byte snapshot. The original whole-game copy in the host replay runner is still used by the independent game-equivalence assertions, not by the achievement observer. Rejected actions leave achievement state untouched. Visit counting reads the existing bitmap without a banked call per world.

The net sale margin is now a signed two-word accumulator, using unsigned 32-bit carry/borrow and saturation only at signed 64-bit limits. This retains the exact prior eight-byte wire representation and achievement thresholds without requiring 64-bit integer support on SM83. A 20,000-case native oracle tests mixed-sign arithmetic, boundary saturation and display progress. The save extension remains 165 bytes; archive read/write logic moves into bank 67, while the codec retains CRC selection, ordering and commit authority. No ordinary pre-release save layout or default gameplay build is changed by this step.

The disposable achievement-core-review.gbc fixture links the actual gameplay engine, banked achievement rules and CRC codec and exercises real accepted/rejected trade commands, separate tutorial award fixtures, four SRAM banks, two copies, torn commit fallback and recovery. The CI job must establish actual SDCC/GBDK build and emulator results. Local GCC/Clang native tests and replay comparisons are evidence for the logic, not the native fixture or full live-game integration. The title/career pages still need to be wired to the selected profile, with all actual accepted command paths (especially prepared/committed combat), save/restore and empty-profile tutorial persistence; these remain part of this PR's acceptance.

## Actual menu and profile integration review

`make ACHIEVEMENT_REVIEW=1 ROM=build/achievement-integrated-review.gbc` builds the ordinary game's controller loop with the selected-player achievement CRC codec and banked live adapter enabled. Title menu Down opens Records, and Select opens the selected profile's achievement browser; from Commander Career, Left opens the same browser with current-career values. B returns to the originating screen. Actual market purchases/sales are captured through the bounded command observer; a rejected action never awards. The normal autosave/resume path writes and restores the same state. This review build does not yet claim complete event coverage: no whole-career challenge eligibility is asserted until those commands are wired. The ordinary build remains unchanged by default.

Flight School has an independent profile-local one-byte completion journal in spare SRAM (bank offset 8189, outside both CRC copies and the global selector/settings bytes). A valid codeword is written only on the real drill's SAVE-to-DONE transition. The drill's game/credits/RNG/rankings are never saved. Replaying an already completed drill does not sound a new chime or rewrite the journal. Passive profile reads include the award even on an otherwise empty profile; later saves incorporate it in the 165-byte CRC trailer. Because training is independent of a career, rolling back a career does not revoke the verified tutorial. Any eventual explicit profile reset must clear the journal as well. The DONE screen displays the actual first award with the achievement chime. Ordinary timed toasts and acknowledgment still need live integration.

GCC and Clang tests exercise the real selected-player mapper adapter and live game wrapper, including empty-profile completion, initial career adoption, accepted versus rejected trade, unsaved/live versus durable/title views, cold resume, career replacement, stale-profile write rejection and the existing four-bank corruption recovery. The full actual-game GBDK build and new controller/emulator screenshot job are pending; this is not a native acceptance or shipping claim. The standalone native fixture's cross-bank commander name copy was fixed on the concurrent branch at 8bb6712 and is retained.

## Live NG+ starting allocation and ranking separation

The real commander setup now reads the selected player's committed moon count,
not the current captain's flags or an experimental process-wide budget. A
fresh profile has 20 points and Beginner through Hard; the first saved moon
victory opens original Impossible and one additional optional point. Each
further victory raises the cap by one, up to 25. Players can still allocate
exactly 20 points for a classic run and The Purist. The setup displays used
versus available points and rejects starts under 20, above the earned cap,
or at a locked level. The creation wrapper revalidates the actual sum and
selected profile before generating the galaxy, captures the immutable starting
budget, and uses the genuine constructor with its ordinary initial ship and
credits. A canceled replacement does not update progress or unlock anything.

Original 20-point unmodified results continue to use the existing rankings.
Extra-point and challenge results go to the selected profile's separate
top-three NG+ board (Records, Right). It displays the original score,
starting budget and difficulty or preset. The ranking trailer uses 96 bytes
per CRC record (192 per physical player bank) in addition to 165 bytes of
achievement data. The review format is 0xAA1B with a further 241 bytes for
personal bests. Ordinary schema 19 uses 21 bytes for personal bests.
The result is inserted only on first final publication, copied cheaply on
ordinary saves, and rolls back atomically with the career.

Native host regression tests exercise the actual selected-profile constructor,
first committed moon unlock, pre-commit denial, optional 20-point Purist,
21-point assisted wins, six victories saturating the cap, distinct ranking
order and no duplicate results, cold reload and family isolation. The native
controller test uses the existing codec-generated prior-victory fixture,
checks the locked and unlocked setup, creates a 21-point Impossible career,
retires it through the real career page and checks the separate board after
cold reboot. Further controller tests cover Hard+ and the two-win Impossible+ unlock.

In slot four, the test cartridge seeds four moon victories and a fifth
captain ready to settle at Utopia. The integrated game receives the claim
through the controller. The test boots each distinct partial save captured
at frame boundaries, plus the states before and after the transaction.
It reads the rankings, Living Legend detail and skill budget through the
menus. Retrying the claim must reproduce the entire uninterrupted save.
The test then spends all five bonus points, checks the separate 10-point
skill limit, reboots and retires the new captain. This tests emulator frame
boundaries only. Physical cartridge persistence remains unverified.

### Confirming optional NG+ points

The original 20 skill points are mandatory. A legal allocation of 20 through the selected profile's earned maximum can begin a career, but leaving any bonus points unused requires a separate A confirmation before the existing career-replacement prompt. B returns to edit without touching SRAM. The setup, title START and ending START paths share the same gate; a fully allocated setup needs no extra prompt. Show The Purist eligibility only for an exact 20-point unmodified Impossible start, not for a lower difficulty or any allocation above 20. A future scenario selector must also check mode=0 before displaying that hint. Unused bonus points remain available for subsequent careers. The controller emulator regression checks denial below 20, normal and Purist confirmation, held START, cancellation, title shortcut, and the fully allocated start/ranking path.
