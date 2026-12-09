# Achievement prototype (#159, #79)

Host-only experiment. No changes to v1 gameplay, save bytes, SRAM ownership,
career IDs, ROM menus or NG+ unlock rules. The 64 proposed IDs in
tests/achievement_catalog.def are stable within this experiment, not a
released compatibility contract. All 62 nonretired IDs have prototype criteria; two scenario IDs are retired
and cannot be awarded. Titles fit 20 columns. Hidden titles
and descriptions are revealed only after earning the achievement.

Three 16-byte masks distinguish lifetime unlocks, accomplishments by this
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

After the v1 acceptance gate: settle released IDs, design CRC-atomic
persistence, add production event hooks, browser/toasts,
tutorial and challenge completion, then optional achievement-driven legacy
stories. The owner confirmed there are no existing player saves: pre-release
format migration is not required. Retain the native import rehearsal as a
regression fixture, not a release gate; protect released saves after release.
Preserve the four player banks and both save copies. #168 historically
measured 2958 cartridge bytes per record and 1137 bytes of headroom per
copy; current native host fixtures measure 2971 bytes before the trailer.
These are different ABIs, not a cartridge layout promise.

## Private CRC persistence experiment

A second host executable uses an explicitly non-cartridge format marker
0xA617 and appends 276 bytes to each CRC-covered record: 116 bytes of
explicit little-endian achievement state (three 16-byte masks, signed
64-bit port margin, two purchased-model masks, pirate count, pending
wormhole flag, 16-byte acknowledged mask and 27-byte assignment snapshot and 3-byte mode metadata, one discovery mask, four highest-difficulty bytes, incomplete-history marker
and controlled-cargo proof byte), plus 160 bytes for five pairs of story/new-story masks.
The archive uses the existing corresponding captain names and rotates
with the existing five-entry legacy history. There is no new captain ID.
The real schema-17 cartridge and default host codec retain their existing
layout; the private test format is deliberately not a v1 migration.

The experiment serializes achievements with the same record CRC and
commit magic as the game, rankings and progress. An invalid proposed
achievement state cannot publish a new record. The decoder rejects
pending/unknown flags and inconsistent mask subsets; read state only
after successful game recovery. Test both CRC copies, cancelled commits,
corruption in the achievement bytes, replay of final results, profile
isolation, signed margin, bounded history rotation and repeated feats.
One thousand full careers must produce identical in-memory versus
persisted achievement telemetry, plus 100 careers with repeated
checkpoints and simulated interrupted writes. These runs use the same
rules and seed pairs, not extra independent samples. The proposed
276-byte addition fits the measured 1,137-byte per-copy headroom, but
actual SDCC encoding, migration and UI remain future work.

New criteria: Fleet Collector (all ten actual ship purchases across the
profile), Through the Gate (completed wormhole, not rescued/arrested/lost),
First Bounty, Ace (25 ordinary pirate victories, not aggregate kills),
and Small Ship Big Dream (moon win without ever buying beyond Flea/Gnat).
Living Legend unlocks at the fifth committed moon victory using the existing
progress count and the 25-point budget rule. The private writer stages the
profile-only award with the same CRC/commit marker as the fifth result,
never on a purchase or re-observation. Retirement, repeat result saves,
rollback to four wins and other profiles cannot earn it. The ordinary
observer derives it from the committed count too. Native import backfills
it as acknowledged when the prior count proves five wins. No extra bytes
or named-career story fact.
The achievement catalog is still provisional; do not treat these
thresholds or the private layout as final production commitments.

## Flight School and Starport Legend

Flight School is a profile-only award from the actual transition into DRILL
COMPLETE, not opening help, skipping out or replaying a finished drill. A
native input fixture includes the real practice controller with no-op video
and simulated button/time inputs. Tests cover cancellation, trade, flight,
service, equipment, auto-combat and retreat, simulated save and replay. The
future cartridge adapter must commit the selected profile even before a real
career exists. This is not yet a live ROM hook.

Starport Legend automatically unlocks when all 61 other active achievements
are present in one profile, excluding the two retired IDs and itself. Both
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
not compatible, and native v17 import initializes proof to zero without
backfilling speculative history. No production hooks or cartridge changes.

