# Native screen and control coverage

This is the source, interaction and evidence inventory for the ordinary full-size
cartridge and the integrated `ACHIEVEMENT_REVIEW=1` cartridge. It supersedes the
historical **53-family visual pass**. That pass counted compositions at an older
revision; it did not prove that every current text, action or save state had been
audited. There is no percentage-of-screens acceptance claim here.

The current ordinary production configuration has **43 controller page IDs**;
the integrated configuration adds **five**, for **48**. The 42 ordinary IDs in
[`main_screen.h`](../src/main_screen.h), plus `PAGE_MOON_FINALE=47` in
[`main.c`](../src/main.c)/[`main_render.c`](../src/main_render.c), give the ordinary
count. The five `ST_ACHIEVEMENT_REVIEW` definitions give the integrated increment.
The gaps in the numeric IDs are not screens. Modal browsers, loading, notices,
illustrations and alternate panels are listed below under their real owners,
not counted as extra controller pages. Hulls, portraits, eight port technologies,
quest stories, repeated lesson stages and selection states are variants.

This inventory incorporates the focused fixes through [#520](https://github.com/jjoshua2/starport-trader-gbc/pull/520)
(base `0f3a1d43a9e0c0023cb25fddcec09ed5a4584c91`), the Navigator and Academy
reconciliation in #473/#475, and the Local save-warning contrast fix #521.
A file reference establishes ownership; a test reference establishes only the
states that test exercises. **The final candidate's source SHA, ROM hash, clock
profile, captures and successful run must agree.** Historical screenshots or a
source audit are not substitutes for that record.

## Page crosswalk

These groups cover every page definition exactly once. A family can own more
than one page, and one page can contain several nested compositions.

| Area | Ordinary controller IDs and names (`PAGE_` prefix) | Count |
| --- | --- | ---: |
| Opening / identity | 0 TITLE; 13 SETUP; 20 RESTART; 39 NAME; 41 SLOT_SELECT | 5 |
| Port / objectives | 1 HUB; 30 PORT_REPORT; 33 SPECIAL; 34 QUEST_LOG; 35 NEWS; 46 TRACK | 6 |
| Navigator | 4 MAP; 5 WARP; 37 AVERAGE | 3 |
| Commerce / finance | 2 MARKET; 3 TRADE; 16 BANK; 21 COVERAGE; 43 BANK_AMOUNT | 5 |
| Shipyard / service | 6 SHIP; 7 SHIP_LIST; 8 SHIP_CONFIRM; 9 GEAR_LIST; 10 GEAR_CONFIRM; 11 GEAR_SELL; 12 GEAR_SELL_CONFIRM; 42 EQUIPMENT_OVERVIEW; 44 SERVICE; 45 SERVICE_TIP | 10 |
| Personnel | 32 CREW; 36 ROSTER | 2 |
| Encounters | 14 ENCOUNTER | 1 |
| Career / results | 15 ENDING; 17 CAREER; 18 RETIRE; 19 RANKINGS; 40 STATS; 47 MOON_FINALE; 53 LIFETIME; 54 RESULT_UNSAVED; 55 RESULT_DISCARD | 9 |
| Settings / teaching | 31 FLIGHT_HELP; 38 FLIGHT_OPTIONS | 2 |
| **Ordinary total** | | **43** |
| **Integrated-only pages** | 48 LEGACY; 49 NG_RANKINGS; 50 BONUS_CONFIRM; 51 CHALLENGE_CONFIRM; 52 LEVEL_GUIDE | **5** |
| **Integrated total** | Ordinary pages plus integrated-only pages | **48** |

Non-page ownership is explicit: `st_main_title_menu` selects the Career Menu;
`captain_name_ui.c` selects generated/custom names; `st_main_map_local` and
`st_main_jump_mode` select map views; `st_main_market_profit` and
`st_main_ship_details` select alternate data panels. `flight_help.c` owns its
lesson/credits modes, `flight_practice.c` the drill controller,
`combat_options_ui.c` its modal controller, `save_prompt.c` its retry loop, and
`achievement_browser_gb.c` the integrated browser. `genesis.c`, cinematic
arrival/ending code and `achievement_notice_gb.c` own the transient layouts.

## Presentation contracts used in the inventory

All dimensions below are **native 160×144**, with a **20×18** console grid.
The following contracts apply to every row that names them; the row then records
its deliberate exceptions. They describe intended presentation, not an assertion
that every string combination has been photographed.

| Contract | Font, capitalization, controls, alignment and contrast |
| --- | --- |
| **D20 — instrument / menu** | Thin canonical body glyphs; medium only for explicit structural headings (`st_console_heading`, emphasis/story helpers), never as a replacement for numeric alignment. Uppercase page/mode headings and established status codes; proper-case names and sentence-case action labels. Text stays in columns 0–19 and rows 0–17; an inset reduces the remaining width. Labels align left, numbers use their renderer's fixed/right-aligned field, titles may center. Dark navy/light ivory is the default; information/focus teal, actual gain green, caution amber, loss/restriction red and known objective/victory gold. Wording, digits, arrows or shapes also communicate the state. |
| **C — circular actions** | Canonical filled 8×8 A/B caps, one blank cell before thin sentence-case text, A left and B right on row 17. Missing actions leave a blank span. `ui_controls.c` owns ordinary caps 95/96 only on pages that reserve them and an appropriate palette. Back navigates, Cancel rejects a proposal, Confirm commits the displayed proposal. A hidden prompt does not authorize a hidden action. The renderer and controller still independently enforce availability. |
| **N18 — framed narrative** | Thin body within the 18-cell interior (columns 1–18), explicit medium uppercase heading, original frame/art retained. Production precomposed quest scenes may instead own unframed 20-cell text rows; their catalog/generator defines those bounds. Do not overwrite a border, illustration, footer or a neighboring column. C applies where reserved; story-owned control strips preserve their own palette. |
| **P18 — bank hall** | Thin ledger body in columns 1–18 between the vault rails; medium branch/title only. Labels left, exact amounts right, including full 32-bit values. Inline circular A/B controls occupy the first interior cell on separate rows; dense `SEL` is intentional. Navy/ivory text, textual receipt plus debt/transaction accents. Detail dialogs use D20+C. |
| **M20 — Navigator** | Thin body, proper-case world names, explicit medium title only. Local proportional labels derive from the same canonical thin glyphs. Keep exact coordinate projection, selected route, tracked name, distance, fuel/fee, government and marker ownership. All 20-cell HUD/footer rows are bounded. White selection, technology hues, gold known objectives and shape/label differences reinforce one another. Caps must be chart-owned; never call the generic footer over Local's resident raster/font. |
| **ART — illustrated location / transition** | Original scene lettering and composited signs are deliberate exceptions to a universal footer. Keep the scene's authored weight/case, sparse placement, one-pixel outline where used and exact HUD fields. No new input, confirmation, hidden-state signal or art upload on cursor motion. Review static and reduced-motion alternatives separately from animation. |
| **ACH — integrated achievement skin** | Thin body and action labels; medium header, selected category/title and explicit progress/status spans are deliberate skin exceptions. Native category icons, check/locked/new marks and earned/locked wording accompany color. B Back is right-aligned, A Open/Info left-aligned only when applicable; the skin owns its cap/icon tiles and all eight palettes. List titles wrap within their 18-cell span; detail titles use their 16-cell span beside the badge; description rows use 20 cells. |

`Start`, `Select` and directions remain explicit text. Compact `SEL`, `L/R`,
`Up/Dn`, `R:Map`, market +/- legends and integrated setup `UD/LR` are retained
where the measured layout needs them. They are not a reason to shorten ordinary
prose. The illustrated title's prompt, Career Menu shortcut grid, dock signs,
bank inline controls, chart legends and the transient save-error footer are
explicit exceptions to an otherwise shared row-17 footer. See
[ART_DIRECTION.md](ART_DIRECTION.md) for tile/palette ownership and current port
controls. Hardware color readability remains a separate review.

## Ordinary families, nested layouts and action states

Evidence keys resolve to scripts, output directories and named captures in the
last section. `main.c` owns page input unless another controller is named.

### Opening and identity

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Illustrated title / Career Menu — TITLE; `title_art.c`, `main_render.c` | ART splash: native logo/prompt and selected SLOT. D20 Career Menu: medium heading, thin shortcut grid, full 20-cell captain name, slot/status on distinct rows, inset controls and literal uppercase shortcuts. Save-unreadable text is a danger state, not a blank slot. | Splash A/Start starts, resumes or opens the result according to slot status; Select opens the menu. Menu A resumes/views only a valid saved state; Start requests new, Select setup, Up slots, Down records, Right How to play, B sound, Left splash. Empty/failed resume must not retain a stale captain name. Replacement still requires its separate confirmation. | OPEN; TITLE |
| Commander allocation — SETUP; `commander_setup.c` | D20+C; ordinary sunrise/helmet art with thin skills, fixed gauges, name below art, explicit unspent/ready status. Integrated setup is the existing compact allocation/rule layout, not a second ordinary family. | Up/Down selects, Left/Right edits, Select opens name or integrated level guide. Ordinary A launch hint absent until all 20 points assigned. Integrated requires at least 20 and routes optional unused points/scenarios through Review. B wins cancellation chords; Start cannot accept an unused-points/challenge confirmation. | OPEN; SETUP; NG |
| Captain registry / custom editor — NAME; `captain_name_ui.c` | D20+C, medium title. Generated mode has two five-name columns with distinct active-column/retained-choice accents and a centered preview. Custom mode has a 20-character line, caret and thin literal direction hints. Duplicate warning is textual/red. | A Accept, B Back from generated mode; Select Custom, Start Refresh. Custom Left/Right caret, Up/Down character, A Accept/B Cancel. Duplicate/empty handling remains the existing name-editor validation; cancellation does not create a career. | OPEN; SETUP |
| Four-career selector — SLOT_SELECT; `career_ui.c::st_draw_save_slots` | D20+C; centered medium heading; four three-row entries, full names and Day, distinct slot colors plus cursor/status text. | A Select changes selected player; B Back cancels. EMPTY, ACTIVE, RESULT and unreadable slot states remain distinguishable before resume/replacement. Selecting a slot is intentional persisted metadata, not a claim that all title browsing is zero-write. | OPEN; TITLE |
| Replace career — RESTART; `console_art.c::st_draw_replacement` | D20+C; registry art, centered medium title, inset warning, red irreversible text; rankings-kept line remains visible. | A Confirm (existing Start alias retained), B Cancel with Back priority. Old career/rankings persist until the replacement's first durable checkpoint; this page itself is not proof of publication. | SETUP; INITIAL |
| Galaxy creation — no page of its own; `genesis.c`, new-career path | ART; observatory/spiral with thin `Creating galaxy...` caption, no action footer. | Transient constructor; no early gameplay or false successful-save presentation. Failed first checkpoint goes to the initial retry overlay, not to the port. | OPEN `02-generating.png`; INITIAL |

### Port, newspaper and objectives

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Landed hub / arrival — HUB and arrival flag; `service_ui.c`, `hub_*`, `cinematic.c`, `arrival*` | ART; eight technology scenes, owned hull/nameplate, medium world/footer anchors, thin actual Day/Cargo/credits and condition gauges. B Local and hold-Start Title are integrated scene hints. Arrival uses its own caption/skip legend. | Six destinations, Up/Down+A, Left Market, Right Galaxy, B Local, Select Report. Tap Start saves; landed hold Start saves once then Title. Arrival can be skipped, not purchased; reduced motion preserves state. Bounty/maintenance notices are transient results, not additional screens or mandatory dismissals. | PORT; BOUNTY; OPEN `03-arrival.png`, `05-hub.png` |
| Port Report — PORT_REPORT; `port_ui.c` | D20+C; medium report/world identity, thin public government/tech/resource/status and activity descriptions, aligned counts, crest/gauges. Notices and debt have explicit priority/rows. | A Special only if an inspectable local event exists; that inspection remains allowed when its eventual Accept is blocked. Left Personnel, Right Quest Log, Up options, Down newspaper, B Back. Public risk/market-ban text is not a hidden remote-price forecast. | PORT; CAMPAIGN; SERVICE |
| Newspaper cover / paid pages — NEWS; `news_ui.c`, `news.c` input | D20+C with paper exception: dark ink on cream, centered medium masthead and medium paid headline rows; thin cover price/body and neutral navy/ivory footer. Word-wrapped 20-cell text, art/pagination retained. | Unpaid cover A Buy only with actual spendable credits, B Cancel; blocked cost visible immediately. Paid pages A Next/Close, B Back; previous-page shortcut where present. Paid rereading is free until travel. Integrated Select dispatch appears only when available. | NEWS; SERVICE `news-below/entry.png`, `news-paid/reread.png`; LEGACY |
| Campaign detail / outcomes — SPECIAL; `campaign_ui.c`, `event_art.c`, scene catalog/art renderers | N18 or catalog-owned production 20-cell scene, medium title/thin narrative; C keeps scene palette. Full original offer/reward text, actual warnings and outcome art are states, not 35 extra families. | A Accept only while the displayed offer is actionable; B Back. Completed/no-event details have no A. Four #486 preflights: Morgan laser free weapon slot, Jarek spare berth, Wild compatible berth/reactor/beam laser, medicine free bays. Port Report inspection remains valid; rejected A still explains refusal without consuming/spending/saving. Preserve other existing shield/gadget/cash refusals and moon-ending commit flow. | QUEST_ART; CAMPAIGN |
| Quest Log — QUEST_LOG; `quest_log_ui.c`, `quest_navigation.c` | D20+C with packed canonical thin text; medium title, four three-row illustrated cards/page. Titles/details retain full text in card spans; left distance/HERE, separate TRACKED label, deadline colors, page/count and compact R:Map. | Up/Down selects/pages; A Track/Untrack only for a revealed objective; Select destination picker; Right map only for selected reachable target; B caller. Empty/undisclosed card has no A/Right hint. Same-world objectives keep distinct identities; selecting another card does not silently untrack the first. Navigator temporary visit returns to the same card/page. | QUEST; IDENTITY; QUEST_NAV |
| Destination picker — TRACK; `galaxy_render.c::st_draw_tracking`, tracking input | D20+C; medium centered heading, thin known-objective list above observatory, aligned selection marker; 20-cell rows. | Up/Down, A Select, B Cancel; no directional bearing / known destinations use existing list choices. Shared world appears once; reselecting it preserves current objective identity. Partial cursor update must not redraw art or write a save. | TRACK; IDENTITY |

### Navigation and commerce

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Galaxy / Tech / Local maps — MAP; `galaxy_render.c`, `local_chart.c`, map helpers | M20. Galaxy/Tech/singularity selection uses C; integrated Explore is another mode of the same family. Local owns caps 225/226: A at0, Route2–6, Up/Dn8–12, B14, Back16–19. Full tracked world after `T: ` is separate from right-aligned distance; selected route/footer remains independent. | A Route opens review, never departs. No reachable route: no A, readable actual recovery guidance, B Back. B returns Port or originating Quest Log. Start switches Local/Galaxy except singularity; Select cycles existing views; directions retain actual reachable/quest/ten-step rules. Prepared, early-entry and cursor paths preserve resident fonts, signed tile addressing, caches and response budgets. | MAP; NAV_CONTROLS; DEPARTURE; TRACKED |
| Route review / warp confirmation — WARP; `voyage_ui.c` | D20+C on destination art; thin exact target/tech, public Police/Pirates base and scenario modifiers, carried cargo market bans, fuel, fees, interest/debt, cash and warnings. Medium structural title only. 20-cell bounded rows; warnings use text and caution/danger. | A Warp/Jump only when valid; explicit Leave Wild proposal when applicable; blocked A absent with actual reason/recovery hint. B Back restores originating view. Select Average Prices unless a critical combined warning occupies the hint; existing input remains. Ordinary review is the confirmation; no added page or predicted outcome. | MAP; VOYAGE; DEPARTURE; NAV_CONTROLS |
| Average Prices / comparison — AVERAGE; `galaxy_render.c` | D20+C; medium PRICE COMPARISON, ten thin commodity rows with fixed price/difference columns and explicit `(est.)`; actual below-average star, no color-only recommendation. | Up/Down browses map-eligible destinations, retaining comparison mode. A Compare or Left/Right toggles average/difference; B returns review for displayed destination. Target change clears target-specific warning; mode-only change does not. Estimates are not guaranteed remote sale quotes. | AVERAGE; MAP; ACADEMY |
| Market buy / sell / profit — MARKET; `market_profit_ui.c`, `trade_render.c` | D20+C; medium Market/world anchors, ten icons/rows, right-aligned price/stock/owned or signed P/L per unit. Thin body and explicit local-event `!`, credit-cap `*`, focus arrow. Compact `SEL:Dump Hold:Profit/Prices` is intentional. | A Buy/Sell only for selected available transaction; reason shown for stock, debt, funds, hold/reserve or missing quote. Left/Right tabs, tap Select sell/dump, held Select profit/prices as applicable, B Back. Profit is historical basis at the displayed local quote. No forecast or automatic trade. | MARKET; QUANTITY; OPEN blocked-market captures |
| Quantity / orbital quantity — TRADE; `trade_dialog_ui.c`, `main.c` | D20+C; medium action/good, 32×32 portrait and gutter, right-aligned live quantities/total/basis/profit. `Jettison: Crystals`, `Stock`/`Free` at maximum widths are deliberate compact labels. All warnings and +/- controls fit 20 cells. | Up/Down +/-1, Left/Right +/-5, Select Max/1; A actual Buy/Sell/Dump/Jettison/Take, B Cancel. With zero quantity/limit, A absent and a deliberate A does not advance/decline/save; B retains the existing deliberate orbital cancellation/decline. Port/orbital modes share this layout, not their transaction rules. | QUANTITY; ORBITAL |
| Bank hall — BANK; `bank_ui.c`, `finance_art.c` | P18; branch/world and vault retained, Credits/Debt/Limit right-aligned, exact debt/receipt text. Inline A +500 and Select -500 are shortcuts, not a guaranteed loan/payment. | A borrow up to500, Select repay up to500; Up/Down exact amount editor only if there is a legal limit; Right Coverage, B Back, Start Save. Failed shortcuts show the existing refusal; zero debt/limit does not create a transaction. | BANK; DEPARTURE; OPEN |
| Loan / repayment amount — BANK_AMOUNT; `bank_ui.c` | D20+C, medium title, vault panel, distinct maximum/proposal/step fields, thin numeric body, compact SEL Max/zero. | Up/Down changes amount by step, Left/Right step, Select maximum/zero; A Confirm applies current clamped amount and returns, B Cancel. Confirming zero returns without a financial mutation; it is not an unavailable purchase. | BANK; OPEN `release-bank-borrow.png`, `release-bank-repay.png`; CANCEL |
| Escape pod / policy — COVERAGE; `bank_ui.c` | D20+C; medium title, capsule, thin READY/NONE/ACTIVE/OFF, exact cost/premium/fees, recovery terms and explicit cargo loss. | A Install pod only if technology/cash/reserve permits, otherwise immediate reason and no A. With a pod, A Insure/End policy; B Back. Actual refused A preserves state. Rescue is a later encounter outcome, not a purchase confirmation. | BANK; SERVICE; RECOVERY |

### Shipyard and personnel

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Shipyard menu — SHIP; `service_ui.c` | D20+C with hangar art, thin actual hull/cash/service quote, fixed selection rows and condition colors. | A Select performs the selected service or opens ships/gear/retained-contracts; Select fitted overview, Right Service, B Back. Quotes/refusals remain visible; menu and detail service rules agree. Retained Crew entry is conditional. | SHIP; SERVICE; DEPARTURE |
| Ship showroom / comparison / trade review — SHIP_LIST, SHIP_CONFIRM; `shipyard_ui.c`, `ship_showcase.c` | ART+D20+C: full hull illustration; thin fixed CARGO/FUEL/HULL specs or base deltas; centered medium title; right-aligned exact Cost/Refund/Cash/After. Confirmation L/R has its own header space. Specific Morgan laser/Lightning shield/Fuel compactor names, counts/KEEP/SELL/NO SLOT and cargo/other-gear sale row coexist. | Up/Down hulls, Select comparison; A Trade reviews eligible different hull, then A Confirm commits; B Back/Cancel retains hull/panel. Blocked/cash/debt/local-tech/current-hull states hide commit. L/R rare transfers preserve KEEP/SELL, partial/no-fit and forced sale; zero refund and credit cap retain exact amounts. No additional confirmation page. | SHIP; SHIP_TRADE; TRANSFER |
| Installed equipment — EQUIPMENT_OVERVIEW; `career_ui.c::st_draw_installed_gear` | D20+C; medium title, thin full original equipment names, fitted/physical counts right-aligned, nine physical slots, exact charge/hull/fuel. Unavailable slots muted; usable empty slots normal contrast. | Read-only; B Back returns to originating Buy/Sell/Shipyard selection. No phantom purchase or removal action for empty/unavailable slots. | EQUIPMENT; CANCEL |
| Equipment catalog / purchase — GEAR_LIST, GEAR_CONFIRM; `equipment_ui.c`, `equipment_navigation.c` | D20+C, thin catalog/type/name/effect, 32×32 portrait, right-aligned price/cash/after/free slots; medium structural heading. Category tabs and index separate from warning/action. | Browse category/item; Select fitted overview. A Select then Confirm only if available; B Back/Cancel. Full category with sellable fitted gear offers A Manage into corresponding Sell category, retaining desired purchase on return; both sale and later purchase retain separate confirmations and restrictions. | EQUIPMENT; MANAGE; CANCEL |
| Fitted sale / sale review — GEAR_SELL, GEAR_SELL_CONFIRM; same owners | D20+C; exact fitted item, charge/effect, refund/after cash; empty/unavailable portraits and status labels remain distinct. | A Select then Confirm on sellable item, B Back/Cancel; unavailable/empty slot has no A. Extra cargo-bay sale cannot overfill hold. Manage return preserves purchase category/item even through fitted overview. | EQUIPMENT; MANAGE; CANCEL |
| Manual Service / result — SERVICE; `service_ui.c`, `service_quote.c` | D20+C; dock art, exact fuel/hull/cash and itemized affordable quote, selected fuel/repair/both, textual partial/complete result. Thin body, medium SERVICE SHIP only where renderer provides it. | A Confirm only when quote supplies fuel or repair; B Back without service. Full tank/hull or unaffordable work has immediate explanation; a sufficient recovery route is stated only when it actually exists. Both is fuel first; partial service is not described as sufficient departure unless true. | SERVICE; DEPARTURE; OPEN |
| Contextual Flight Tip — SERVICE_TIP; `service_tip_ui.c` | N18-style thin explanatory rows in the 20-cell console, illustration, explicit YES/NO focus, C Confirm/No. Normal-cost/cash-protection text remains visible. | Directions choose, A Confirm existing paid-auto-service preference, B No. Never an automatic purchase just from seeing the tip; no repeated prompt after response. The setting remains accessible in Flight Options. | PORT; ACADEMY |
| Named personnel / dismissal — ROSTER; `mercenary_ui.c` | D20+C; medium title, distinct portrait/name, exact berth icons and current wages. Hireable candidate shows thin `Ship now>hire`, aligned two-digit current/resulting skills with `>` separator, gain accent only on real improvements, `Pay …cr/warp`. Aboard/blocked candidates explicitly use raw `Crew skills`/`Hire skills` and meters. | A Hire is immediate, no upfront charge or new confirmation. No local hire/full berth hides Hire and explains blocker. Available zero-cash hire remains legal. A on aboard crew opens existing Confirm/Cancel dismissal; empty berth has no A. Real effective skills include crew, equipment, difficulty, Jarek, retained contracts and caps. | PERSONNEL; SERVICE; SAVE_OVERLAY |
| Retained role contracts — CREW; `service_ui.c::st_draw_crew_contracts` | D20+C, thin skill/wages, fixed role/value columns, separate ABOARD/Vacant status and berth icons; role focus uses shape/text and palette. | Page is accessible only while an existing retained contract is present. A Dismiss only for occupied selected role; vacant role has no A; B Back. No new contract-hiring mechanic is implied. | PERSONNEL `saved-crew-contract.png`, `saved-crew-vacant-role.png` |

### Encounters, career and results

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Manual / automatic contact, negotiation, warnings, rare story and recovery — ENCOUNTER; `encounter_ui.c`, `encounter_session.c`, `rare_ui.c`, `battle_wide.c`, `cinematic.c` | D20+C / scene-owned orbit; medium contact heading, thin exact action/status/gauges and actual revealed feedback. Manual menu, wide automatic view, two-step warning, rare dialogue, wreck/boarding and rescue are nested states. Bounty result is a single bounded row, not a modal. | Selected action identity retained. Weaponless Attack/unaffordable Bribe shows reason/no A and preserves game/RNG on refusal. Offered A action, B Pass/Retreat, Select attack/auto shortcuts match controller; warning A actual action/B Cancel. Automatic B/other new key Stop does not issue retreat; Right temporary speed restores selected speed on release. No result before reveal. Positive bounty is actual capped payment; zero/ineligible/next-contact/service cases preserve higher-priority action guidance and subsequent expenses. | ENCOUNTER; ORBITAL; BOUNTY; RECOVERY |
| Career dossier / retirement proposal — CAREER, RETIRE; `career_ui.c` | D20+C; centered medium heading/name, crest, thin exact signed worth/cash/debt/record. Retirement uses separate caution/red irreversible lines. | A Retire opens Confirm/Cancel proposal, then A commits ending; B returns. Right Stats, Select quests; integrated Left achievements. No result/art/ranking success before durable checkpoint. | CAREER; TERMINAL; CANCEL |
| Commander Stats — STATS; `career_ui.c` | D20+C; medium centered title, thin BASE/SHIP columns, exact kills/record/reputation and signed/width boundaries; actual skill difference accent only. | Read-only, B Career, Right Lifetime. Crew/equipment effective values must agree with real hires and applied rules. | CAREER `layout-max-stats.png`; MERC_PREVIEW |
| Lifetime — LIFETIME; `lifetime_ui.c` | D20+C; thin uppercase heading/section labels, selected slot, values right-aligned through column18, column19 reserved for `+`. Signed profit has its own sign cell; wins/career totals separate. | No A; B/Left Stats. No saved results is explicit. #482 was disproved: 254→254, 255/256→255+ for difficulty count while aggregates retain254/255/256. Full uint32 voyages, uint16 ships and both int32 profit limits fit. Do not change the working digit loop. | LIFETIME; LEGACY `legacy-lifetime.png` |
| Classic rankings — RANKINGS; `career_ui.c` | D20+C; medium title, three five-row records, centered full names, exact score percent/signed worth/difficulty/day. Moon gold, retirement neutral, defeat red plus explicit outcome. EMPTY has its own record text. | Ordinary A Done/B Title; integrated B Back, Right NG+, Select Achievements. Shared top three aggregate four players at display time; browsing does not save aggregate into a slot. | CAREER; NG; ACH |
| Settled result / retirement-defeat interlude — ENDING; `career_ui.c`, `ending_art.c`, `homecoming.c`, `fallout.c` | ART then D20+C; distinct retired/defeat/moon art, thin exact score/worth/name/credits/day/level, explicit medium result heading, bottom Start New game. Personal-best line and integrated notice are result variants. | Interlude A/B/Start skips existing animation; settled A Rankings, B Title, Start replacement flow. No duplicate finish, ranking or achievement count. Reduced motion/cold result goes directly to summary. Failed save must show unsaved-result family instead. | CAREER; TERMINAL; NG |
| Moon descent — MOON_FINALE; `moon_finale.c`, result controller | ART; full scene and native caption/skip treatment, no ordinary row-17 action footer forced onto art. | Enter only after victory save; A/B/Start skips, reduced motion and resumed result use summary. No precommit victory music/animation. | MOON; TERMINAL |
| Unsaved result / discard proposal — RESULT_UNSAVED, RESULT_DISCARD; `career_ui.c::st_draw_unsaved_result`, `save_prompt.c::st_result_key` | D20+C; neutral dossier, medium RESULT NOT SAVED / DISCARD RESULT?, inset thin explanation and explicit warning colors. No victory illustration, personal-best or ordinary-result controls. | Retry saves the same pending ending. Leave opens Discard/Back; Back returns to retry state, Discard goes Title without publishing provisional result. Continue uses last committed checkpoint if one exists. Back wins chords; other keys cannot accidentally commit/discard. | TERMINAL |

### Settings, teaching and non-page save overlay

| Family / pages and renderer owner | Presentation and nested layouts | Action, unavailable, empty and confirmation semantics | Evidence |
| --- | --- | --- | --- |
| Flight Controls — FLIGHT_HELP mode0; `flight_help.c` | D20+C; medium title, five pictograms, thin literal button functions, music/motion values; each 20-cell row has one unambiguous context. | A Toggle reduced motion, Select music, Right Lessons, Down Practice, Start Credits, B caller. Preference toggles can persist; simply opening/closing help is not a preference change. | ACADEMY; PORT |
| Five Academy lessons — same page, help modes1–5; `flight_help.c` | N18+C; original illustrations/badges, medium lesson title, twelve 18-cell narrative rows, thin Next/Done/Back and row3 Left/Right: Pages. The five titles are Plan a Trade, Trade & Travel, Combat Basics, Auto Combat, Save & Exit. | Read-only teaching matches real Route review versus Warp, average-price estimate/star meaning, actual encounter confirmations/auto controls and landed save/hold behavior. A/Right Next (A Done on the final lesson), Left previous, Down drill, B caller. Down remains taught on Controls and Save & Exit. The existing five lessons teach manual planning without adding a required tutorial step. | ACADEMY |
| Credits — same page, credits mode; `flight_help.c` | D20+C; medium CREDITS & LICENSE, thin centered original attribution/GPL copy and skyline, no wrapping at bottom. | B or Left returns through the existing help controller; no A action or gameplay action. | OPEN `release-credits.png`; ACADEMY |
| Isolated practice — same page, `st_practice_active`; `flight_practice.c` | D20+C and original drill art, stage-specific fixed fields. Port, market, quantity, route, warp, service, fit proposal, manual fight, auto running/stopped, save and done are stages, not extra controller IDs. Actual available action names, thin state/help rows; unavailable A blank. Ordinary heading SIMULATION - NO SAVE; integrated SIMULATED CAREER, with Only Flight School / uses real storage at entry and Save. | Real simulated controls, Cancel for pending quotes, Back for navigation and Exit where B leaves drill. Preserve one-round A, auto Stop/speed, held Start isolation. Ordinary drill/browsing/cancel never changes career/SRAM. Integrated first completed drill may publish only the selected player's Flight School token; success/failure/retry and replay semantics are specified below. | ACADEMY; TRAINING |
| Flight Options — FLIGHT_OPTIONS; `port_ui.c` | D20+C; medium title, thin setting labels, separate ON/OFF badges, fixed reserve digits, contextual help. `SEL:Opts`/`L/R:Medium` are compact Auto combat row exceptions. | Booleans A Toggle; Auto combat A Toggle and Left/Right speed, Select Combat Options; reserve Left/Right change, A Reset only if nonzero (zero hides A). B same caller. Partial focus/value updates preserve full-page output. | OPTIONS |
| Combat Options — modal from options; `combat_options_ui.c` | D20+C; medium title, thin preset/speed/threshold/stops, threshold bars with numeric meaning; Heavy hit explicitly maximum hull. Dense direction legend is intentional, not a different key meaning. | Up/Down selection; A/Left/Right apply existing setting action; B Back, Select relevant lesson. Cursor moves are partial, chord/release behavior retained. Teaching distinguishes temporary Right speed from Stop. | OPTIONS; ACADEMY |
| Active / first-checkpoint save retry — non-page modal; `save_prompt.c::retry_prompt` | D20 thin ASCII exception, exactly two full rows16/17; literal SAVE FAILED / A Retry B Back or NEW SAVE FAILED / A Retry B Title. Local uses existing readable INFO palette2; other pages their console palette0. Read saved VRAM bytes under the short interrupt-safe guard, restore both complete tile/attribute rows, preserve upper art/palettes/fonts. | Fresh/released A retries writer; B cancels active attempt or returns Title before initial publication. Held Start/chords cannot silently accept. Failed target copy may contain attempted bytes; old committed copy and neighboring careers remain recoverable. Initial retry reuses same generated captain/galaxy. | SAVE_OVERLAY; INITIAL; TERMINAL; AUTOSAVE |

## Integrated-only families and nested layouts

The ordinary cartridge does not expose these pages/controllers. Ordinary-family
variants above (bonus setup, Explore, legacy newspaper/quest entry, result notice)
are not counted again as new ordinary pages.

| Family / owner | Presentation | Action / state contract | Evidence |
| --- | --- | --- | --- |
| Legacy dispatch — LEGACY; `achievement_legacy_gb.c`, live legacy controller | D20+C; medium heading, thin full captain/fact/world names and bounded20-cell rows; remaining jumps/reward separated, expiry red/completion green with text. | No dispatch, unpaid story, survey/manifest offer, accepted travel/delivery, receipt/report, completed/expired are variants. Accept/Confirm only where real location/fuel/quest eligibility permits; otherwise reason and B Back. Return preserves newspaper/log origin. No reward for merely viewing a completed job. | LEGACY; IDENTITY; TRACKED |
| NG+ rankings — NG_RANKINGS; `achievement_rank_gb.c` | D20+C; thin uppercase heading, Selected player label, three five-row records, full name and score/budget/scenario/day; no ordinary cross-slot aggregation. | B Back only; EMPTY rows remain valid. Classic and NG+ outcomes, budgets and eligibility stay separate. | NG |
| Unused bonus points — BONUS_CONFIRM; `main_render.c`, `commander_setup.c` footer | D20+C; thin heading/body, exact Used/budget and unused count; caution and explicit Purist/optional future-points text. | A Continue only on a fresh A edge, B Edit; directions/Start do not confirm. Existing setup validation still applies; no silent forced bonus allocation. | NG; SETUP; INITIAL |
| Challenge briefing — CHALLENGE_CONFIRM; `achievement_brief.c` | ART+D20+C; thin centered uppercase scenario/title/tag, six inset prose rows (at most18cells), rank/level row and divider; original scenario art. | A Continue, B Edit. New/replay scenario distinction remains a preview until career creation; no discovered/unlocked state or game mutation just from looking. | NG |
| Difficulty / scenario guide — LEVEL_GUIDE; `achievement_brief.c` | Same briefing composition, thin uppercase heading, six inset18-cell explanation rows, explicit unlock tag/refill row. Locked level is readable, not selected or granted. | A Next/Right next, Left previous, B Back to unchanged allocation. | NG |
| Achievement categories — modal browser screen0; `achievement_browser_gb.c`, `achievement_ui.c`, `achievement_ui_gb.c` | ACH: trophy heading, earned fraction/bar, seven icon/category rows, right-aligned category counts. Selected-category medium weight is deliberate skin behavior. | A Open even if a category's chosen filter will be empty; B exits to caller. Up/Down selection; browsing does not acknowledge/publish rewards. | ACH |
| Achievement list — same controller screen1 | ACH: six two-row entries, 18-cell wrapped titles, separate earned/locked/new status, category/filter/page count. | Select Filter; Up/Down selection, Left/Right page; A Info only when a matching item exists, B categories. Empty filter explicitly says No matching goals with no A. Locked visible goals remain inspectable; hidden unearned names stay `???`. | ACH |
| Achievement detail — same controller screen2 | ACH: 3×3 badge beside16-cell wrapped title/status; 20-cell description and progress/eligibility rows. Hidden achievement uses concealed badge/text. | B list, **no A**. Display distinguishes current-career, lifetime, completed, no-active-career and still-eligible information without changing it. | ACH |
| Achievement notice — no page; `achievement_notice_gb.c` | ACH-derived three-row hub/result overlay; explicit trophy/New and title/count, gold readable text. Result uses its reserved trophy/body weight; restores caller header/art. | Appears only at safe landed/result boundaries, groups up to two, interrupts/restores cleanly and has no mandatory dismissal. Completed notice acknowledgement is profile bookkeeping and may be saved; it is not another gameplay transaction or ending. | ACH; NG; BOUNTY; SHIP_TRADE |

## Focused states and evidence boundaries

| Finding / preserved working behavior | Coverage to retain |
| --- | --- |
| #470/#471, merged #485 | Back priority on setup/results and complete Combat Options cursor output/latency, held/released keys and reentry; SETUP/OPTIONS. |
| #477, merged #487 | Neutral unsaved terminal result, explicit discard, exact Retry, no provisional ranking or victory scene/cue before successful publication; ordinary and integrated TERMINAL. |
| #478, merged #518 | Pod cash/technology/reserve, named-crew absence/full/passenger/contract berths, unpaid paper spendable cash and free paid rereading; SERVICE. |
| #480, merged #488 | New/replacement career not playable until first checkpoint; failed empty/active/completed/bonus cases, same generated game on retry and original slot on cancel/cold boot; INITIAL. |
| #481, merged #512 | Same-world mission identity, direct card tracking, destination deduplication and post-completion restoration, both integrated clocks; IDENTITY. |
| **#482 — closed false positive** | Historical native ordinary-codec verification on `b49f00edfb36d9733e6c04f7d97d9d16cc5c222e`: three victory boundaries, max voyages/ships and signed profit; unchanged 32 KiB SRAM and identical cold pixels. See [the complete issue evidence](https://github.com/jjoshua2/starport-trader-gbc/issues/482). This is numeric-width evidence, not a formatting fix or a claim that those boundary captures run in every integrated CI job. Host saturation remains tested. |
| #483, merged #492 | Real mapper-rejected Flight School token stores on empty/active slots; retry/cancel/chords, success cue once, idempotent replay/cold recovery. First success changes only selected bank's existing byte at `BANK-3`; career record/other players remain unchanged. Later legitimate career save may adopt the token into its CRC profile. TRAINING. |
| #484, merged #508 | Zero-quantity orbital A is disabled and stays; B deliberately cancels/declines. Full game/RNG and four-bank comparisons, ORBITAL. |
| #486, merged #518 | Four campaign preflight families, eligible and blocked entry, actual A refusal, sale-to-clear-slot recovery, exact accepted transaction, precomposed and fallback presentation; CAMPAIGN. |
| #472/#474, merged #518 | Empty/detail achievement A omission and actual Flight Options Toggle/Reset/zero-reserve controls; ACH/OPTIONS. |
| #490/#491/#509/#510, merged #513/#515/#517/#516 | Average Prices destination browsing, service/departure recovery, matching-category Manage, reachable selected-quest map and correct return; AVERAGE/DEPARTURE/MANAGE/QUEST_NAV. |
| #479/#489/#494, merged #519 | Contact availability/confirmations/auto cadence, public destination risk and carried bans, specific rare-transfer/cargo/other-equipment trade consequences; ENCOUNTER/VOYAGE/SHIP_TRADE/TRANSFER. |
| #511/#497/#495, merged #520 | Actual bounty/cap/next-contact/auto reveal, hire before→after effective stats and per-warp wage, full tracked names independent of route and stale/untracked restoration; BOUNTY/MERC_PREVIEW/TRACKED. |
| #473/#475 | Accurate Route versus Warp/Jump, safe Local caps/Back, and complete controls/lesson/drill terminology with truthful real-storage exception; NAV_CONTROLS/ACADEMY. |
| #521 — found by this inventory audit | Local active-save error inherited technology palette0 and rendered at about 1.60:1 contrast. Actual B→Local/hold-Start rejected-checkpoint reproduction; fix uses existing INFO2 without recoloring chart art. A second real portrait reproduction restored attribute 255 instead of 0 at (0,17); the per-column interrupt-safe read guard fixes the STAT-check/read race. SAVE_OVERLAY checks native masks/contrast, complete display restoration, retry and cold recovery on Local and personnel portrait. |

Passive browsing/cancellation checks compare complete live game/RNG and all four
SRAM banks where applicable. They do not relabel intentional slot selection,
settings, tracking checkpoints, successful transactions, completed achievements
or notice acknowledgement as zero-write operations. A deliberately rejected
save can alter the invalid target copy; preservation means the old committed
copy, profile/result accounting and other careers remain safe and cold-decodable.
Fault injection establishes software behavior, **not measured cartridge failure**.

## Evidence index and where captures live

Every path below is relative to the checkout or extracted CI artifact. `SMOKE`
means `build/smoke/`, collected by `starport-trader-emulator-screenshots` and
assembled into `starport-trader-visual-atlas` with `manifest.json` and
`review.html`. `scripts/verify_visual_evidence.py` verifies required image
presence/native dimensions/exact atlas cells and source/ROM association; it does
not audit every possible UI state or judge visual quality.

For focused production tests, the ordinary directory is shown. Integrated runs
use the corresponding `build/achievement-…/` directory in
`integrated-achievement-native-screens-double` and
`integrated-achievement-native-screens-loading-only`, unless a row explicitly
names `build/achievement-ui/`. A source/render fallback test or historical paired
benchmark is labeled as such; it is not substituted for the shipping cartridge.

| Key | Test(s) and named capture location / checked boundary |
| --- | --- |
| OPEN | `scripts/emulator_smoke.py`, `emulator_release_captures.py`, `emulator_ui_layout_test.py`; SMOKE `01-title.png`, `01b-commander-setup.png`, `02-generating.png`, `release-career-menu.png`, `release-captain-picker.png`, `release-custom-name.png`, `layout-four-full-slots.png`, `release-credits.png`, `release-manual-service.png`, `release-bank-borrow.png`, `release-bank-repay.png`, `release-market-{reserved,stock,unquoted,empty}.png`. |
| TITLE | `emulator_title_slots.py`; `build/production-title/` and integrated `build/achievement-title-slots/`: slot/captain, active/result/empty/failed-resume and direct-resume captures/summary. `emulator_title_art_review.py` supplies the separate paired `build/title-review/` art/motion comparison, not the production slot-capture directory. |
| SETUP | `emulator_ui_layout_test.py`, `emulator_setup_results_back.py`; SMOKE `commander-skill-gauges.png`, `commander-unspent-points.png`; `build/setup-results-back/` captures/summary for B/chords/setup and settled results. |
| PORT | `emulator_port_test.py`, dock/arrival native tests in `run-emulator-tests-parallel.sh`; SMOKE `port-report.png`, `dock-tech-0.png` … `dock-tech-7.png`, `arrival-tech-*-accent-*.png`, `service-tip-fuel.png`, `service-tip-repair.png`. |
| NEWS | `emulator_campaign_test.py`, `emulator_ui_layout_test.py`; SMOKE `port-newspaper-purchase.png`, `port-newspaper.png`, `layout-long-headline.png`; source/portrait catalog checks and intentional page-turn/reduced-motion behavior. |
| QUEST_ART | `emulator_production_quests.py`; `build/production-quests/` scene-named native captures and manifest on the actual ordinary production ROM, including offers/outcomes/refusals. The separate paired `emulator_quest_offers_review.py` work remains fallback/earlier comparison evidence, not another shipping family. |
| QUEST | `emulator_campaign_test.py`, `emulator_quest_pagination.py`; SMOKE `campaign-quest-page-1.png`, `campaign-quest-page-2.png`, `campaign-quest-{route-cues,here,wormhole}.png`; integrated `build/achievement-quest-pages/` includes long lists and rapid controller input. |
| IDENTITY | `emulator_quest_identity.py`; integrated `build/achievement-quest-identity/` on both clocks, actual card identities, destination duplicates and completion. The shared controller behavior is not counted as an extra ordinary-only capture run. |
| QUEST_NAV | `emulator_quest_navigator.py`; `build/quest-navigator/` / integrated equivalent, selected reachable/blocked/undisclosed cards and exact multi-page return. |
| TRACK | `emulator_tracking_response.py`, release captures; `build/tracking-response/` (integrated `build/achievement-tracking/`) complete cursor/held-key evidence; SMOKE `release-tracking.png`. |
| MAP | `emulator_market_map_test.py`, `emulator_local_chart_latency.py`, `emulator_local_partial.py`, resident-font/packet/cache checks; SMOKE `navigator-route-instrument.png`, `navigator-tech-eight-colors.png`, `navigator-local-{tracked,trading,selected-quest,out-of-range-quest,edge-quest,long-range}.png`, `09-warp-confirmation.png`. Exact maps/attributes/pixels, true coordinates, fuel/fee, glyphs, early/full/partial paths and response budgets remain distinct assertions. |
| NAV_CONTROLS | `emulator_navigator_controls.py`; `build/navigator-controls/{route/local,quest/quest-local,quest/quest-galaxy,no-route/empty-local,wormhole/wormhole-local,singularity/singularity}.png`; integrated `build/achievement-navigator-controls/` also includes `route/explore.png`. Route/Back/no-route row, all views and review/cancel behavior; native maps/attributes/pixels and existing latency limits. |
| AVERAGE | `emulator_average_browse.py`, `emulator_market_map_test.py`; `build/average-browse/` / integrated equivalent and SMOKE `destination-average-prices.png`; target cycling, estimated differences and warning preservation. |
| MARKET | `emulator_market_map_test.py`, `emulator_market_response.py`, `emulator_market_profit_review.py`; SMOKE `market-{commodity-icons,sell-color,crop-failure}.png`, `sale-{profit,loss}-color.png`; dedicated profit review `normal-sell.png`, `profit-water.png`, `profit-after-one-unit-sale.png`. Response tests include production profit-panel transitions. |
| QUANTITY | `emulator_ui_layout_test.py`, market/native trade regressions; SMOKE `market-dark-buy-quantity.png`, `layout-full-cargo.png`, `sale-profit-color.png`, `sale-loss-color.png`. `emulator_trade_panel_review.py` also runs on the ordinary production ROM through `run-emulator-tests-parallel.sh`, checking all good portraits, exact value geometry and contrast. |
| BANK | `emulator_bank_ui_test.py`, `emulator_ui_layout_test.py`, release captures; SMOKE `bank-color.png`, `coverage-color.png`, `bank-debt-block-guidance.png`, `layout-max-fees.png`, `bank-frolix-loan.png`, `bank-frolix-coverage.png`. |
| SERVICE | `emulator_service_availability.py`; `build/service-availability/{pod-below,pod-low-tech,hire-full,hire-none,news-below,news-paid}/entry.png`, corresponding accepted/refused/reopened/reread captures and full-state oracle; integrated equivalent. |
| CAMPAIGN | `emulator_campaign_availability.py`; `build/campaign-availability/{morgan-laser-no-slot,jarek-no-berth,wild-unarmed,wild-reactor,medicine-no-space}/entry.png`, `refused.png`, eligible/completed/cold captures; same script `--fallback` checks retained diagnostic rendering. |
| DEPARTURE | `emulator_departure_guidance.py`; `build/departure-guidance/` and integrated equivalent: six actual service/departure boundaries, recovery transactions and unchanged rules. |
| SHIP | `emulator_smoke.py`, `emulator_ui_layout_test.py`, `emulator_showroom_response.py`; SMOKE `05b-shipyard.png`, `05c-ships.png`, `05d-ship-details.png`, `05dd-confirm-ship.png`, `ship-quote-{clean,tribbles,debt}.png`; `build/showroom-response/` / integrated `build/achievement-showroom/` for complete response/art retention. |
| SHIP_TRADE | `emulator_ship_trade_disclosure.py`; `build/ship-trade-disclosure/{ordinary-empty,ordinary-cargo,mixed-keep,mixed-sell,no-fit,zero-refund}/committed-review.png`, real purchases/quotes/cold resume. |
| TRANSFER | `emulator_ship_transfer.py`; `build/ship-transfer/` / integrated equivalent, partial rare transfers, exact quote/Cancel and final loadout/cold resume. |
| EQUIPMENT | `emulator_crew_test.py`, `emulator_ui_layout_test.py`; SMOKE `installed-equipment.png`, `installed-equipment-starting.png`, `installed-equipment-low-charge.png`, `equipment-buy-comparison.png`, `equipment-sell-quote.png`, `layout-fitted-full.png`. |
| MANAGE | `emulator_equipment_manage.py`; `build/equipment-manage/` / integrated equivalent: full category, empty/blocked alternatives, sell/fitted-overview/return, independent sale and purchase confirmations. |
| PERSONNEL | `emulator_crew_test.py`; SMOKE `mercenary-hire.png`, `mercenary-empty-berth.png`, `mercenary-dismiss.png`, `mercenary-sosumi-identity.png`, `saved-crew-contract.png`, `saved-crew-vacant-role.png`. |
| MERC_PREVIEW | `emulator_mercenary_preview.py`; `build/mercenary-preview/{named,zero-cash,strong-crew,equipment-hard,impossible,bonus-cap,blocked,zeethibal}/hire-preview.png`, `stats-before.png`, actual hired/aboard/Stats/cold captures where available; both codec/clock configurations. |
| ENCOUNTER | `emulator_encounter_guidance.py`, existing combat/effects tests; `build/encounter-guidance/*-{entry,refused,confirm-*,accepted}.png`, `auto-{attack,retreat}.png` and stopped captures, exact refused-game/RNG/SRAM checks and cadence. SMOKE retains `combat-gauges.png` and motion/static impact captures. |
| BOUNTY | `emulator_bounty_feedback.py`; `build/bounty-feedback/` / integrated equivalent, scenario-named paid/ineligible/partial/zero/next-contact/service and auto result captures plus `summary.json`; exact received payment and reveal boundaries. |
| ORBITAL | `emulator_encounter_actions.py --orbital-only`; `build/orbital-confirm/` / integrated equivalent: quantity0/limit0, A stay, B deliberate decline and accepted/Save/cold paths. |
| RECOVERY | `emulator_recovery_test.py`, `emulator_defeat_test.py`; SMOKE `escape-pod-rescue.png`, `defeat-ending.png`, `14-combat-resume.png`; actual recovery costs/losses and checkpoints. |
| CAREER | `emulator_career_replay.py`, `emulator_ui_layout_test.py`, `emulator_defeat_test.py`; SMOKE `career-dossier.png`, `career-retirement-confirmation.png`, `layout-max-stats.png`, `rankings-full-width-color.png`, `career-full-retirement.png`, `career-full-moon-ending.png`, `defeat-ending.png`. |
| LIFETIME | `src/lifetime_ui.c`; `tests/test_career.c::test_lifetime`, `tests/test_achievement_sram.c::test_lifetime_replacement`; historical native numeric verification linked under #482 above. Current integrated visual/control example is `build/achievement-ui/legacy-lifetime.png`; do not describe the historical boundary run as a current integrated CI gate. |
| MOON | `emulator_moon_finale_review.py` paired art/motion review; production `emulator_career_replay.py` moon conclusion and TERMINAL's successful/failed publication paths. |
| ACADEMY | `emulator_flight_practice.py`, `emulator_academy_controls.py`; focused `build/academy-controls/` / `build/achievement-academy-controls/` captures `title-how-to-play.png`, `controls.png`, `lesson-1.png` … `lesson-5.png`, `real-route-review.png`, `real-average-prices.png`, `title-careers-*`/`live-career-*` ordinary practice stages and `empty-slot-*`/`live-career-*`/`durable-replay-*` integrated stages, `service-tips/` and `results.json`; SMOKE `flight-controls.png`, `guide-1.png` … `guide-5.png`, `academy-01-port.png` … stage-named captures including `academy-03-route.png`, `academy-09-done.png`. Full guide/drill art, row bounds, controllers and real-career/SRAM isolation; TRAINING supplies integrated exception/failure proof. |
| OPTIONS | `emulator_port_test.py`, `emulator_combat_options_response.py`; SMOKE `flight-options.png`, `flight-options-enabled.png`, `combat-options.png`; `build/combat-options-response/` / integrated `build/achievement-combat-options/` complete cursor/display and held/released controls. |
| CANCEL | `emulator_cancel_matrix.py`; ordinary/integrated landed transaction cancellation matrix with game/SRAM preservation. This behavioral gate is not a substitute for each family's capture. |
| TERMINAL | `emulator_terminal_save.py`; `build/terminal-save/{retirement,moon,defeat}-retry-unsaved.png`, `*-discard-discard-confirmation.png`, `*-retry-committed.png`; integrated adds moon-ng. |
| INITIAL | `emulator_initial_save.py`; `build/initial-save/{empty,active,completed}-retry-failed.png`, `*-cancel-cancelled-title.png`, `*-retry-committed.png`; integrated adds bonus and `bonus-retry-moon-committed.png`. |
| TRAINING | `emulator_training_save.py`; integrated only `build/achievement-training-save/{empty,active}-retry-failed.png`, `*-retry-saved.png`, `*-retry-silent-replay.png`, cold captures; mapper-store rejection and durable replay. |
| AUTOSAVE | `emulator_autosave_test.py` (both codecs with `--failure-only`), `emulator_interrupted_save.py`; existing idle/manual/save-and-exit failure handling, exact commit counts, native cold cut recovery and other-slot isolation. |
| SAVE_OVERLAY | `emulator_save_overlay.py ROM PLANNER --output DIR`; ordinary `build/save-overlay/{local,portrait}/{before,failed,restored,retried}.png` and summary; integrated `build/achievement-save-overlay/` on both clocks. Actual marker rejection, canonical font pixels, contrast ≥7, unchanged upper artwork, complete tile/attribute/pixel restoration, old/new-copy cold recovery and four populated careers. |
| LEGACY | `emulator_achievement_legacy.py`; `build/achievement-ui/legacy-{newspaper,accepted,report,filing,claimed,contract-offer,contract-delivery,contract-paid,contract-ending,lifetime}.png`; real survey/manifest lifecycle and selected-player persistence. |
| NG | `emulator_achievement_ng.py`; `build/achievement-ui/ng-{classic-rank,locked,optional,purist-confirm,bonus,rank,challenge-setup,challenge-brief,challenge-ranking,impossible-plus-brief,result-unlock,result-restored}.png`, plus `ng-guide-*.png` and `ng-rule-*.png`. |
| ACH | `emulator_achievement_integrated.py`, `emulator_achievement_ui.py`, `tests/test_achievement_ui.c`; production `build/achievement-ui/integrated-{empty-profile,earned-detail,live-career,trade-unlock,restored-port}.png`, `integrated-empty-profile-{all,unfinished,earned,new}{,-detail}.png` where a matching goal exists. Standalone UI-ROM tests supplement, not replace, production menu/skin/filter/detail assertions. |
| TRACKED | `emulator_tracked_names.py`; `build/tracked-names/*/{quest-log,galaxy,tech,local}.png`, untracked/stale and cursor variants; integrated adds naturally generated Omphalos/Courteney assignments. |
| CONTRAST | `emulator_focus_contrast.py` → `build/focus-contrast/`, plus exact pixels/attributes in family scripts. Checked native focus, warnings, portraits, ranking outcomes and hub signs; not a claim of physical display contrast or every palette cross-product. |

### Final-revision review

Use the successful final-head ordinary CI and both integrated clock jobs. The
ordinary `production-control-teaching` artifact contains Navigator, Academy and
save-overlay additions; integrated artifacts retain the corresponding
`achievement-…` directories. #518/#519/#520 artifact links in their PRs and the
[#476 history](https://github.com/jjoshua2/starport-trader-gbc/issues/476) explain
where the earlier focused coverage came from. They are historical evidence,
not authorization to mix old captures with a different ROM.

Review native images at 1× first. Match summary/manifest source and ROM hashes;
read the state assertion before describing a row as covered. Existing broad
regressions continue to cover unaffected families; this documentation change
does not rerun or claim a new complete art acceptance for every historical
image. The audit found the concrete Local save-warning defect #521 and added
its focused native test; no hypothetical defects were filed from bounded
strings, saturating counters or intentional compact legends.

Final cartridge selection, matching source distribution, physical color and
text readability, animation/reduced-motion review, writable-SRAM save/reboot and
power-cut procedures remain in [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) and
[CHROMATIC_TEST.md](CHROMATIC_TEST.md). Software inventory closure does not mark
those physical checks complete.
