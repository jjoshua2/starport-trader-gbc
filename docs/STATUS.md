# Starport Trader development status — December 26, 2026

**Current scope.** Playable pre-v1 port targeting ModRetro Chromatic. All three original endings and their cartridge reboots are exercised in emulator CI. The original implementation is complete in software; issue #1 is the historical implementation record. Physical hardware verification and public release remain in `RELEASE_CHECKLIST.md`; track specific new defects in separate issues.

## First flight, price comparisons and landing offers

The player cartridge now opens Flight School on an untrained empty slot.
Skipping or completing practice leads to the 20-point editor. Ordinary
resume stays one press. Up or Down on the title opens all four careers.
The existing profile token handles completed training. Skip is temporary
and the on-cartridge layout is unchanged.

Select connects Buy and Average Prices in both directions. Purchases
use local stock and prices. A reviews the displayed route and a second
A launches. On landing the market prioritises sellable cargo, proposes
full stacks and returns to Buy after the last sale. Start opens Sell All
with actual credits, losses and unquoted stacks shown before confirmation.
The same button on an eligible full gear slot opens a trade-in review.
Bank and Service shortcuts return to the blocked transaction or chart.

Quick Play is optional in Flight Options. Career extension byte 4 stores
the short repeat arrival and single-unit sale preferences. Both are
independently adjustable. Default repeat arrivals take 48 frames and
short ones take 12. Prior saves retain the longer arrival. The previous
port and last purchase are remembered for this session.

New eligible quests, deliveries, clues and rewards appear on landing.
B leaves them available in Port Report. Known objectives can suggest
the next hop along a short route. The chart uses current fuel on the
first leg and full range on later legs. Shops and blocked offers remain
in the report. The Bank and defeat screen explain pods. A landing card
offers a pod only at eligible ports with at least 20,000 spendable credits.
Quest offers and urgent arrivals take priority. B snoozes for ten
successful voyages. Select then A silences this career's alert. Both
use career extension byte 3, previously zero. Existing saves retain
the same marker, game size, slot layout and CRC. A reviews the price
and remaining cash before a separate A uses the Bank purchase routine.
After rescue the game checkpoints before showing the ship breaking up
and the capsule leaving the wreck. A/B skips it and reduced motion
keeps the direct return to port. The 2,000-credit purchase price,
automatic transfer on ship trades and one-use rescue remain unchanged.

PyBoy checks cover both first-flight paths, changing skills, cold resume,
cancelling a slot change, buying Water after comparing Japori, and flying
to an antidote offer with and without room. Pod checks cover the credit
threshold, vendor availability, held buttons, the tenth flight, mute,
purchase, rescue, skipping and reduced motion. A separate PyBoy transfer
test restored a full 32 KiB save from the previous PR #586 build and
matched all four careers byte for byte. The Orias–Pollux emulator trip
returns 128 credits ahead after refuelling twice. Separate runs exercised
individual stacks and bulk sale, Quick Play, a losing sale, retained
cargo, a gear swap and a held button through a Japori delivery.
Hardware checks are pending.

## Flight School and landing messages

At the second practice port, Right opens the Sell tab. Press A to choose
the quantity and A again to confirm. Selling the last unit of Water
advances the drill. A partial sale leaves the remaining cargo visible.

The training drone falls on round 50. A fires once. Select starts or
resumes auto attack. Hold Right for Fast and let go for Medium. Any
other new button press stops auto attack. A win or a retreat goes to
the simulated save lesson. The speed controls are optional. Real fights
still use the normal combat rules.

Landed encounter messages cover only the letters they need. After about
three seconds, or on the next button press, the port restores the scenery
and its colors from ROM. The button still performs its usual action.
The Market and Galaxy shortcut hint appears once at the start of a new
career and clears the same way.
In-flight results remain visible while the player decides what to do.

## Route and menu motion (#574, #577–579)

The light follows the selected route. A separate pulse beside T marks the
tracked name, even if you select another destination. Overlapping markers,
Exploration and crowded local skies can omit the route light. The log clock
only marks an already visible deadline. Delivery checks follow successful
hand-ins. The record flourish requires a freshly committed first or best score.

An idle pass begins after 104 quiet ticks and lasts 48 ticks, about 1.74 s
of rest and 0.8 s of movement on the first pass. Subsequent passes are
256 ticks apart. Paid print, completion and score effects run once per
presentation. All cues are silent and optional. Reduced Motion retains
the complete text and static art. The title trail and Frontier relay follow
their scenes' own timing.

## Bank forecasts (#573)

The amount editor keeps the current account above the controls and the
projected credits and debt below them. Select toggles maximum and zero.
Zero shows NO CHANGE. Interest is a travel cost. A small idle glint
alternates between the two bullion stacks unless Reduced Motion is set.
Quick +/-500 actions and the actual bank transactions are unchanged.

## Cargo, travel and dock forecasts (#569–571)

The quantity panel shows the hold before and after the edit, including
orbital transfers. The sale line retains the actual basis and capped
profit or loss. A 20-frame light accompanies a successful market sale.
The navigator shows fuel remaining after a valid burn. The dock uses the
actual fuel-first quote, so a partial repair leaves an empty stretch.

Pale fill stays aboard, solid mint is added and striped amber leaves.
Only the changed pixels pulse once over 32 frames. The numbers and
geometry are immediate, including with Reduced Motion. Cursor edits can
replace an unfinished pulse. No timing or save fields enter game state.

## Animation timing, point allocation and idle portraits (#572, #576)

At the native display rate (about 60 frames per second), removing or
spending a point shows a striped amber or solid green half-cell and an
arrow beside the unspent count for 20 frames. Totals update on the edit.
The next edit replaces the cue. Held input and skill limits still apply.

After the purchase or hiring comparison settles, the showroom rail
lights take 32 frames to travel and a lamp glows on the selected hull.
Idle crew blink for eight frames or show a 32-frame uniform light.
Details, dismissal confirmation and ship purchase confirmation stay
clear of these effects. Reduced Motion omits the overlays.

Couriers now take 88 frames (two pixels per frame). At a port, courier
flights and local activity alternate in 240-frame cycles. The express
takes 88 frames while local freight and birds have 128 frames. This
leaves a quiet interval before the next pass.

The native checks in `emulator_idle_timing.py` and
`emulator_frontier_port.py` measure visible regions, duration, rest,
input and save isolation. Hardware viewing is still pending.

## Life at the spaceport (#575)

After the first courier passes, the quiet interval between flights shows a
different detail at each port. Look for gulls, a grain trailer, pennants,
steam, a cargo lift, reflected light, an express train and orbital pods in
order of technology level. Movement stops on input. Reduced Motion skips
both passes, and hull damage at half strength or below keeps the existing
fire indicators in sole control.

The port emulator suite checks the displayed pixels against the sign
locations, notice row, HUD and berth, then changes selection during the
next pass. Use `scripts/emulator_frontier_port.py ROM PLANNER OUTPUT
--activity-only` to run those checks with the integrated quest planner
or the Classic reference planner.

## Crew dismissal (#568)

Select an occupied berth to see individual skills. Press A to compare
effective ship ratings and the payroll per warp if that person leaves.
Amber hatching shows only the points the remaining crew cannot cover.
The hatching pulses twice and stays still with Reduced Motion. An unchanged
ship shows “No skill loss”. B restores the individual view.

Host tests compare both slots against actual dismissals. Emulator checks
cover free service, overlapping ratings, equipment, difficulty, retained
contracts, cancellation, the saved dismissal and a cold restart. Physical
Chromatic viewing remains open.

## Ship and equipment comparisons (#565, #566)

Browsing a hull compares usable cargo, fuel capacity and maximum hull
against the current ship. Select shows laser, shield, gadget and spare
crew slots, local tech and fuel price. On rare transfers C and F track
the selected cargo and fuel capacities unless the tribble warning needs
that space. Gear quotes show the corresponding installed total or ship
skill, with remaining credits on ordinary gadget offers. Blocked offers
keep their reason. Sale and purchase still require separate confirmations.

Short blue segments stay put. Taller solid green additions and hatched
amber losses pulse twice, then settle. Reduced Motion shows the final
picture immediately. Native emulator captures showed the Beetle changes
from a Gnat by frame 7 and gadget changes by frame 3. The double-speed
showroom passed 4/4 and 6/6 frame inputs across all ten hulls and both
panels with motion on and off. Manage entry and return each took six
frames in the seven-press upgrade. Host tests compare projected gear, cargo,
fuel and skills with real transactions. Physical viewing remains open.

## Hiring at a glance (#563)

Personnel pairs the selected portrait with the roster and a credit icon.
An available hire shows added pay per warp and the new total. Each short
blue pip is one current ship skill point. Only the taller green additions
pulse twice, then stay lit. Reduced Motion starts with the settled bars.
Unchanged values use an equals sign. A recruit with no gain remains hireable.
The preview uses the same effective skills and wages as the actual hire.

The double-speed emulator checked eight cases including capped bonuses,
an occupied ship, free service and no gain. Candidate redraw took four
frames. Pixel comparisons cover the glow, settled image and Reduced Motion.
Chromatic viewing and input checks are outstanding.

## Save warning restoration (#562)

On the integrated ROM a failed save over Personnel could restore a wrong
palette in the first cell of row 17. Snapshot both footer rows together
during VBlank for each VRAM plane. The injected-failure test cancels twice
with an extra idle interval, compares both planes and pixels, retries and
checks all four slots and cold recovery.

## Menu feedback (#561)

Records and fixed prompts suppress feedback for unused controls. Opening
Achievements now plays Confirm. The controller still handles the original key.

## Cartridge presentation (#557–559)

Reviewed representative 160×144 captures for the 51 controller pages. The
chooser, four charters and Frontier record now have eight distinct wide
illustrations. A passing courier stays inside the art. The terminal keeps its
short strip so the map, cargo and controls remain visible. Its beacon pauses
on quantities and confirmations. Reduced Motion suppresses both effects.

The integrated Frontier test checks idle frames, unchanged SRAM and input
sounds on a copy of a real arrival. The full quest build omits 13 unused
compact offers and duplicate dialogue, retaining the two fallback cards and
all wide stories. Comparison builds can still render the compact offers.
This is representative coverage. Physical display and audio checks remain
on the release checklist.

## Console punctuation (#553)

The thin console, Dry Dock and Quest Log share the corrected punctuation.
Periods sit on row 6, commas descend to row 7 and percentages and brackets
match the height of digits. The generator checks packed glyphs and rejects
an eighth source row that would be clipped by the blank top margin.
Letters, digits, medium headings, tile IDs and text layout are unchanged.

## Frontier result controls and inventory (#550–551)

Settled Frontier results show Start for the New Game+ chooser and the shared
A Rankings / B Title footer. Emulator checks cover live and reloaded results,
returning from the chooser and preserving all four save banks. The coverage
inventory now includes the career chooser, charter browser and six-tab
terminal. The host tests check all 43 ordinary and 51 integrated page IDs.

## Frontier mission requirements (#555)

The Mission tab checks the highlighted action before it offers A Accept.
It names missing equipment, free cargo space, the visit to Vale and pact
requirements. Players can browse other options or return to the map.
The charter objectives, purchases and rewards retain their original rules.

## Controller audit (#538–548)

The dock shows its Market and Galaxy shortcuts on day zero. Captain
Settings identifies Select for combat options. New Game+ keeps the
difficulty and charter visible at replacement. Frontier now labels
adjacent tabs and available actions, checks hazardous travel and
withdrawal, protects sealed cargo and supports quantity trades.
The controller regression exercises both cancellation and deliberate
failures on copies of real checkpoints. Hardware review remains open.

## Frontier (#496, #498–507)

[The Broken Relay](FRONTIER.md) adds an optional four-charter campaign
to the same cartridge as Classic. Start in Classic with 20 points.
A Utopia victory opens a choice of Classic or New Game+ in that slot.
New Game+ highlights the Frontier toggle and suggests the first unfinished
charter, starting with Pathfinder. Bonus points remain optional. Classic
replays use 20 points and skip expansion setup. The signal can wait while
the captain trades. Once traced, A opens the galaxy map on its target.
All modes share schema 0xAA1C. Schema 19 remains a regression fixture only.

Measured against integrated main at `9ac347f9` with the production clock.
ROM figures sum the link map's `_CODE*` and `_HOME` sections. Both images
are 4 MiB MBC5 cartridges with 32 KiB SRAM.