## Moonshot (speed-victory calibration)

Provisional **200 days inclusive**, any original difficulty or supported
scenario (not obsolete diagnostic variants). This is a completed moon
victory, not buying the moon, retirement, or defeat. Existing recorded days
prove the milestone; no extra timer, save bytes, economy or RNG changes.
The offline native importer backfills only proven archived/current moon
results with qualifying days, already acknowledged, without fabricating
first-time facts. The normal atomic result commit and rollback carry the
award and named story together.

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
and progress on tracked goals. Pending catalog IDs are not shown.
It never writes the save. Safe-port notification batches distinguish
unseen lifetime unlocks from repeated feats, and their acknowledgment
mask is CRC-covered. The caller must acknowledge only after displaying
the batch; rollback may naturally replay an uncommitted notification.
No notices interrupt an unresolved encounter.

The isolated legacy experience offers one story/assignment per career.
Require a prior committed moon victory, a fresh named captain in port,
and a verified named archive entry different from the new captain.
Prefer newly earned story facts over repeated facts, then newer entries,
and choose a non-wormhole nearby round-trip target using current galaxy
geometry, not the old world's coordinates. The newspaper must actually
be purchased and read at the offer port. Accept, travel to the target
for a report, return to the origin, and claim a provisional 600-credit
payment once; all steps check living port state and real location.
The offer copies the source full name, achievement and ending into the
current state, so archive changes cannot rewrite its story. No inherited
stats/gear, automatic payments or extra captain identifier. This is a
small narrative survey/delivery prototype, not a live NG+ quest chain.
The test uses genuine engine travel commands; prior victory/accomplishment
history is a labeled fixture. Default playthroughs never invoke the
assignment; original rules/telemetry remain unchanged.

## Challenge mastery

The combined host target `build/test_playthrough-challenge-achievements`
uses real selected modifier mechanics from the difficulty lab and stores
the selected mode, modifier mask and base difficulty with achievement
state. A completed modified moon victory awards only its actual modifier
flags plus the appropriate Hard+/Impossible+ achievement; no classic
difficulty clear. Completing the three core scenarios unlocks profile-wide
All-Rounder, not a single captain's accomplishment; the bonus network is separate. Legacy diagnostic
profiles do not award modifier or classic mastery. Final tuning and live
NG+ access/migration still require the accepted v1 baseline and human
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
abandoned. No repeats until exhausted; after all three, the offer function
returns none and the player may pick an unlocked scenario at any original
difficulty. The optional Wormhole Network is unlocked by Time and Space (successful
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
rather than rerolling. No released save migration is implemented yet.

## Offline native schema-17 migration rehearsal

The separate host-only importer accepts exactly four 8 KiB banks of the
same native ABI's schema-17 records. It reads the source without modifying
it, validates original CRC and current semantic game/legacy bounds, and
rewraps the existing complete game/ranking/progress/history prefix with
an explicit achievement trailer. Both valid snapshots keep their original
sequence numbers; a single surviving record is duplicated. Unreadable
nonempty banks abort the entire import, leaving the output untouched.
Stage all five story masks separately from the checked native record: each
legacy-entry read revalidates its CRC, so writing converted masks into the
record before the last read would reject otherwise valid multi-entry history.
Preserve the two end-of-bank metadata bytes and erased/empty banks. No
ordinary ending save is executed during import, so completed-career and
moon counts cannot increment merely because a result is imported.

Backfill only the archived proven quest bits and unambiguous moon wins,
plus current captain's proven quest facts. Do not infer action counters,
first-time story flags, prior purchases, full trade profit or hidden feats
from incomplete history. Imported flags are already acknowledged. An
explicit one-byte incomplete-history marker blocks full-career net-profit
and small-ship victory awards until the next genuinely new career. The
private trailer is now 276 bytes (version 0xA617); earlier lab files are
not release saves. Actual cartridge schema-17 has a different raw ABI
and is deliberately rejected, as are unknown versions. A real in-place
power-loss-safe cartridge migration still needs the accepted final v1
layout, SDCC-specific validation and hardware tests. This is an offline
rehearsal, not a released converter or authorization to overwrite SRAM.