| Measurement | Before | Frontier |
| --- | ---: | ---: |
| Linked code and ROM data | 902,058 B | 942,830 B |
| Static WRAM (`_DATA`) | 4,618 B | 4,738 B |
| Heap start | 0xD2D4 | 0xD34C |
| One CRC record | 3,471 B | 3,584 B |
| Remaining per 8 KiB bank after two copies and three reserved bytes | 1,247 B | 1,021 B |

Banks 96–99 hold rules, controller, presentation and native art. All
four independent player banks retain two records. The permanent charter
record is part of the protected save tail and follows the player across
career replacement. No additional career-extension bytes are allocated.

The host tests cover charter evidence, loss, distinct progression,
equipment transfers, actual moon credit, score exclusion and isolated
profile replacement. The controller test played all four charters on
both clock policies from an earned-moon fixture. It checked a mid-duel
restart, passenger reload, both job types, closing Ember, returning
home, resuming the same sector, three terminal results and mastery.

| PyBoy input to last visible map or attribute change | Production double speed | Loading-only double speed |
| --- | ---: | ---: |
| Mission to sector chart, 26 samples | 6–7 frames | 10–12 frames |
| Flight including checkpoint, 26 samples | 12–13 frames | 21–25 frames |

These are frame counts for the scripted routes. They do not measure
physical input latency or peak stack depth. Cartridge play, pacing and
balance still need hands-on evaluation.

## Candidate verification (#456; historical tracker #1)

The default game build and the one distributed ROM cover all three modes.
The acceptance record binds the tested cartridge, GPL source, native
screens and bank report to the same revision. The Classic comparison
atlas and benchmark images are regression evidence only.

## Interface audit follow-ups (#524–534)

The remaining audit findings now use the same native font, action and message
contracts as the newer screens. The pre-Frontier layouts are recorded in `SCREEN_COVERAGE.md`.

- **Offers and Moon (#524, #534):** the displayed Accept state shares the real
  transaction's spendable-credit, cargo-bay and equipment-slot requirements.
  This covers the eight additional blocked offers while retaining the earlier
  Jarek, Wild, medicine and Morgan checks. The Moon sale joins the shared
  authored scene catalog, with full landscape, medium title, complete price
  disclosure and reserved warning/control rows. Original prices, rewards,
  eligibility, static Moon behavior and ending commits remain unchanged.
- **Finance and Market (#525, #526, #529):** loan and repayment refusals retain
  the attempted action and identify its actual boundary. Coverage shows the
  cash available after reserved fees and the amount withheld. Buy/Sell tabs
  now share the circular A Quantity / B Back footer; blocked reasons retain
  their own row and cursor updates preserve resident artwork and cap tiles.
- **Empty objectives (#530):** the Quest Log has a native search emblem and
  useful news/exploration guidance. Move, Track and Clear hints depend on
  available actions; a dead empty picker no longer opens. Disclosed targets,
  individual quest identity and the integrated Legacy route remain available.
- **Career screens (#527, #528, #531–533):** an empty custom name explains
  NAME REQUIRED. Profile-only achievement details direct the player to Career
  instead of asserting that a resumable save is inactive. Integrated setup
  and unused-points review share a commissioning deck, canonical headings,
  full-width name and compact gauges. Legacy dispatch separates its seal,
  captain, route, deadline, reward, status and next action. NG rankings use
  medium headings and the same explicit loss/retirement/victory color roles
  as Classic while retaining all three records and exact values.

Focused native gates cover the ordinary and integrated cartridges, including
full game/RNG and four-bank SRAM invariants, refusal-to-success recovery,
cancel/reentry/cold resume, full-width names, rule choices and maximum ranking
fields. The campaign gate checks 28 prerequisite states and the full production
story review checks all 35 scenes. CI retains the new commerce/objective and
career captures alongside existing latency, persistence and gameplay gates.
Generated career panels have editable sources and participate in the same
isolated regeneration check as other native art. These changes do not alter a
career/save layout, Classic rules or the existing unlock and reward system.
Normal-speed Moon entry retains its 12-frame limit for both eligible and
blocked offers. Shared scenes prepare heading patterns before publishing
their map; blocked offers replace only the Accept span and publish the padded
warning once. The final pixels, control semantics and guarded transfer policy
are unchanged.
Physical display and cartridge acceptance remain in the release checklist.

## Cinematic transition integrity (#523)

Continuing manual combat rounds now retain the orbit and ship artwork while
publishing the accepted HUD, menu and impact effect. Departing cinematic
scenes erase their tile map before releasing the artwork bank; manual contact
entry prepares patterns/attributes before publishing the finished map. This
removes the visible ASCII flashes from the old picture IDs. The change adds
no gameplay state, RNG draws, save writes or automatic-combat timing rules.

The new consecutive-frame regression fails on the audited baseline at manual
attack frame 2. The ordinary patched ROM passes eight normal/reduced-motion,
shield/weapon, wreck, rescue and defeat cases; the continuous-combat suite and
interaction budgets also pass, including the existing 14/30/45-frame cadence.
Cleanup delegates the attribute reset to the destination screen after blanking
the old map. This avoids erasing the same attributes twice: all eight landed
ports retain the existing 12-frame cold-Continue gate in the loading-only
all-art review build. Its 32 legal port/government samples also pass.
An actual arrival-to-contact sequence passes 81 consecutive frames with
unchanged four-bank SRAM. CI repeats the focused regression on the ordinary
cartridge and both integrated clocks, retaining native sequences and ROM hashes.
Physical display acceptance remains in the release checklist.

## Navigation, teaching and the screen inventory (#473, #475, #476, #521)

Navigator selection says **Route**, matching the review it opens. The actual
voyage confirmation retains Warp or Jump. Local uses the shared circular A/B
caps in its own unused font slots, with Route and Back at the same edges as
other Navigator views. Its compact Up/Dn hint leaves the target, government,
fuel and fee rows intact. Empty-route states retain only Back. The return
label also works when navigation was opened from the Quest Log.

The five optional Academy lessons teach a practical first trading loop:
check a reachable destination and its public risk, inspect Average Prices as
estimates, keep cash for fuel and voyage costs, then buy legal affordable
cargo, travel, sell and refuel. They explain the existing ten-percent
interest per ordinary warp, one-action combat, automatic-combat stopping and
selected speed, tap Start to save, and landed hold Start to save and exit.
The title menu advertises How to Play. Ordinary practice remains entirely
transient; integrated practice explains that only first Flight School
completion can write the selected player's existing token. The real career,
other players, failed-award retry and repeat-completion behavior are preserved.

A native save-failure check found that Local's technology-key palette made
the retry overlay almost unreadable. The overlay now uses Local's existing
information palette, without changing the chart or other screens' palettes.
Short interrupt guards protect each pair of video-memory reads while the
footer is preserved. Back restores the exact borrowed tiles and attributes;
save/retry behavior is unchanged. The focused overlay check also exercises the Personnel portrait,
prior-checkpoint recovery, accepted Retry, cold resume and other-player banks.

`SCREEN_COVERAGE.md` is the controller-page and nested-state inventory for the
ordinary and integrated configurations. It records renderer ownership,
intended typography and controls, restricted/empty/confirmation states and
named native evidence. Historical visual-family totals are not current page
counts or a substitute for checking the selected cartridge build.

The focused native scripts are `emulator_navigator_controls.py`,
`emulator_academy_controls.py` and `emulator_save_overlay.py`. Ordinary CI
retains their captures and reports in `production-control-teaching`; both
integrated clock profiles retain `build/achievement-navigator-controls/`,
`build/achievement-academy-controls/` and `build/achievement-save-overlay/`.
Exact candidate hashes and completed checks belong to the PR and acceptance
artifacts. Physical verification remains on the release checklist.

## Rewards, hiring and tracked destinations (#511, #497, #495)

Paid pirate victories show `Bounty +N cr` in the existing encounter or landed
result row. The amount is the actual capped payment at the credit-write point,
before any subsequent route or arrival expenses. It is transient presentation
data: automatic combat publishes it only when the result is revealed, and
cancelling a prepared round cannot announce or retain an uncommitted reward.
Zero or ineligible payouts retain the ordinary victory notice. No extra
confirmation, delay, reward rule or save field is introduced.

An available hire's Personnel panel shows the ship's effective skills now
and after hiring. It shares the actual calculation for the commander, other
crew, equipment, difficulty and earned bonuses. Aboard crew and blocked offers
retain explicitly labeled individual skills. Candidate pay includes its
per-warp unit; the current total wage, identity, portrait, immediate Hire
action and existing berth restrictions remain on the same screen. Hiring
still has no upfront payment.

Galaxy, Tech and Local use a dedicated tracked-target row with the complete
world name and right-aligned distance, separated by a blank cell even at the
catalog's maximum width. The selected route remains in its existing footer.
An untracked or invalid goal restores the ordinary origin or Local legend;
markers, fuel, fees and the existing cursor/cache paths are preserved.

The focused native scripts are `emulator_bounty_feedback.py`,
`emulator_mercenary_preview.py` and `emulator_tracked_names.py`. They exercise
real controller actions with current-codec fixtures and compare accepted
transactions, the complete game/RNG state and all four SRAM banks. The two
long-name survey cases come from real generated and accepted legacy offers.
CI keeps ordinary captures in `production-gameplay-feedback` and integrated
captures in `build/achievement-bounty-feedback/`,
`build/achievement-mercenary-preview/` and `build/achievement-tracked-names/`
for both clock profiles. Physical acceptance remains on the release checklist.

## Decision guidance (#479, #489, #494)

Encounter menus keep their action order while explaining weaponless Attack
and unaffordable Bribe choices before confirmation. The UI and transaction
share a read-only preflight; bribes still compare raw credits under the
existing rule. A pending confirmation retains its action identity. The manual
footer names the selected action and the actually offered Pass/Retreat
shortcut; running automatic combat shows Stop on both A and B.
The four-choice menu uses the compact secondary hint `SEL:Atk  Start:Save`
only when Attack is available and no reason occupies that row. Short footer
verbs such as Give and Meet accompany the full selected menu label. The
shared circular caps retain cinematic palette 4 because the encounter art
owns all eight slots; the existing manual and wide HUD contrast is preserved.

Voyage review shows the destination's public police and pirate baseline
activity, using the Port Report descriptions and integrated scenario
modifiers. These are not encounter probabilities: difficulty, ship, record
and special contacts retain their existing effects. A market-ban notice
appears only for the corresponding controlled good aboard; market permission
does not imply immunity from orbital inspection. The existing review keeps
fuel, fees, debt, known objectives, reactor warnings and price shortcuts.

Ship-trade confirmation names the specific rare equipment and explains that
cargo and other fitted gear are sold. The rare-choice L/R hint uses the
confirmation header's former hull-counter cells, leaving a full disclosure
row. KEEP counts and NO SLOT still describe partial/forced sales; successful
partial transfers retain the resulting cash balance. No extra confirmation
page is introduced.

The focused native scripts are `emulator_encounter_guidance.py`,
`emulator_voyage_risk.py` and `emulator_ship_trade_disclosure.py`. They use the
matching ordinary or integrated production codec and real controller input.
CI retains ordinary evidence in `production-gameplay-guidance` and integrated
evidence in `build/achievement-encounter-guidance/`,
`build/achievement-voyage-risk/` and
`build/achievement-ship-trade-disclosure/` for both clock profiles.
The existing encounter, automatic-combat, voyage and partial-transfer
regressions remain part of acceptance. Physical verification remains on the
release checklist.

## Available action prompts (#472, #474, #478, #486)

The achievement browser uses the shared circular-cap shapes, thin sentence-case
action labels and edge alignment. Empty filters show only Back; Info returns
when a selected achievement can be inspected. The logical and native layouts
share the same read-only action selector.

Flight Options keeps Toggle and Back visible on Auto combat, with the current
speed and Select shortcut on the other hint row. Leave bays empty uses Reset
only for a nonzero reserve. These are the existing actions and incremental
redraw paths; ordinary full cursor updates still settle in two frames.

Coverage, Personnel and unpaid newspapers show known restrictions on entry
and omit unavailable A prompts. Their displays and transactions share the
same read-only eligibility checks, including reserved fees, passengers and
retained crew contracts. Hiring still has no up-front payment or cash gate.
The four blocked campaign offers likewise explain their current weapon,
berth or cargo restriction before an attempted acceptance, in both the
illustrated and fallback layouts.

`scripts/emulator_service_availability.py` exercises 19 boundary cases with
both production codecs: exact cost and one credit below, Reserve fees on/off,
low technology, full/passenger/contract berths, no local candidate, free
Zeethibal service, and paid/automatic newspaper behavior. It compares the
complete live game with actual production transactions, all four SRAM banks
on browsing/refusal/cancellation, held A, B+A priority and cold resume.
Ordinary CI retains `production-service-availability`; both integrated clock
jobs retain `build/achievement-service-availability/`. Achievement and Flight
Options captures remain in their existing native regression artifacts.
`scripts/emulator_campaign_availability.py` covers four eligible offers and
seven blocked states, including a passenger-filled berth and an active reactor.
It verifies unchanged game/RNG/SRAM on refusal, one actual pickup or reward,
cold resume, and freeing a Morgan laser slot by selling a weapon through the
ordinary controller. CI retains `production-campaign-availability` and both
integrated `build/achievement-campaign-availability/` directories.
The existing combined-UI job also checks its fallback text ROM and retains
`build/all-ui-review/campaign-fallback/` in `combined-native-visual-review`.
Hardware appearance and controller verification remain on the release checklist.

## Manage equipment from a full-slot purchase (#509)

Buy Equipment offers `A: Manage` when the selected purchase has no free slots
and at least one fitted item in that category has a valid sale quote. The
shortcut opens the existing Sell screen in the matching category at its first
sellable slot. B returns to the same Buy category and desired item, including
after visiting the fitted-equipment overview or canceling a sale quote.
The ordinary Shipyard-to-Sell route retains its own Back destination.

Both the sale and replacement purchase retain their separate quotes and
explicit confirmations. The returned purchase uses the normal technology,
debt and affordability checks. Zero-capacity categories and categories with
no permitted sale do not advertise Manage; a valid capped refund of zero
still permits it. The shortcut uses the existing sale-eligibility API and
transient screen context, with no stored fields or changes to prices,
capacity restrictions, equipment compaction or saving policy.

Run `python scripts/emulator_equipment_manage.py ROM PLANNER --output DIR`
for the focused native regression. Use `--baseline ROM` for a same-profile
comparison, or `--expect-baseline` to check the historical route independently.
CI retains ordinary captures in `production-equipment-manage` and integrated
captures in `build/achievement-equipment-manage/` for both clock profiles.
The fixtures use actual purchase and sale APIs and all four current-codec
career banks. Check navigation, explicit confirmations and cancellation,
eligibility, held input, unchanged passive game/SRAM state, actual transactions
and cold resume. Exact button counts and timing belong to the generated
summary for the tested ROM hash; physical controls remain on the release
checklist.

The same-profile ordinary comparison against #516 measured twelve presses
before and seven after for replacing Auto-repair with Navigating system.
Both transactions still require confirmation, and credits remain exactly
366,500 → 372,125 → 357,875 with the same final fitted gadgets. Manage entry
and contextual Back each settle in five frames on the ordinary production
cartridge. The native regression retains the 12-frame production interaction
limit; existing equipment item redraws remain two frames on all three builds.

## Selected quest to Navigator (#510)

Right on a selected quest with a revealed, noncurrent, reachable destination
opens Galaxy with that exact world selected in normal travel mode. The
`R:Map` hint appears only while that shortcut is available. It uses the
existing fuel and directed-wormhole reachability rules, including Network
in the integrated cartridge; available singularity travel does not expose a
shortcut to otherwise distant objectives. A still independently tracks or
untracks the selected objective, Select opens Track Destination, and the
integrated Left shortcut still opens Legacy.

B from the shortcut's map returns to the same quest card and page, including
after changing map scale or visiting voyage confirmation and Average Prices.
Maps opened from the port retain their ordinary B-to-port behavior. The
return context is transient and ends when leaving the map/voyage flow;
actual travel still requires its existing confirmation and fee/debt checks.
The shortcut neither saves nor changes a quest pin or any gameplay field.

Run `python scripts/emulator_quest_navigator.py ROM PLANNER --output DIR`
for the focused native controller regression. Use `--baseline ROM` for a
same-profile comparison, or `--expect-baseline` to check the historical
route independently. CI retains ordinary captures in
`production-quest-navigator` and integrated captures in
`build/achievement-quest-navigator/` for both clock profiles. The regression
checks current-codec family fixtures, selected destination and return,
eligibility, held input, tracking independence, lifecycle reset and passive
game/SRAM preservation. Exact measurements are recorded with the tested ROM
hash in the generated summary; physical controls remain on the release
checklist.

The local comparison against the same-profile #515 cartridges confirmed four
ordinary presses from selected Japori to its map selection versus one Right.
The alternative three-press route explicitly saves with Start; the new
shortcut writes no SRAM. The 16 candidate cases across ordinary and both
integrated clocks passed with 84 native captures. Shortcut entry settled in
6–7 frames on both production-clock ROMs and 10–13 frames on the integrated
loading-only diagnostic; CI enforces a 12-frame production limit. Existing
four-frame hold/release quest cursor and page-turn gates also passed unchanged.
The pagination case reuses the existing simultaneous quest-progress fixture
on generated geometry, while the integrated legacy case uses the actual
prior-captain offer and acceptance APIs.

## Blocked service and departure guidance (#491)

Service Ship distinguishes an unaffordable selected service from an already
full tank, sound hull or fully serviced ship. A partial fuel-first purchase
keeps its feedback and explains any repair still unaffordable. Its optional
note row names a current funding action; changing the selection restores
the normal note. Manual service continues to use actual credits, even when
the reserve preference is enabled.

Both charts explain depleted fuel when no destination is selectable.
They suggest Service Ship only when the actual maximum affordable fill
leaves enough fuel and money for departure, including any increased
insurance premium. Blocked voyage confirmation retains its fee/debt warning
and adds recovery guidance in the available detail row. A secondary warning
still takes priority. Market sales, Bank borrowing or repayment, and equipment
sales are suggested only when their existing eligibility and quoted amounts
cover the relevant shortage. There is no new automatic transaction, route
selection, persistent state or change to prices, loan limits or voyage rules.

The proposed full-tank/no-route reproduction was corrected during investigation:
the six initial worlds are directed wormhole endpoints, and each subsequently
placed world has an earlier neighbour less than 13 parsecs away. Coordinate
shuffling preserves those endpoint identities. Every purchasable ship holds
at least 13 fuel, so a generated world always has a full-tank route. The host
regression checks all ten hulls across four galaxies and, in the integrated
build, both Classic and Network rules. Synthetic range-edge cases remain
explicitly host-only defensive tests.

Run `python scripts/emulator_departure_guidance.py ROM PLANNER OUTPUT_DIR`
for six controller cases: the original 25-credit partial service, separate
Market and Bank fuel recoveries, wormhole/crew/insurance fee shortage, excess
debt repayment, and a depleted Flea with no currently sufficient funding
action. Fixtures use generated geometry, real purchase/quote APIs and the
current four-career codec. The regression checks exact text,
passive state/SRAM preservation, real transactions and successful recovery
voyages, and records native service captures for visual review alongside the
existing service-art regression. `--baseline ROM` compares blocked-screen entry with the previous
same-profile cartridge; `--expect-baseline` verifies that cartridge separately.
CI retains ordinary captures in `production-departure-guidance`
(`build/departure-guidance/`) and both integrated clock profiles in
`build/achievement-departure-guidance/` within their native artifacts.

## Selected captain before resume (#493)

The illustrated title identifies the selected career with a static
`SLOT 1`–`SLOT 4` cue in six cells at the top. The existing empty, Resume,
Last Result and unreadable prompts retain their meaning, and A or Start
still performs the selected action in one press. The Career Menu shows
the selected saved captain's full name, including a completed career's
name before opening Last Result. Empty slots and failed resumes clear
the name row, and all 20 legal name characters fit without wrapping.

The title reads only the existing selected-slot value. The menu reads
the selected record's existing summary into a local buffer when it draws;
it does not load a career or retain another copy of the captain name.
No stored fields, save format, resume policy or replacement controls change.

Run `python scripts/emulator_title_slots.py ROM PLANNER OUTPUT_DIR` to
review two distinct active captains, a full-length name, an empty slot,
a named completed result, actual slot selection and cold A/Start resumes.
Check that passive browsing preserves all career records and that only
explicit slot selection updates the existing selector byte. Keep the
12-frame direct-resume gate and compare menu-entry timing. The newly covered
integrated loading-only diagnostic uses `--integrated-loading` to retain its
measured 14-frame pre-change bound; the production-clock integrated build
keeps the 12-frame gate. The flag rejects ordinary or double-speed ROMs.
Review ordinary
captures in `build/production-title/` within `production-title-native-scenes`, and
`build/achievement-title-slots/` from both integrated clock configurations.
The six cue cells require their exact font tiles and attributes; all other
title artwork, moon rotation, lamp flicker, glint and Reduced Motion checks
remain part of the native review.

## Average-price destination browsing (#490)

Average Prices accepts Up/Down and held directions to browse the same
destinations, in the same order, as the map. Current fuel, directed wormholes
and the selected singularity mode determine eligibility. The `U/D:World`
hint fits beside the current port name. A or Left/Right retains the existing
estimate/difference toggle, and browsing keeps the selected price mode.
B opens warp confirmation for the destination currently displayed.

Only a real destination change clears the previous target's warning and
rebuilds the ten cached estimates, resource label and comparison markers.
An unchanged target or price-mode toggle preserves the warning. The existing
visited-world rules still hide undiscovered resources; browsing does not
travel, trade or alter the career. No new save state or pricing model is used.

Run `python scripts/emulator_average_browse.py ROM PLANNER --output DIR` for
controller coverage of ordinary and wormhole destinations, wrap in both
directions, held input, singularity mode, all ten estimates, unknown resources,
warning retention/reset and the correct Back/confirm destination. The
regression also compares the direct controls with the previous map route,
counts presses and checks unchanged game data and SRAM. CI runs it on the
ordinary cartridge and both integrated clock configurations.
Captures use `build/average-browse/` in `production-average-browse` and
`build/achievement-average-browse/` within the integrated artifacts.

## Distinct quest identities at shared destinations (#481)

The Quest Log tracks each objective independently, including a campaign
mission and a legacy survey that name the same planet. Only the pinned
objective shows TRACKED and A Untrack. Pressing A on another card switches
directly to that objective; pressing it again clears tracking. Cards without
a revealed destination remain untrackable. The log retains its existing
cursor and affected-row updates.

The destination picker still lists a shared world once. Choosing a different
world uses the existing campaign-first objective order, falling back to a
legacy survey when no campaign objective names that world. Reselecting the
current destination preserves its saved objective identity. Tracking follows
the selected mission as its target changes, and clears when that objective
ends without affecting other quests.

The focused `emulator_quest_identity.py` regression uses the current integrated
codec and an actual Vandor-to-Acamar legacy offer, alongside the Monster
reward at Acamar and the moon objective at Utopia. Both clock policies check
selection in each order, deliberate clearing, cold resume, the deduplicated
picker, the survey's return report, and the original 15,000-credit Monster
reward. Native captures and decoded results are retained in
`build/achievement-quest-identity/` within the integrated artifacts. Existing
ordinary and integrated pagination/tracking response gates remain in place.

## Disabled orbital trade confirmation (#484)

An orbital quantity dialog with no executable purchase or sale keeps the
offer open when A is pressed. It plays the existing refusal cue and leaves
the encounter, voyage and game state unchanged. B remains an explicit
decline, including B+A; valid A transactions still execute once at the
displayed quantity and price. The existing B-only footer now agrees with
the controller. No new screen, artwork, economy rule or save field is needed.

The focused orbital matrix in `emulator_encounter_actions.py` checks the
ordinary cartridge and both integrated clock policies through actual
controls and each cartridge's current codec. It covers zero cash, one
credit below the price, exact affordability, valid purchases and sales,
held input, deliberate cancellation and an already-pending reactor arrival.
Refused A must preserve the full live game, RNG and all four player banks;
deliberate decline and valid trade retain their normal arrival outcomes.
CI keeps the captures and decoded results in `production-orbital-confirm`
and `build/achievement-orbital-confirm/` within the integrated artifacts.

## Flight School award publication (#483)

The integrated cartridge reads back the selected player's independent
Flight School token before publishing a new award. Its live API distinguishes
newly saved, already earned and failed publication. Only a verified new
award updates the matching live profile and requests the achievement cue.
An award already present in a valid CRC career record remains earned without
requiring a repair of its optional token.

If the token write fails, the completed drill shows `Flight School award` /
`Not saved. Retry?` with circular A Retry / B Back controls. Retry repeats
only publication; Back returns to the guide. The ordinary cartridge's
practice and the integrated cartridge's silent completed replay retain their
existing behavior. The token, per-player layout and save schemas are unchanged.

`emulator_training_save.py` exercises the actual six-step drill, then rejects
the real token store by disabling MBC5 RAM at its exported instruction boundary.
It checks repeated failure, held buttons, plain Back and B+A, successful retry,
silent replay, live and cold achievement views, and later incorporation into
the raw CRC career record. Empty and active selected slots have populated
neighbors; a separate CRC-only award covers a missing token. Full 32 KiB SRAM
and live game comparisons guard unrelated state. The matching host decoder
does not overlay the token, so it can prove later CRC adoption independently.

CI runs this regression at both integrated clock policies and retains
`build/achievement-training-save/` with each native-screen artifact. Existing
host SRAM tests also cover silent CRC-only replay and unchanged player banks.
A negative control on the preceding main tree reproduced the old false
announcement in both an empty slot and an active career, followed by a locked
Flight School entry after cold boot. Physical display and cartridge checks
remain in the release checklist.

## Durable first checkpoints (#480)

A new captain now reaches the port only after the first active checkpoint
verifies. A failed first write shows `NEW SAVE FAILED`: A Retry preserves
the same generated galaxy, name, skills and mode; B Title cancels creation
and restores the previous slot's committed status and rankings. The service
recommendation also waits for that first save. Both outcomes restore the
normal clock policy through the existing initialization tail.

This closes the case where a failed replacement save was cancelled, yet the
new captain became playable over a completed record. Immediately retiring
that captain could add a second ranking while leaving completed careers at
one. Both previous shipping ROMs reproduced that consequence. The fix keeps
the existing result-idempotence rules and save ABI intact by requiring the
active record that normally separates successive captains.

The actual-ROM matrix passed 33 routes across ordinary double-speed,
integrated double-speed and integrated loading-only builds: 11 successful
controls, 11 retries after repeated failure and 11 cancellations, with 66
injected failed writes. Fixtures cover empty, active and completed slots,
plus a real prior Beginner moon victory before a 21-point Normal career.
Every attempted first record is byte-identical across retries, construction
runs once, no port or service tip appears before commitment, and the prior
valid record and three neighboring player banks remain intact. Cold Continue
checks the full live game in WRAM against the matching codec's decoded hash.

Immediate retirement verifies one completion and ranking, exact best-table
updates and the intended archive/award exclusions. Each integrated profile
also derives one moon-ready fixture from its published bonus captain through
the existing campaign/save APIs, then claims the moon in the ROM to verify
one NG+ ranking, archive entry and newly earned Normal victory award.
The native creation warning and cancellation/title captures were inspected.

Four successful-start comparisons per profile preserve every initial record
byte and the exact frame timing: 1.222 s ordinary, 1.272 s integrated at the
production clock, and 1.540-1.574 s for the loading-only control. All three
ROM header/bank checks, the existing terminal-failure matrices, full ordinary
autosave suite and both integrated active-save/save-and-exit controls passed.
CI retains `production-initial-save` and `build/achievement-initial-save/`
with the integrated native-screen artifacts. Physical checks remain in the
release checklist.

## Retryable unsaved career endings (#477)

A failed retirement, moon claim or defeat now opens `RESULT NOT SAVED`
instead of a normal result or moon finale. A Retry writes the same finished
career again; B Leave opens `DISCARD RESULT?`, where A Discard returns to
Title and B Back keeps the ending available for retry. The warning explains
that Continue restores the last committed checkpoint. Both screens use the
existing neutral flight crest and circular A/B controls. Ending artwork,
music, cues, personal-best banners and award notices wait for a verified
commit. Ordinary active-save and save-and-exit failure handling is unchanged.

The retry path retains the provisional score table before the failed writer
reloads the durable table, and never finishes the career a second time. It
uses the existing two-copy writer and current codecs without a schema change.
The native regression drops the new commit marker at `st_save_verify` on
genuine preterminal fixtures, then checks repeated failure, successful retry
and confirmed discard. The integrated fixture also earns a real Beginner
moon victory before starting a strict 21-point Normal career.

Local ordinary double-speed, integrated double-speed and integrated
loading-only runs passed 22 fault routes: 66 failed writes, 11 successful
retries and 11 explicit discards, each followed by cold resume. Checks cover
exact completed state, one finish call, completion/win/legacy accounting,
Classic and NG+ rankings, personal bests, positive moon achievement awards,
later award acknowledgement, held-button Back priority, unchanged prior
valid record and all three other player banks. All seven shipping-baseline
controls pass their no-fault result, then fail at the old generic save-error
footer. Native warning, confirmation and successful-result captures were
manually inspected in both cartridges.

The full host suite, all three ROM header/bank checks, full ordinary autosave
suite and integrated active-save/save-and-exit failure controls passed.
CI runs `emulator_terminal_save.py` with each matching planner and retains
`production-terminal-save` and `build/achievement-terminal-save/` in the
integrated native-screen artifacts. Physical fault-injection and controller
checks remain in the release checklist.

## Responsive settings and Back priority (#470, #471)

Pure Up/Down moves in Combat Options now retain the screen and update only
the cursor arrows and selection attributes. Inactive ON/OFF values regain
their existing informational tint, and the five-cell hull meter keeps its
bank-1 artwork and colors even while its row is selected. Entry, guide
return, value/preset edits and combined-button paths retain full drawing.
Holding a direction still moves once on this screen; cursor browsing does
not change settings, game state or saving.

Against main `29a6b5c`, all 48 complete cursor transitions across Balanced,
Cautious, Aggressive and Custom settings improved from 6 to 2 frames in
each shipping double-speed build. The integrated loading-only control
improved from 10 to 2 frames. Every measured cursor display matched the old ROM's
complete background maps and native RGB pixels. The regression enforces
a 3-frame shipping limit and rejects the old 6-frame renderer. It also
checks each 4f/4f and 6f/6f input edge at six phases on the shipping builds
(8f/8f and 12f/12f for loading-only), wrapping, held/released input, guide
return, cancellation, reentry, value changes and unchanged
32 KiB SRAM during browsing. Candidate meter and value-accent captures
were inspected separately from the old-ROM reference captures.

Back now wins over Right on Commander Career and over Select on Captain
Settings. Standalone shortcuts keep their destinations. The cancellation
matrix now covers 24 routes; ordinary, integrated double-speed and
integrated loading-only ROMs passed every route, including another button
held after B releases, delayed-save waits, explicit-save payload equality
and cold resume. Both original shortcut defects fail on the baseline ROMs.

The same Back-first rule now applies to Commander Setup before either
the captain picker or integrated level guide, and to settled career results
before New Career or Rankings. A separate 12-route native regression passed
on all three cartridges. It checks unfinished setup draft retention,
standalone shortcuts, simultaneous and held-secondary chords, unchanged
32 KiB SRAM after deferred-save time, and four cold resumes per cartridge.
Results are produced by a real retirement through the current save codec.
All eight isolated baseline controls (four cases on each shipping ROM)
fail at the intended wrong destination. Ending animations and award-notice
handling retain their existing paths.

The full host suite, three ROM header/bank checks and the existing Flight
Academy practice regression passed locally. CI runs the new response test
with each matching codec and publishes `production-combat-options-response`
and `build/achievement-combat-options/` in the integrated native artifacts.
The setup/results regression publishes `production-setup-results-back` and
`build/achievement-setup-results-back/` through the same workflows.
Physical controller and appearance checks remain in the release checklist.

## Reliable host builds (#460)

Host tests and tools now rebuild when the requested `CC`, `CFLAGS` or
Makefile changes. Shared objects record their actual compiler include
dependencies; direct builds also track local headers and catalog definitions,
including nested host shims. The configuration check preserves its timestamp
when unchanged, so repeated parallel builds remain incremental.

`make test-host-build-dependencies CC=gcc` exercises the real Makefile with
small executable fixtures. It checks invalid compilers, optimization changes,
sanitizer instrumentation in every translation unit, switching configurations
back, test-only and nested headers, catalog definitions, Makefile edits and
unchanged `make -j4` runs. The regression and full host suite passed locally
with GCC; both GCC and Clang CI jobs run the new regression. The ordinary ROM
build command matches baseline `573fc71` byte for byte.

## Responsive ship browsing

Rapid showroom taps could be lost while each hull change reloaded the
unchanged emphasis font and gantry tiles. Resident hull changes now retain
those assets, while replacing the entire selected hull illustration, map
and attributes. Prices, trade eligibility and warnings are recomputed on
every draw. Entry and combined-button transitions still use a full draw.

Against main `5c215c0`, 160 complete hull changes improved from a mean of
8.30 to 7.30 frames at the production clock: 8–9 frames became 7–8. All
184 baseline states matched both complete background maps and native RGB
pixels. Ordinary and integrated production-clock regressions passed
4-frame press/release and 6-frame press/release sequences in both directions,
with six phase offsets, both panels, all ten hulls and both motion settings.
Held input, confirmation cancellation and showroom re-entry also passed;
all four SRAM banks stayed unchanged. The same rapid-input test fails on
the baseline. Host tests, existing market/map and UI-layout regressions,
ROM header checks and bank-capacity checks passed locally. Native showroom,
comparison and confirmation captures were inspected.

The ordinary emulator suite and integrated achievement workflow run this
regression. The diagnostic loading-only build also passed locally with
doubled input intervals.
Held-release checks keep their fixed hold duration and observe the first
fresh controller poll after release. At most one previously sampled move
may finish before that poll; every later frame and poll must retain the
same cursor for a full 40-frame quiet window. This distinguishes an action
already in progress from an incorrectly replayed repeat, without changing
the rapid-tap intervals, display comparisons or SRAM assertions.
Reproduce the production-clock comparison with
`ST_TEST_ALWAYS_DOUBLE_SPEED=1 python scripts/emulator_showroom_latency.py CANDIDATE BASELINE PLANNER`.
This software evidence does not replace the exact-candidate release or
physical acceptance checks in `RELEASE_CHECKLIST.md`.

## Partial rare-equipment transfers

A smaller replacement hull can now keep the rare equipment copies that fit.
Previously, having two Lightning Shields and buying a one-shield hull disabled
KEEP and sold both. The confirmation now shows counts such as `KEEP 1/2` and
warns when some gear must be sold. Retained shields preserve their existing
slot order and remaining charge; only the excess copies receive trade-in
credit. Choosing SELL still sells every copy in that category.

The host regression obtains one, two and three shields through real Og
rewards and checks destination capacities, quote/commit equality, charge
order, refund caps, debt, cash and insurance limits, atomic refusal and the
existing nonprofitable hull-swap rule. Both native fixture planners validate
their actual current save formats. `emulator_ship_transfer.py` exercises
partial KEEP and explicit SELL, confirmation cancellation, exact proceeds,
autosave, cold resume and isolation of the other three player banks.
Ordinary CI retains `production-ship-transfer`; both integrated clock runs
include `build/achievement-ship-transfer/` in their native-screen artifacts.
See [the source-policy explanation](ORIGINAL_BUG_FIXES.md#partial-rare-equipment-transfers)
and the release checklist for physical follow-up.

## Faster quest destination selection

Moving through Track Destination now updates only the old and new cursor
rows. The objective names, tracked star, panorama and controls stay resident.
Entry, tracking changes, cancellation and combined-button input retain their
existing full draw paths.

For both ordinary and integrated production-clock cartridges, all 56 measured
cursor changes fell from 6 to 2 frames (about 100 to 33 ms). These comparisons
cover both directions, wraparound and selected/unselected tracked stars on
the nine- and ten-quest fixtures. Complete background tile/attribute maps
and native RGB pixels match the full-redraw baseline. The integrated
loading-only control improved from 11 to 2 frames.

The native regression checks each 4f/4f and 6f/6f input edge at six phase
offsets, held/released directions, A selection, B cancellation, Select clear,
reentry and an empty target list. All 32 KiB of SRAM remain unchanged.
Both clock modes pass a 3-frame complete-display ceiling; the old ordinary
ROM fails it at 6 frames. Ordinary emulator CI and the integrated achievement
workflow run the test and retain captures and timing JSON. Without a baseline
ROM, a direction plus unused Right exercises the retained full redraw as the
display reference.

Host tests, the existing campaign, quest-pagination and market/map emulator
regressions, cartridge headers and ROM-bank capacity checks passed locally.
Native captures with the tracked star selected, unselected and no targets
were inspected. Reproduce a production-clock comparison with
`ST_TEST_ALWAYS_DOUBLE_SPEED=1 python scripts/emulator_tracking_response.py CANDIDATE PLANNER --baseline BASELINE --output build/tracking-response`.
Use each cartridge's matching current-format planner. Physical controller
verification remains in the release checklist.

## Native screen inventory

The [screen audit](SCREEN_COVERAGE.md) groups the shipping UI into 53
families. After #435, 43 had a dedicated treatment. The final ten add a
galaxy creation scene, a launch skyline for the career menu and credits,
a tracking panorama, two bank illustrations, control icons, settings
switches, a hull threshold gauge and six full-width practice illustrations.
The meter shows the configured stop percentage. All artwork is static
during input. No save field, gameplay rule or new wait was added.

### Integrated ranking and dispatch controls

The integrated cartridge now uses the shared circular B Back footer on NG+
rankings and Classic rankings, with `Right: NG+` kept on the latter. Classic
legacy surveys use A Accept or A Confirm only where the action is available;
the survey and filing descriptions remain above the footer. Accepted,
away-from-origin and completed surveys show only B Back. The existing paid
contract controls and all controller bindings are unchanged.

The production-clock integrated ROM and native core fixture built locally
with passing header and bank checks. The host suite and the existing legacy
and NG+ emulator suites passed, including exact keycap art, footer palettes,
label spacing, survey return/filing, cold resumes and separate rankings.
Browsing and canceling were checked against all SRAM bytes. Native 160×144
captures of both ranking pages and the survey states were reviewed. These
local checks do not replace exact-candidate acceptance or physical testing.

## Returning captains (#439, achievement review only)

After a moon win, a bonus-point or scenario captain can accept one three-jump job from the paid newspaper at the starting port. A merchant or medical courier leaves a manifest to deliver. Other captains leave a survey. The Quest Log shows the destination and remaining jumps. Return and file for the existing 600-credit reward. Classic retains its untimed, unpaid survey.

The #439 build used 0xAA1B. Two spare bits in the dispatch byte store the jump count. The native record is 3,471 bytes, leaving 1,247 bytes after two copies and three metadata bytes in each 8 KiB player bank. Ordinary version 19 records use 2,989 bytes, leaving 2,211 bytes per bank.

Twenty matched host routes preserved the entire game state before filing. Only credits changed on payment. Tests also cover a torn payment, expiry, delayed arrival, reload and slot isolation. PyBoy exercised the newspaper, Quest Log, handoff, cold resume, payout, lifetime totals and retirement at 160×144. Physical Chromatic testing remains open.

## Legacy surveys and scenario reports (achievement review only)

Classic surveys now grant badges without credits. Bonus-point and scenario careers retain a single 600-credit payment. The nearest reachable survey can require refueling. Port Report activity uses the encounter modifiers, including level 8 pirates on a full gauge.

## Personal bests (#447)

The final screen marks a first score, a new best or a tie. Retirements and
Utopia wins compare raw score points within the same player and difficulty.
Defeats leave the best alone. The review cartridge separates each scenario
and keeps runs using bonus points apart from 20-point runs. Hard+ and a
replay of the same modifier use the same rules. The best survives career
replacement and ranking changes. The first result save commits both the
comparison and the score in the same CRC record. Viewing it grants nothing.

The #447 build used ordinary schema 19 and review schema 0xAA1B. The table
and result label add 21 and 241 bytes per copy respectively. Both copies
remain in the player's bank. Physical verification is outstanding.

## Smuggler's hold (#64, integrated NG+ only)

After a completed Utopia victory on the selected profile, start with
21 or more points or select a challenge. Open Shipyard → Buy Equipment →
Gadget at a tech-5 Anarchy world. This is the highest tech Anarchy can
generate. A hold costs 20,000 credits before the trader discount, occupies
one gadget slot and adds two bays. Only one fits per ship. Sell it for
the normal refund once the remaining bays can carry everything.

At ordinary inspections, one or two units of Blasters or Alien Crystals
combined get a single 95% chance to pass. Three or more expose the whole
shipment. Detection costs the usual cargo and fine. The hold stays fitted.
Wild's arrest includes a full search. An installed reactor is always seized.
The separate Marie Celeste customs event keeps its own rules.

The integrated review uses gadget ID 6 and reserved career byte 1.
Classic retains the original catalog. Its 20-point rules remain available
after winning.

## Achievement feedback (#159, achievement review only)

The selected player's Career Menu shows the path to Achievements through Records. Long names retain their locked or earned label. When a career ends, the game waits for the interlude and held input to finish, then shows up to two awards at a time over the top of the artwork. Scores and controls stay visible.

Leaving the result saves all fully displayed batches in one transaction. Exiting early or powering off before that write can replay an award in Last Result. The existing save layout, scoring rules and Classic build are unchanged. Physical checks remain open.

## Remember tracked quests (#443)

Tracking from a Quest Log card or the Track list records a stable quest ID in career extension byte 2 at the next checkpoint. Earlier saves contain zero there. No extra writes happen while browsing or switching pins. The map follows Dragonfly and accepted legacy survey stages and drops completed objectives.

## New Game Plus cartridge review (#79)

Build with `make ACHIEVEMENT_REVIEW=1 ROM=build/achievement-integrated-review.gbc`.
Keep a separate save for this cartridge. The ordinary build still uses the
Classic format. The review build puts banking and trade quantity rules in
ROM bank 94 and keeps the expanded allocation controls in bank 30. Its
fifth-moon test samples the instant the old copy becomes invalid as well
as each distinct frame during the save.

## Encounter decisions and reactor warning (#440–442)

Surrender and captain training ask for a second A press. B cancels. Ransom quotes show debt added and whether Wild leaves. Training quotes respect the skill cap. A final ordinary warp warns about reactor meltdown, including when the player must also dismiss Wild.

## Fifth moon victory (achievement review only)

The NG+ controller test now starts the fourth player at Utopia with four prior wins and a 24-point captain. At both clock settings, PyBoy restored that career from every distinct interrupted save observed at frame boundaries. Retrying each claim produced the same 32 KiB of cartridge data as the uninterrupted win. The completed save unlocked Living Legend and 25 starting points together, with one NG+ score. A new 25-point career resumed and retired without changing the Classic board or the other three players' data. The earlier wins and arrival at Utopia are seeded. Hardware checks remain open.

## Awards and captain history (achievement review only)

A reactor meltdown ends a wormhole trip without earning Through the Gate. A captain who survives in an escape pod earns Second Chance. A legacy report now counts toward wealth achievements as soon as the player collects the reward, even if the next purchase takes them below the threshold. The name picker reserves all three NG+ ranking names for the selected player. The save format is unchanged.

Host tests cover eight combinations of contact, pod and reactor state, including a reload during the encounter. They also cover reaching 1,000,000 net worth, buying a newspaper and reloading. In PyBoy, a retired captain's name stayed reserved after a Classic replacement and reboot. Rejecting the duplicate left cartridge data unchanged. Chromatic verification remains open.

## Illustrated commander briefings (achievement review only)

On the Level row, Select opens a read-only guide to all five Classic difficulties. Left and Right browse, A advances and B restores setup. A locked Impossible card explains the moon requirement. Elsewhere in setup, Select still edits the commander name.

The preflight review shows the selected scenario, its effects and the level used for NG+ rankings. Hard+ labels the draw as new or previously discovered. The ten original 160×48 scenes are generated from `scripts/build_briefings.py` in banks 91 and 92. The renderer uses bank 93. Rules, save format and unlocks are unchanged.

## Lifetime totals (#445)

From Career, press Right twice to see Lifetime. Each player keeps accepted voyages, ship purchases and realized trading profit across captains, including saved portions of lost or replaced careers. Profit is the actual credits received from port and orbital sales less the sold units' cost basis. Ship trade-ins, jettisoning and expenses do not enter it. Values saturate at unsigned 32, unsigned 16 and signed 32 bits respectively. Only these ten counter bytes follow a new captain alongside the existing preferences.

The five former progress padding bytes count first-committed moon victories by level up to 255+ each. The ten activity counter bytes have their own field so the remaining career extension stays reserved. Both cartridges require fresh saves.

## Manual encounters and career scenes

Manual encounters place the two catalog ships on separate flight paths over
a ringed planet. The player ship coasts two pixels while waiting for a
decision. A drive pulse and a star glint stop for input. Warnings use a
dedicated strip above the action list. The four skills have distinct icons,
and captain selection and custom names share one evening skyline.

A passing ship visits undamaged ports. Damaged hulls keep their existing
warning effect. Quest scenes have individual light or motion cues. Port
Report gives warnings priority over the skyline and orbital inset.
A newly saved retirement or defeat opens on a full-screen scene for
105 ticks. A, B or Start goes straight to the score. Reduced Motion and
Last Result skip the scene. The scenes never write a second save.

## First flight and retreat

New Commander opens on a dawn launch with a helmeted pilot, four split
gauges and a live point balance. The setup and registry illustrations
glint on entry. The showroom lights sweep apart. Short idle details
also run in the bank, shipyard and career screens. They use up to two
objects, stop for Reduced Motion and leave the controls available.

In both combat views a retreat keeps the ship facing away between
attempts. The short exhaust pulse ends independently of the turn.
The emulator checks the coast through repeated rounds and a long
manual pause. Four interruptible menu sounds bring the listening
atlas to 80 clips. These changes leave save formats and combat rules
intact. Evidence comes from the emulator.

## Automatic combat and visual review (#156, #171, #192, #244)

The wide view has a violet nebula and a curved, illuminated horizon.
This is fixed scenery. It conveys no destination or opponent information.
The ten catalog silhouettes have new cockpit, drive and panel details.
Rare contacts retain their individual silhouettes and salvage keeps its debris sequence.

The 78 background tiles and two map planes load once on entry. No extra
sprites, turn delays, RNG calls or saves are involved. In the production
emulator, attack and retreat opened in 8 frames (previously 7), and the
shield fixture took 9 (previously 7). Fast, medium and slow rounds held
at 14, 30 and 45 frames. The direct transfer option remains diagnostic.

The visual review covers both warnings and ordinary states, including
port focus, bank debt, market profit and loss, out-of-range destinations,
low charge, blocked ship offers, full-width names and all three endings.
See the [palette assignments](ART_DIRECTION.md) and the release checklist.
Hardware observations can be reported separately.

## Utopia landing (#190)

The production story cartridge now shows the 160×112 Utopia landscape
and descending lander after a committed victory. The 160×64 result
retains the score and controls. The paired ROM review verified the 6,448
art bytes in bank 59, identical committed saves and rankings, skipping,
held input, a cold restart during descent, Reduced Motion and unchanged
retirement and defeat screens. See [Utopia landing](MOON_FINALE.md).

The owner will report any physical display problems separately. The
checklist retains hardware checks for reference. No hardware pass is claimed.

## Warning colors and port selection (#384, #385)

Classic pages use amber for unspent points and dark crimson for an
unaffordable newspaper. Their text measures 7.22:1 and 12.55:1 against the
rendered paper. Rankings use their own dark palette. One fixture now checks
moon victory, retirement, ship loss and negative worth on the same page.
The contrast suite checks warning ink separation in linear RGB and a
deuteranopia simulation. The six port signs measure 12.10:1 against their
outlines. The original eight service, tip and option captures still have a
separate paired-ROM comparison. Chromatic contrast is unverified.

## Showroom and local navigation (#430)

All ten hulls stay in the same 160×64 drydock while the lower panel changes.
SELECT compares base cargo bays, tank capacity and hull strength against the
current ship. A reviews the offer. The review shows the balance after a valid
trade, identifies blocked purchases and distinguishes optional transfers
from gear that cannot fit. B returns to the previous panel and hull.

At port, A on Navigator now opens Local, as does the existing B shortcut.
Right still opens Galaxy directly. Tap Start to change scale. The route
view uses faint spiral arms behind the actual systems. Technology mode
keeps the neutral field. Cached chart tiles keep the decoration out of
the cursor update path. Ship prices, eligibility and save data are unchanged.

## Career, navigation and dock screens (#430)

The name editor and save replacement prompt share a new 160×32 starport
panorama. The selected slot and irreversible action stay separate from the
retained rankings notice. Career records use centered names and a band for
each outcome. Navigator now groups the selected destination, fuel and
controls below the chart. Average prices use commodity icons and a fixed
right edge for amounts. Ship offers reserve the last line for available actions.

The shared circular buttons also appear on the bank, service, combat options,
story and ending screens. The bank keeps both side rails. The optional direct DMA
combat comparison aligns its transfer with the start of VBlank. The
production combat renderer is unchanged.

Local GBDK and PyBoy verification covered 28 emulator suites, all 35 planetary
events, all eight focus states and the four title prompts. Galaxy opened in 7
frames (previously 6–7). Cursor moves stayed at 3 frames.
The host tests and regeneration of 149 generated files also passed.

## Bank counter (#280, #432)

The 160×56 bank scene now shows a brass teller at the counter, backed by
a vault and two windows. It uses 78 tiles, down from 96. The existing
palettes and 18-column account panel stay in place. There is no extra
entrance step. In paired double-speed PyBoy runs, both versions reached
the complete bank screen in six frames. Small and maximum-balance fixtures
matched outside the artwork and produced identical cartridge saves.
The counter shipped in #432. Hardware contrast is unverified.

## Menu and travel performance

Historical comparison of the full-size double-speed ROM with `1016522` in PyBoy. Each frame is about 16.7 ms. Timings include the final background tiles, color attributes and native pixels. The nine warp routes used reduced motion and included one quiet landing and eight encounters.

| Controller action | Before (frames) | After (frames) |
| --- | ---: | ---: |
| Open a four-card Quest Log | 17 | 14 |
| Move within a four-card page | 17 | 2 |
| Track or untrack on a full page | 17 | 2–3 |
| Turn to a full page | 17 | 9–10 |
| Turn to the one-card last page | 9 | 4 |
| Open average prices | 8–9 | 5 |
| Switch between average and difference | 8–9 | 2 |
| Return from fitted, buy or sell equipment | 12–13 | 9 |
| Return from the showroom or ship details | 12–13 | 11 |
| Confirm a warp through the next screen | 18–22 | 14–19 |

In that nine-quest replay, eight Down taps at six frames pressed and six released advanced four places before the change and all eight afterward. Both directions also passed at five frames pressed and five released across six starting offsets. Four-frame presses with four-frame gaps could still miss a page-turn input; the follow-up below resolves that measured limitation. Blocked quest and newspaper steps leave the page intact. Fresh Shipyard entry still costs 12–13 frames.

The log keeps the current page's revealed targets, the price screen caches ten quotes for the selected destination and now rebuilds them on destination changes (#490), and the Shipyard reuses only intact graphics. At this historical checkpoint, these optimizations used 27 additional bytes of working RAM in total. The cartridge save format is unchanged. The standard-price calculation uses bounded 16-bit discounts and preserves each original rounding step. All 88,400 valid combinations matched the 32-bit reference. The 32 new-career records and nine post-warp cartridges matched the baseline byte for byte. Mean new-career time fell from 1.206 to 1.158 seconds.

The campaign, market/map and layout tests exercise repeated inputs and returns. The `emulator_average_prices.py` whole-display comparison against `1016522` is historical: #490 adds the `U/D:World` hint, so the current display intentionally differs. For matching historical layouts, the comparison command is `ST_TEST_ALWAYS_DOUBLE_SPEED=1 python scripts/emulator_average_prices.py CANDIDATE.gbc BASELINE.gbc build/career-replay-planner`. For two `CLOCK_POLICY=loading-only` builds, set `ST_TEST_ALWAYS_DOUBLE_SPEED=0`. Price toggles in that diagnostic configuration fell from 21–41 frames to 2–3. Use `emulator_average_browse.py` above for current destination-browsing coverage. Physical Chromatic testing remains open.

For the 512 KiB development build, the six unchanged bank 14 modules from `1016522` totaled 16,610 bytes against a 16,384-byte limit. Placing the quantity dialog in bank 31 leaves 2,918 bytes free in bank 14 and 8,442 in bank 31. The resulting compact ROM passed bank and header checks, all ten buy and sell panels, quest navigation and the emulator smoke test. The full-size ROM stayed byte-identical across this placement change.

### Quest Log rapid navigation (#457, #459)

Compared the ordinary production-clock cartridge against main `d055af5` in
PyBoy 2.9.0. Complete native pixels, both full background map planes and all
32 KiB of SRAM matched after every measured transition, including tracking
and returns from the short final page.

| Action | Before (frames) | After (frames) |
| --- | ---: | ---: |
| Open the four-card log | 14 | 11 |
| Turn to a full page, either direction | 9–10 | 7 |
| Turn to the one-card final page | 4 | 3 |
| Move within a page | 2 | 2 |
| Track or untrack | 3 | 3 |

The renderer reuses unchanged row maps, keeps compact-glyph addressing in
registers and uploads pairs of tile bytes within the existing LCD-safe
window. It preserves the signed tile-data wrap and default GBDK interrupt
handling. There is no input queue, persistent cache or save-layout change.

Both ordinary and integrated achievement/NG+ cartridges pass nine- and
ten-quest fixtures: 4-frame presses/4-frame gaps in both directions at six
offsets, tracked and untracked traversal, each individual cursor step,
held-direction clamping/release and Back four frames into full/short-page
turns. The existing six-frame tap regression is retained. The integrated
fixture uses its actual save codec and is now part of achievement CI.
Host tests, ROM headers and per-bank capacity checks passed locally.

Reproduce the comparison with `ST_TEST_ALWAYS_DOUBLE_SPEED=1 python
scripts/emulator_quest_page_latency.py CANDIDATE.gbc BASELINE.gbc
build/career-replay-planner`. The focused controller command is
`scripts/emulator_quest_pagination.py ROM.gbc PLANNER`; use
`build/achievement-quest-planner` for an integrated ROM. These are software
measurements; physical controls remain on the cartridge checklist.

### Local chart and warp follow-up

Measured from the button press through the final displayed frame in PyBoy, using the full-size double-speed ROM at `56bf5a1` as the baseline. Each chart case ran with both motion settings. Pressing B 12 or 20 frames after Continue gave the same results at both offsets.

| Action | Before (frames) | After (frames) |
| --- | ---: | ---: |
| Open the local chart early, five ordinary saves | 16–18 | 13–15 |
| Open the local chart early, two dense saves | 24 and 27 | 20 and 22 |
| Open after 240 frames | 6–7 | 6–7 |
| Confirm warp, nine reduced-motion routes | 14–19 | 13–17 |

Early chart entry averaged 19.57 → 16.14 frames. On the trade chart, background preparation finished in 82 frames instead of 97. The renderer builds each strip base once, packs occupied tiles in place and skips marks outside the strip. The busiest measured background step took 56,968 of the 60,000 CPU clocks allowed. A short second B returned to the hub sooner. Run `python scripts/emulator_local_cold.py CANDIDATE.gbc BASELINE.gbc build/career-replay-planner` for all 84 paired comparisons, including partially prepared charts, exact display data, protected WRAM and unchanged SRAM.

Warps averaged 16.33 → 14.44 frames, down from 19.44 at `1016522`. The daily market pass uses the existing bounded random draws in the same order. Each uninterrupted travel scan reads the engineer skill once. Ordinary purchase premiums use a 16-bit product with a wide fallback. All 786,420 positive price and skill pairs matched the previous formula. The nine routes matched the original displays and complete cartridges. All 32 new careers matched the original save records, with mean startup of 1.144 seconds. The 512 KiB build also passed nine warps and fourteen chart entries at the normal gameplay clock. Chromatic tests remain open.

### Market response and cartridge checks

Compared with `534241f` in PyBoy on the full-size double-speed ROM. Results are mean frames from input through the last display change. The 192 actions in eight saves matched the full background maps, attributes, pixels and saved cartridges, including a crop failure with a quote on only one tab.

| Action | Samples | Before | After |
| --- | ---: | ---: | ---: |
| Open the market | 8 | 5.25 | 4.00 |
| Switch Buy/Sell | 75 | 5.00 | 2.07 |
| Open quantity | 35 | 5.66 | 4.23 |
| Cancel to prices | 24 | 5.17 | 4.00 |
| Buy, sell or dump and return | 9 | 6.00 | 4.22 |

The market keeps its icon and name columns on a tab switch. It updates event markers and colors even when only one side has a quote. Eight Right taps at two frames down and two released changed tabs eight times, up from four. All 11 refused actions kept the screen intact and still played the denial cue. Run `python scripts/emulator_market_response.py CANDIDATE.gbc BASELINE.gbc build/career-replay-planner`. With `--normal`, the compact 512 KiB build keeps its row renderer and averaged 9.72 → 8.68 frames per switch.

The CRC loop reads the same table in alternating order for pairs of bytes. Nine manual saves averaged 7.00 → 6.67 frames and five of nine warps gained one frame, reducing the nine-route mean to 13.89 frames. The order of SRAM writes and the save format are unchanged. The power-cut test samples every frame and uses the matching ROM symbols to capture the instant after the target record is invalidated. Across 23 cold boots it checked 13 distinct interrupted snapshots. Both normal-speed partial chart tests reached every required six-tile publication boundary by varying the Continue hold when adjacent input samples skipped a boundary. Physical cartridge checks remain open.

## Four-channel soundtrack candidate

The wave channel refreshes its length counter on ties. The emulator checks the sounding bass frames in one complete loop of every theme against the notes and rests in the score.

The [audio coverage notes](AUDIO_COVERAGE.md) describe the eight new arrangements and 53 effects. Menu feedback waits for the action result. A temporary fixed-ROM VBlank routine carries longer cues through redraws. Normal-speed tests measured 12 frames for direct resume and 9 for the Moon offer. Local emulator checks cover music, muting, preferences, combat cancellation, endings, transactions, crew, navigation, held scrolling, safety alerts, arrival sounds, patrols, rare contacts, quest outcomes and equipment-specific attacks. The physical speaker and headphone listening checks remain open.

## Shipyard and orbital trading

The shipyard checks Reserve Fees against the ship and gear leaving the dock. The showroom, confirmation and equipment screens identify when fees block a purchase. The bank and shipyard quote only credits that fit in the account. Selling the last Marie Celeste crystals in flight cancels the pending customs stop, even if the commander buys more later that flight.

Host regressions and a PyBoy shipyard check cover these cases. The controller test compares all four SRAM banks after refused purchases and checks the 46 credits left by an exactly funded Firefly purchase. Physical cartridge verification remains open.

## Illustrated quest log (#408)

Merged at `cce4d5d`. Thirteen illustrations use twelve tiles each.
The selected twin highlights and shadowed corners frame the list. The
divider fades beneath the tracking label. Controller tests cover nine
active quests over three pages, full titles, exact distances, direct,
remote, local and wormhole routes, switching and clearing a target,
cursor boundaries and unchanged SRAM. The cold starting-port search
now runs in bank 2. The December 12 production build has 476 bytes of
contiguous tail space in bank 0 and 1,238 bytes in bank 2.

## Pirate and explorer benchmarks (#137)

On 500 matched Impossible starts, the [raider, smuggler and quest runner](SPECIALIST_STRATEGIES.md) won 486, 482 and 469 times respectively within 1,000 voyages. The comparison also measures role outcomes, shorter budgets and 20–25 points on Impossible+ v2. The competitive simulator now searches for the artifact buyer and the Scarab using clues. Production rules and saves are unchanged.

## Navy benchmark (#137)

The [optional bounty hunter](BOUNTY_HUNTER.md) won 484 of 500 Impossible careers within 1,000 voyages. Of those winners, 479 collected a pirate bounty. The comparison uses 20 points and the same seeds for the Navy and merchant controls. The change is confined to the host simulator.

## Merchant benchmark (#137)

The [optional merchant strategy](MERCHANT_OPENING.md) won 407 of 500 Classic Impossible careers within 300 voyages and 487 within 1,000. The previous strategy won 53 and 254 on the same seeds. This host benchmark used the default 20-point build.

## Latest verified software baseline

The verified merged revision `38de7463ca38cc334010669fb9683a0a7d1e35ac` (the identical tested #235 merge tree `79e7914a`; [full build and ROM/source/atlas](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46590451286)) passed all nine workflows, including GCC/Clang, full GBDK/real-ROM controller suite, extended stress, generation, coverage, startup snapshot parity/quest-scan comparison and the separate memory-capability diagnostic. All 32 sampled new careers were below 2 seconds (mean 1.581 s, min 1.507 s, p95/max 1.691 s); both optimized/reference comparisons reproduced each complete 2,958-byte save. Resume 11 frames (184 ms), durable save 10 frames (167 ms). [Startup evidence](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/46590451257). This is a verified pre-v1 baseline, not release acceptance. Schema 17 and production 256 KiB ROM/32 KiB SRAM remain unchanged. #216/#217/#220/#222/#223/#224/#226/#236 are integrated through #235. Final combined candidate needs another complete acceptance run after the visual work. See issue #1 for live status and #184–#192 for art; #157 and #158 are closed. [ASSET_PROVENANCE.md](ASSET_PROVENANCE.md) covers final distribution review.

## Verified and implemented
- Checkout portability (#383) was verified on Linux with LF and Git-generated CRLF checkouts. All 30 generators reproduced 145 files, including the quest Make fragment and 56 C sources. No cartridge assets changed.
- Starting a new career with an unfinished commander returns to the saved draft in memory. The player must assign all 20 skill points before galaxy creation or a replacement prompt.
- 120 named procedurally generated worlds, original-style prices/stocks, five difficulty levels, four allocated commander skills, six one-way wormholes and fuel-limited travel.
- 10 commodities (two approved player-facing renames), 17 governments, original 15 ships (10 purchasable), weapons/shields/gadgets, shipyard repairs, upgrades and trade-in pricing.
- Native GBC 2bpp chart with route instruments, dark markets with redrawn commodity icons and actual hold usage (#214), shipyard gauges and hull portraits, animated title and planetary approach, and encounter sprites. Original dock, encounter, title, navigation, quest and three ending themes play through the GBC APU; orbital cargo/trade dialogs retain encounter music. The title motif remains separate from the music setting. The original eight themes and 28-clip actual-ROM audio atlas passed emulator verification (#395). The expanded arrangements and 32-clip atlas passed both workflows and were merged in #398. The reactor-arrival audio fix and combat audio regression passed integrated native CI (#401, #402); the verified atlas contains 40 clips, and a separate WAV-integrity verifier is used for repeatable artifact checks. Physical listening remains outstanding. Controller help includes reduced motion and a music toggle.
- Source-derived encounter probabilities, combat formulas and orbital price adjustments. A contact's offer direction and price rolls are stable across reloads. Playable contact actions include inspections, bribes, cargo surrender, orbital trade, salvage and boarding.
- The Bank sells escape pods and hull coverage. A pod can keep a career alive after ship loss. Warps charge operating costs and loan interest. Specialty equipment can transfer to a compatible hull. Named mercenary recruitment and dismissal are implemented.
- Retirement and ship loss have playable results and top-three rankings. Moon victory is also playable and recorded. Replacing a saved career preserves rankings and requires confirmation.
- Four independent career banks, each containing two redundant CRC-16 records, in 32 KiB of MBC5 battery-backed RAM. All four banks are used, with the same per-bank save format. Each record stores the complete game, local rankings, and the personal completion/legacy profile. Schema 19 includes personal bests and per-career combat options and retains the lossless encoding introduced in schema 15: stock low bytes for all worlds and seven sparse high-byte rows, saving exactly 1,123 bytes per record (2,246 per player) without changing the in-memory 16-bit stock representation. The shared top three are computed from the four local rankings at display time. Pre-v1 saves are disposable; unsupported schemas are rejected. No NG+ gameplay is enabled. Multi-career controller and cross-bank persistence tests passed on the verified baseline; the exact final revision must pass again. Physical cartridge verification remains outstanding.
- Defect fixes cover police-record recovery, shield recharge, original nearest-integer map/warp/quest distance and starting lottery (#235), a starting-port fallback, equipment modifiers and purchase constraints, over-capacity fuel recovery, unarmed attacks, raided encounter selection, finished-save navigation and checkout for goods without a local quote.
- The [classic holdout](PLAYTHROUGH_TESTING.md#classic-holdout-for-revision-2-137) for #137 compared 10,000 paired careers and replayed 1,000 merchant pairs with a longer budget. Early port stalls remain a limitation of the competitive policy.
- GCC and Clang tests cover economy and ship tables, galaxy generation, encounters, service compatibility, recovery, boarding and scoring. The ordinary stress test replays seeded careers and corrupts game, ranking and service records to check rollback; the extended #126 run covers 10,000 careers.
- GBDK-2020 v4.6.0 uses a 16-bank ROM with dedicated banks for UI, game/shipyard, SRAM codec and cinematic assets. CI checks exact per-bank linked code/tail space, overlap, the GBC header and 32 KiB cartridge SRAM configuration. At the verified baseline the contiguous tail is only 82 bytes in fixed bank 0 and 195 bytes in bank 8; banks 10/11 have 6,059/6,976 bytes respectively. Budget locally by bank rather than total capacity. The separate #224 512 KiB probe exercised upper banks 16/31 and six spare WRAM banks in PyBoy, but physical cartridge capability is unverified; the game remains 256 KiB.
- PyBoy exercises controller setup, markets, warps, combat, rescue, named crew, all endings, SRAM restart, sound and reduced motion. Full replays start with 1,000 credits and reach retirement, defeat and moon victory; the moon replay uses ordinary trading, buys the moon, claims Utopia and checks the permanent profile and rankings across career replacement and cold boots (#73).

## Controller usability

- The encounter menu previews confiscation, fines, jail time and forced sale before accepting a risky inspection or surrender to law enforcement. It also confirms the Mantis artifact handoff. A second A accepts. B cancels without spending a turn or writing to any career. A clean patrol inspection still takes one press.
- Service Ship offers fuel, repair or both from the hub and Shipyard. After three successful manual refuels/repairs, one-time default-Yes tips introduce paid, cash-protected automatic arrival services. Settings remain available immediately. One existing extension byte records progress/response per family slot; no change to payload size. Automatic maintenance deliberately protects working capital; manual service and underlying prices are unchanged.
- Context-aware directional repeat starts after 18 sampled display frames, repeats every six, then every three after 60 sampled frames. Confirmations and market tab toggles remain edge-triggered. Hold directions in commander allocation, quantities, the bank editor and the numeric cargo reserve; action keys never auto-repeat.
- Session market tab/commodity, same-port reachable destination and equipment browsing selections are remembered; career load resets transient selection. The hub has direct Left/Right market/map shortcuts. Fitted equipment overview, current-hull catalog start, purchase eligibility reasons, and six-entry quest pages are implemented. Singularity L/R skips ten eligible worlds.
- Combat art uses the larger original catalog silhouettes (40×24 player, 32×24 opponent) and distinct special contacts. #238 adds asymmetric staging, focused action panel and real revealed shield/hull impact cues. Reduced motion suppresses moving effects and retains static revealed feedback. No changes to reveal timing or durability; terminal wreck art and final visual approval remain separate (#186/#192).
- Combat Options adds observable hull/shield/heavy-hit safety pauses, three presets and one-round A control; native hull/shield gauges and last-hit readout. Preview schema 19, no migration or NG+ gameplay.
- Flight Academy guide (optional, five read-only lessons) is accessible from title controls and directly from Flight Options via SELECT; contextual combat controls explain temporary Right boost, release and cancellation. DOWN from help opens six-part isolated practice (#197); exact serialized career/RNG and four-bank SRAM isolation, reduced motion and pending autosave pause/resume are tested. #157 and #158 are closed after #203's non-modal decision guidance and #183's quest distances. #225 added native lesson emblems and original practice illustrations; #211 added personnel portraits and numeric skill meters. #240 (merged 469656c, all four combined workflows passed) styles all 12 career preference rows and their explicit ON/OFF or numeric state, with partial redraw and full SRAM/palette isolation.
- Original optional Continuous combat (#123, default off) repeats only the player's chosen attack or retreat and pauses for interruptions, low hull, changing enemy posture and resolved contacts. #113 restores one orbital offer with bulk quantity selection. The bank supports exact loan/repayment amounts and maximum/zero shortcuts (#124); cargo reservations (#111) are saved per career.
- Normal-speed partial redraws retain market/quantity art; the Navigator caches the base chart in WRAM (162 tiles, or 41 packed bytes in the reference profile). #121 reduces map opening to 11–12 frames. #130 shares a single market availability check across full/partial rendering and quantity preview; #131 extends partial redraw to shipyard, bank amounts and flight preferences.
- Latest verified #235 budget: hub/market cursor 2 frames, quantity change 3, market open 10, quantity open 7–8, map open 13–15, map cursor 5–6, warp confirm 10, purchase/redraw 11 (with independent deferred port commits). Map entry remains an optimization target (up to 251 ms), not a sub-200 ms claim. One display frame is approximately 16.74 ms. These are emulator results, not physical measurements.
- [UI layout audit](UI_LAYOUT_AUDIT.md) includes current-schema synthetic boundary fixtures and exact tilemaps. Physical Chromatic verification remains outstanding. See the save risk policy for the final checkpoint behavior; the control improvements do not change combat or economy formulas.

## Gameplay audit

Boarding preserves the selected cargo when checking for plunder. Pod insurance values a Scarab-upgraded ship before replacing it. The recorded day count stops at 65,535 while quest timers continue. See [regression cases](ORIGINAL_BUG_FIXES.md#boarding-insurance-and-long-careers). No save layout change.

## Original campaign implementation
- Original lottery: #235 guarantees a non-quest starting port and the one-time fixed 1,000-credit Beginner/Easy prize. Starting eligibility checks three direct neighboring systems within the original squared Gnat radius (not wormholes); movement uses nearest-integer distance as in Palm Math.c. No paid wager or market RNG draw.
- Original moon offers (four placements, 400,000-credit net-worth gate, 500,000-credit purchase), Utopia victory and ranking, three paid skill increases, three police-record erasures, three sealed-cargo offers, Japori antidote delivery (10 bays and two skill increases), and the alien artifact delivery (20,000 credits).
- Port Report opens local special events and the quest log. Events retain their original availability restrictions and costs. Sparse event locations and quest flags are checksummed with the rest of the game state.
- Port Report SELECT opens the paid newspaper. It uses the original difficulty-based fee, local and nearby disruption stories, moon advertisements, and separate deterministic headline RNG. Buying an issue persists through restart; a successful voyage starts a new edition.
- Ambassador Jarek needs a free berth and grants a permanent +1 trader skill on delivery at Devidia. The timed Gemulon warning starts at a world at least 70 parsecs away; successful arrival earns a fuel compactor, while failure changes Gemulon to anarchy and pre-agricultural technology.
- Police-record changes from encounters and record erasure refresh current market quotes at the criminal threshold using the original 10% deduction and a lossless inverse with two saved bytes, without rerolling stock or prices. Earlier criminal saves retain their cached quotes and recover the lower compatible undiscounted price.
- Named mercenaries: 29 original names, one candidate per home world, original 1–10 skill distribution, highest crew skill by role, and three credits per total skill point each voyage. Port Report LEFT opens personnel roster, hiring, and confirmed dismissal; old role contracts remain compatible. Zeethibal is unlocked at Kravat after Jonathan Wild's transport. Wild requires criminal status, a spare berth and a beam-or-better laser, increases police danger around Kravat, and can be lost to arrest, surrender or rescue. The port applies the original special-passenger bribe and imprisonment formulas within the current ordinary patrol implementation.
- Merchant Prince tribble offer and three buyers, food consumption, crystal-to-fur conversion, reproduction and quarter-price hull trade-in. Morgan's unstable reactor reserves shrinking cargo space, increases incoming combat damage, prevents ship sales, melts down at the deadline (escape pod support), and earns Morgan's laser at Nix. Patrols confiscate illegal reactors through the existing arrest bridge and demand the original enhanced bribe. Both quest states persist in the current save. See the later patrol and hostile inspection corrections and documented exceptions; exhaustive source equivalence is not asserted.
- Mantis ships intercept artifact carriers and replace ordinary encounters at conquered Gemulon. Mantis combat and artifact surrender are supported, with no pirate bounty and no ordinary cargo salvage.
- Space Monster and Dragonfly chains: original one-time offers, Acamar's last-route-tick monster with persistent damage and 5% healing per warp, 15,000-credit reward, Baratas/Melina/Regulas clues, last-tick Dragonfly at Zalkon and Lightning Shield reward. Special bosses use source loadouts and no ordinary bounty. Dedicated original monster, Dragonfly and Scarab silhouettes have larger native encounter art (#238).
- Scarab: a reputation-gated offer, corrected collision-free wormhole exit placement, first-click encounter only when arriving through that wormhole, original 400 hull, Pulse/Morgan-only vulnerability, and +50 current-hull reward. Upgrade is honored by combat, repairs, trade-in valuation, gauges and save validation; replacement/rescue removes it without reopening the quest.
- Local boss and Scarab quest headlines respect offer eligibility; scripted and littering events are stored per port edition.
- Dr. Fehler: closest unused offer at least 70 parsecs from Daled, ten safe voyages, one-use free Portable Singularity (SELECT on the map, choose any world), forced first space-time rip on failure followed by a decaying chance. Singularity travel retains original preflight requirements but consumes no day, fuel, charges or interest. The reward is consumed only after successful preflight; actual redirected destination receives the correct market quotes. Experiment reports persist through the current visit.
- Original six very rare encounters after day 10: Marie Celeste (optional per-unit crystal loot, jettison, unbribable customs), Captains Ahab/Conrad/Huie (equipment for permanent skill training, or hostile combat), and both bottles of Captain Marmoset’s skill tonic. Encounter occurrence and captain news persist. Corrected empty-cargo customs trigger and max-skill tonic loop; Rare contacts have new original derelict, captain and bottle art; the two tonic outcomes use identical pixels and palette.
- Scripted quest and littering headlines persist in the current edition across saves and successful quest acceptance; successful travel clears the history. Restored all 68 original government-specific canned headlines and 51 mastheads from Palm text resources, including the original fallback RNG loop. The deterministic RNG substitutes for Palm's device RNG; same-seed identity is not required. Independent quest/crew initialization derives salted seeds from eight fixed named-world coordinate pairs, rather than repeating full-map hashes; it intentionally changes pre-v1 quest and crew layouts without changing the main galaxy/market RNG or saved ABI. The old seed stream is retained in the diagnostic `make test-quest-seed-latency` control; acceptance requires the balance, controller and ROM timing checks.

## Release acceptance
The original campaign and all endings are implemented. Optional preferences, status/UI acceptance, remaining mechanical audit and the physical ModRetro Chromatic flash-cartridge check are tracked on issue #1. The deterministic implementation uses a four-byte, byte-oriented xorshift transition with additive output mixing and masked rejection sampling; the saved state and world snapshot sizes are unchanged. This intentionally changes the pre-v1 random sequence. Run `make test-rng-latency` to compare against the former xorshift32 at the same CGB clock speed. The measured baseline and later optimized-kernel snapshot comparisons are documented above; the final candidate and physical timing still require acceptance. [Hardware verification checklist](CHROMATIC_TEST.md).

Full-game completion remains tracked by issue #1.

- Japori's pickup location is retained during the active mission so the antidote may be collected again after escape-pod rescue, without repeating completed skill rewards. Current-schema saves preserve the exact original pickup location; #221 removes the obsolete migration fallback. See [original bug audit](ORIGINAL_BUG_FIXES.md).

- Port cargo dumping (including unquoted goods) charges the original difficulty-based fee and reserves voyage service costs. Wreck encounters allow confirmed jettison before salvage, including a full hold, with the original littering detection and police-record consequences. Boarding opens a persistent plunder phase with per-good quantities, optional jettison, and original one-time record penalties (-1 pirate, -2 trader). Controlled goods may be taken even when locally prohibited. Caught littering is reported in the current newspaper edition.

Current saves preserve both active bottle encounter kinds, once-per-career occurrence bits, customs and captain news. Both original bottle variants retain identical pre-drink presentation and original RNG consumption.

- Pirate surrender restores original empty-hold blackmail (5% of net worth, 500–25,000 credits), converts unpaid ransom to debt, and limits cargo plunder to the pirate's available bays. Wild only transfers during the cargo-plunder branch; no save-format change.

- Post-combat recovery follows Palm `Scoop`: one canister, guaranteed on Beginner/Easy, 1/difficulty on Normal/Hard/Impossible; the first five commodities are each three times as likely as the last five. Ordinary pirate/trader kills only; illegal goods remain possible. The saved offer never rerolls, older pending multi-unit wrecks are honored, and full holds can jettison cargo before accepting.

- Ordinary inspections now follow Palm Encounter.c: both controlled commodities are impounded regardless of local market legality, fines use post-confiscation net worth, rounded up to 50 credits and clamped to 100–10,000; unpaid fines increase debt, and clean inspections add one police-record point. Bribes use the original net-worth/difficulty/government formula and special-passenger multipliers. Hostile police permit surrender above the psychopath threshold. Only a neutral inspection permits a bribe, subject to the local government. Initial patrol dispositions, once-per-route inspection, pirate/trader dispositions, retreat and surrender and original attack penalties are merged (#68–70, #72).

- Police attack initiation sets the criminal threshold before the attack penalty. Ordinary reactor inspection confiscates it; hostile surrender imposes imprisonment. Original attack/flee/bribe confirmation prompts are merged (#75).

- Navigator warp confirmation SELECT opens the original average-price table, comparing standard prices or estimated differences against current buy quotes. Unknown resource effects are hidden until visiting the destination; disruptions and random price changes are deliberately excluded. The current save persists a 15-byte visited-world bitmap.

## Additional verified original-rule restorations
- #74: source-derived opponent mercenary skills, net-worth scaling and trader selection.
- #75: A-confirm/B-cancel for attacks, flight and bribes, with ROM bank split and mid-combat verification.
- #76: per-click engineer hull/shield repairs, one-time arrival roll, and Og's exact ten-commodity Lightning Shield reward.
- #77: depreciated insured hull/equipment value, three-day escape-pod rescue, Flea replacement and 500-credit charge/debt.

The complete release still requires the hardware results documented in CHROMATIC_TEST.md, final software acceptance and a frozen v1 schema. Do not call any earlier preview save compatible.

### Historical visual review notes (December 10)

The following candidate notes predate the integrated trade and equipment
screens (#396), newspaper and Academy (#403), personnel (#404), quest log
(#408), and the follow-up visual pass (#430–432). The release checklist
records the current status.

#### Trade candidate #393
Ten distinct 32×32 native trade portraits and a common live quantity layout; shared circular A/B action footer on ordinary menus and confirmations; original #385 tip/service/options contrast corrections preserved. Start/Select retain readable text and title/art-dependent exceptions remain intact. Native compilation, bank budget, controller tests and before/after screenshots are pending; this is not a verified or merged release. Coordinate with overlapping draft #388.

- #393 native review at `64dcf538`: compiled candidate and original baseline; all twenty candidate 160x144 panels passed exact portrait/keycap, quantity redraw and Cancel/no-SRAM checks ([capture artifact](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48573012544/artifacts/16418736697)). Old-ROM price decoder failed because the legacy 8x8 icon occupied its last cell. Combined-font build also exposed the conditional control-renderer dependency. Both identified defects corrected; full candidate and matched baseline review must rerun. No merge or hardware acceptance claimed.

- Native comparison at `63f531a`: passed, and full ordinary build/controller suite passed; remaining market benchmark failures traced to stale Dump footer expectation. Main subsequently split the renderer into bank 31 and merged audio. Reapply both UI call sites in `main_render.c` and move shared control art to bank 28; the integrated candidate must be compiled and revalidated.

### Combined visual stack (December 10, 2026)
Trade #393, equipment #394 and installed loadout #396 are being validated together on the current merged soundtrack. Their previously accepted native screen comparisons remain evidence for the individual changes, not for the combined revision. Require all three new native comparisons, ordinary controller regression, complete software acceptance, ROM-bank limits, clock-policy/latency checks, and independent review before merging. Physical Chromatic approval remains separate. No gameplay or save changes in this integration.

- Stacked newspaper integration from #393 (`15be8d55`, including merged audio timing) and the newspaper-specific files of #388 (`53304aa`). Preserves original purchase rules, 316-cut catalog and adjacent-story collector; shares the graphical action renderer, retains manual purchase audio and adds paper sound on deliberate page turns. Both source PRs remain intact. New combined native compile, performance and screenshot evidence pending; other #388-wide typography changes are not included in this scoped candidate.

- #399 integrated ROM at `1736566`: native review passed ([run 48627677455](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48627677455), [artifact](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48627677455/artifacts/16447526100)): 20 matched newspaper screens and all 20 trade panels pixel-identical. The host test passed 8,640 contexts / 24,885 stories. Page publication and scan benchmark passed at 17.59 -> 14.36 -> 9.09 frames (294.5 -> 240.5 -> 152.2 ms) on that revision, with exact native maps/pixels and one-payment/reboot checks ([run 48627677170](https://github.com/jjoshua2/starport-trader-gbc/actions/runs/48627677170)). The later independent-oracle revision requires fresh timing evidence. Offline measurement of the captured 182 text rows: ordinary ink and controls 13.60:1, insufficient-credit warning 10.30:1. Native review now enforces the per-row contrast plus eight exact unchanged service/tip/options focus states on both ROMs; fresh verification pending. No production rendering or purchase behavior changed in this test-only addition.

- #399 `50ceb3d`: 27 successful workflows (including full software acceptance, ordinary build, font and independent newspaper timing). Independent single-story reference passed at 17.23 -> 14.36 -> 9.09 frames (288.4 -> 240.5 -> 152.2ms). The added focus review failed on the exact trade parent before reaching the candidate: service's intentionally reused heading-palette footer measured 6.796:1 versus an incorrectly universal 7:1 threshold. Test now explicitly verifies palette 1 and >=6.79:1 for that inherited footer, >=12:1 for the neutral tip/options footers, and still requires exact matching whole-screen pixels and contrast records across both ROMs. The original selection thresholds (7:1 tip/service and 6.5:1 ON) are unchanged. This is a test-only correction; service neutral-footer migration is a separate visual task. Fresh native review required.

- Staged Flight Academy follow-up on the exact #399 `50ceb3d` candidate: shared circular footers on Flight Controls, five lessons, credits and all practice stages. Adds only presentation action labels, preserves the actual drill input/state machine, art, sound, timing and SRAM isolation. The existing full drill controller route now checks native keycap patterns, position, palette and >=12:1 footer contrast at each visited stage. Native compilation and emulator verification pending; the parent newspaper branch remains untouched so its current checks can finish.

- #403 `1bfc80fe`: both complete native practice routes passed, with 14/30-frame fast/medium cadence, four-bank SRAM isolation, pending-save preservation and cold resume. The combined UI and all-port reviews and GCC/Clang jobs also passed. Release capture failed only at its old credits footer label; updated the assertion to the actual Left: Back and graphical B: Back prompts. Integrated the parent's exact focus-test correction without changing runtime code. Fresh full CI remains required.

### Consolidated newspaper, Academy and equipment candidate
The #403 branch now incorporates the exact #396 `9f1327e7` trade/equipment/loadout stack and preserves both parents. The latest #399 `d1b7beb` native comparison passed all 20 newspaper screens, 182 text rows (minimum 10.30:1), eight original focus states and 20 unchanged trade screens. #403 `c4a74e4` full build/controller workflow passed. #396's previous `06b8534` had 34 green workflows; its newer parent is undergoing fresh CI. Merged the eight jointly edited files by preserving both disjoint hunks (equipment/news decoders and status append included). The combined workflow now also captures and compares equipment and loadout with the exact #396 parent, requiring full native pixel equality for saved fixtures and exact slot/condition fields for the fresh-career fixture. Fresh consolidated build, bank budget, latency and hardware/owner review remain pending. This branch does not claim the other warp, crew, port report, cargo profit, achievement or later audio PRs are included.


Integration follow-up: trade/equipment/loadout #396 is merged; #409's native build sharing and #407's audio verifier are merged. Newspaper/Academy candidate retains their source. Corrected exact music-label assertions (`Select: Music ON/OFF`) in the atlas and combat checks. The 64-bank quest comparison failures were real bank-22 overlap: compact newspaper table 20×480 bytes now resides in bank 25 behind a banked upload, which is linked only for the 32/64-bank profiles. Four affected historical quest workflows explicitly watch compact art changes. Production full catalog is unchanged. Native build, bank fit, output/timing and final release acceptance still require fresh verification.


Market integration follow-up: the optional profit renderer shares bank 25 with the second approach vista (12,925 bytes used, only 3,459 tail bytes in the tested full-profile market ROM). Compact newspaper art would overrun that bank in the historical 32/64-bank profiles. Relocate only its existing banked uploader and 9,600-byte table to bank 26, which uses 5,708 bytes for the third vista in the tested production map. Estimated 1,076 bytes before uploader overhead; require fresh compact native link/test evidence. Full-profile code and catalog remain unchanged. The maximal 64-bank quest comparison now explicitly watches the market and affected vista code/art so changes cannot silently reintroduce this collision.

## Orbital shipyard (#188)

The approved B layout pairs a 64×96 dry dock with the owned hull, exact readouts and three 86-pixel meters. The optional sixth action still requires an active crew contract. Both service quotes are resident for cursor moves and refreshed together after a payment. No transaction, save or control changes. Native capture review and physical Chromatic checks remain open.

## Legacy survey navigation (#444, achievement review only)

Accepted legacy surveys appear in the Quest Log, track list and route charts. Reaching the survey port switches the objective to the report origin. The marker clears on filing. The objective comes from the saved assignment and requires no additional SRAM.

## Save failure feedback (#446)

Both builds propagate encoding and commit header errors to the controller. A retries the same checkpoint. B dismisses the error without leaving the current screen. Save-and-exit reaches the title and plays the save cue only on success. The writer checks the marker, version, size, sequence and stored CRC value after publishing. This does not test long-term battery retention.
