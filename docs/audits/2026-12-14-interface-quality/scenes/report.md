# Current-game scene quality audit

**Three confirmed findings:** two UI/rendering defects and one targeted composition upgrade. Source mapping covers the delegated port, arrival, encounter, campaign and newspaper families. This is a fresh software audit at `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`, not hardware acceptance.

## Provenance

- Worktree: `/workspace/scratch/a1f8739fcd72/starport-screen-inventory` (clean tracked source; no production edits).
- Ordinary ROM: `starport-trader-gbc/build/controls-ordinary.gbc`, SHA-256 `64bacb48863a565b2a6040e726296fc693cca3422e857cbe44e250cf15704e40`.
- Integrated ROM: `starport-navigation-controls/build/controls-integrated.gbc`, SHA-256 `1b70050f3fcc9d79a868812371a590c54e2f4f0bb9b7277603582bb9815e268c`.
- Native actions used real controls and current production-codec fixtures. No live game-state injection. Symbols/tile/attribute memory were read only.
- All paths below are relative to `/workspace/scratch/a1f8739fcd72/starport-screen-inventory/build/quality-scenes`. PNGs are native 160×144; contact sheets enlarge with nearest-neighbor sampling. `animation-index.json` indexes 13 contiguous native sequences; GIF frame delays preserve accumulated CGB VBlank timing at GIF’s 10ms granularity.

## Ranked findings

| ID | Priority / type | Result | Main evidence |
|---|---|---|---|
| SCENE-01 | P2 — Confirmed rendering defect | A manual Attack shows ASCII glyphs in place of the space mural, clears the scene, and reconstructs it before impact feedback. The problem also appears on the actual wreck/recovery paths and an arrival-to-contact handoff. | `motion/manual-attack/contact-sheet.png` |
| SCENE-02 | P2 — Confirmed availability/message inconsistency | Eight current offers display A Accept even when the actual transaction cannot succeed. Entry omits the specific current blocker; after A gives the refusal, Accept remains visible beside it. The four offers fixed in #486 are separate and remain completed work. | `sheets/blocked-offers-01.png` |
| SCENE-03 | P3 — Confirmed visual consistency/polish opportunity | The Moon-sale offer is the remaining older composition among the current story scenes. It keeps a generic SPECIAL EVENT heading plus a separate world row, a shorter eight-row scene, and open lower space. The same original Moon artwork is presented more fully on the Moon-claim scene; Jarek and Experiment show the established family framing and hierarchy. | `sheets/story-composition-01.png` |

### SCENE-01: transient cinematic glyph corruption

st_main_draw calls st_cinematic_clear before the replacement publication. The clear selects BG0 for every existing mural cell while the BG1 art tile IDs remain visible. Subsequent full clears and scene uploads span rendered frames. This is distinct from the in-place automatic-round reveal, which calls st_cinematic_round without reloading the backdrop.

The integrated proof is especially direct: on three rendered frames in each case, all 60 sampled old mural IDs still occupy rows 5–7 while their attributes select the console bank. `transitions/integrated/manual-attack/frames.json` and `manual-wreck/frames.json` record raw values. Both real transactions leave SRAM unchanged, as ordinary intermediate combat should.

Ordinary contiguous examples:

- `motion/manual-attack/frame-002.png` through `frame-006.png`, plus `sequence.gif` and `contact-sheet.png`.
- `motion/manual-wreck/`: blank/rebuild before the actual burst → scatter → debris.
- `motion/escape-pod-recovery/frame-006.png`: old mural rendered as glyphs before the Flea hub.
- `motion/arrival-advanced/handoff-contact-sheet.png`: mural publication frame004 and actual arrival→contact frames054–055 contain visible artifacts.
- `motion/automatic-retreat/` is the ongoing automatic-round comparison; entry/exit remains a separate layout publication.

Keep this as one issue tied to the shared ownership path, not one issue per symptom. Do not expand it to every scene transition without evidence.

### SCENE-02: eight remaining blocked offers

| Offer | Existing fixture | Required resource | Refusal |
|---|---|---|
| Moon sale | `--campaign-moon-poor` | 500000 spendable credits | Not enough credits |
| Skill increase | `--campaign-skill-poor` | 3000 spendable credits | Not enough credits |
| Erase record | `--campaign-record-poor` | 5000 spendable credits | Not enough credits |
| Sealed cargo | `--campaign-sealed-cargo-poor` | 1000 spendable credits | Not enough credits |
| Merchant Prince / tribbles | `--campaign-tribbles-poor` | 1000 spendable credits | Not enough credits |
| Morgan's reactor pickup | `--campaign-reactor-no-space` | 15 free cargo bays | Not enough free bays |
| Fuel compactor | `--campaign-compactor-no-slot` | Free gadget slot | No free gadget slot |
| Lightning shield | `--campaign-lightning-shield-no-slot` | Free shield slot | No free shield slot |

`blocked-offers/manifest.json` records each entry, actual refusal, repeated A and unchanged four-bank SRAM through B. The two `sheets/blocked-offers-*.png` sheets put entry/refusal side by side. Medicine, Jarek, Wild and Morgan laser from #486 are explicitly excluded.

### SCENE-03: older Moon-sale composition

`sheets/story-composition-01.png` compares Moon sale with the Moon claim, Jarek, Experiment, Dragonfly clue and Morgan laser. Moon sale retains the generic heading/world stack and its shorter original image; its own claim scene demonstrates fuller use of the same original landscape. Jarek and Experiment provide the clearest current family hierarchy. This is polish, with the transaction/price/controls preserved.

Full source anchors, reproduction and concrete acceptance criteria for all three are in `issue-drafts.json`. No issue has been posted by this agent.

## Coverage ledger

| Family / state | Evidence and actual review | Finding |
|---|---|---|
| Landed port T0 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-0.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T1 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-1.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T2 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-2.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T3 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-3.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T4 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-4.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T5 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-5.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T6 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-6.png`; `ports/manifest.json` | No additional confirmed gap |
| Landed port T7 | Distinct original technology silhouette, native labels/HUD/owned hull, six actions; cursor 2f, Report return 3f, cold resume 10f. All reachable government motif coverage is in the shared 32-sample manifest. `ports/tech-7.png`; `ports/manifest.json` | No additional confirmed gap |
| Port government reports / critical hull fire / repaired state | All 17 governments and legal motif cases, exact native plaque/attr checks; actual repair removes the critical fire. Art-integrated port legends are intentional. `ports/port-report-government-00.png ... -16.png`; `ports/tech-0-critical.png`; `ports/tech-0-repaired.png` | No additional confirmed gap |
| Arrival panorama / skip / timeout / handoff | 15 legal tier/motif samples cover all 8 technologies and the four authored architecture tiers. A/B/timeout preserve the same committed voyage. The ship flight is visible and purposeful. Scene publication/handoff has actual transient glyph corruption. `arrivals/build/smoke/arrival-tech-*-accent-*.png`; `arrivals/capture.log`; `motion/arrival-advanced/` | SCENE-01 |
| Manual encounter entry, selected action and two-step warnings | 52 total guidance/cadence cases: police/pirate/trader postures, armed/unarmed, customs, captains, Mantis, bottle, Marie, wreck/boarding, poor/exact/reserved bribes; exact prompts/refusals/cancel/accept/game and SRAM checks. Stable screens are readable. Manual round publication corrupts the mural transiently. `encounters/`; `encounters/results.json`; `sheets/encounters-01.png ... -09.png` | SCENE-01 |
| Orbital buy/sell, take/salvage, jettison, confirmations and refusals | Zero/below/exact/normal money and reactor variants; 10 exact confirm/back/chord routes plus the action matrix. Available quantity, actual price and cargo risk fit. No additional finding. `encounters/*quantity-*.png`; `encounter-outcomes/orbital/`; `encounter-outcomes/orbital/summary.json` | No additional confirmed gap |
| Police inspection, bribe, surrender/ransom, arrest/Wild/reactor and artifact loss | Native warning captures plus exact committed credits/cargo and cold-resume matrix. Costs, imprisonment and irreversible losses are disclosed before action. No additional finding. `encounter-outcomes/enc-warning-*.png`; `encounter-outcomes/capture.log` | No additional confirmed gap |
| Automatic battle / temporary boost / safety pauses / special-contact auto | 14/30/45-frame cadence, actual hold/release/stop, low-hull/shield-down/heavy-hit pauses, no private outcome publication. Normal automatic round reveals retain their scene. Entry/exit uses the broader transition path and is part of fix regression scope. `combat-motion/build/smoke/`; `combat-motion/capture.log`; `encounters/auto-*.png` | SCENE-01 |
| Manual/wide weapon volley, shield absorption and hull wear | Pulse/beam/military/Morgan distinction, observed return fire, enemy absorption, own shield cue and worn-hull tint; reduced motion uses static cues. OAM/scanline and actual-result checks passed. Visual feedback is purposeful; the defect is scene rebuilding around manual actions. `combat-motion/build/smoke/combat-style-*.png`; `combat-motion/build/smoke/combat-wide-*.png`; `combat-motion/build/smoke/combat-wear-*.png` | SCENE-01 |
| Wreck burst / scatter / debris / salvage / resume | Manual and auto actual kills, three debris silhouettes, normal and reduced motion; real salvage and cold resume retain settled debris. The three-phase effect reads clearly, but manual transition clears the scene before the burst. `combat-motion/build/smoke/combat-wreck-*.png`; `motion/manual-wreck/`; `motion/reduced-wreck/` | SCENE-01 |
| Rescue and defeat handoff | Actual fatal attack with/without pod; rescue returns to a bare Flea with text result, defeat uses the existing interlude/result. Recovery has the confirmed mural-to-hub glyph flash. These captures do not claim every insured/debt scenario was newly replayed. `motion/escape-pod-recovery/`; `motion/fatal-defeat/` | SCENE-01 |
| Rare ships / captain exchange / Marie / customs / tonic / Mantis / boss result | Original special art mappings and exact disclosures reviewed. Captains/Marie/customs/bottle/Mantis have fresh native entries or confirmations; three actual boss kills/results and cold resumes were rerun. Boss entry silhouettes were source-reviewed, not individually recaptured in this sweep. `encounters/ahab-*.png`; `encounters/conrad-*.png`; `encounters/huie-*.png` | No additional confirmed gap |
| All planetary quest offers, deliveries, warnings and rewards | All 35 production scene definitions and 54 native state images; world/name, exact narrative/quotes, 20-cell scenes, medium titles/thin body/caps, cancel/refusal and actual committed transactions. Four already-fixed #486 cases stay complete. Eight distinct remaining blocker predicates fail the prompt contract. `quests/manifest.json`; `quests/catalog/`; `quests/jarek/` | SCENE-02 |
| Moon sale / claim / final result | Sale/cancel/refusal, actual claim and exact saved ending/ranking verified. Sale has the older eight-row composition compared with current story family. The separate finale animation belongs to the career audit; this ledger does not newly sign it off. `quests/moon/offer.png`; `quests/moon/refusal.png`; `quests/catalog/moon-claim.png` | SCENE-02, SCENE-03 |
| Newspaper cover, purchase, paid pages, free reread, refusal and page turn | Six controller fixtures / 20 fresh native pages including long 20-character name and day65535; actual fee/auto-purchase/refusal/reread, printed type hierarchy and ≥7:1 body warning / ≥12:1 other native text checks. Three-stage A page-fold and static reduced alternative captured frame by frame. No additional finding. `news/manifest.json`; `sheets/news-01.png ... -04.png`; `motion/news-turn/` | No additional confirmed gap |
| Complete newspaper illustration catalog and text layout source audit | 158 identity mappings / all 316 cover/interior cuts visually inspected as explicitly labeled SOURCE ASSET DECODES, not live captures. 68 canned headlines fit at most four of five rows; 51 mastheads fit two rows at maximum world width. The 120 remote-world insets are source-generated variants, not 120 newly captured pages. `news-catalog-assets/catalog-1.png ... catalog-4.png`; `news-catalog-assets/source-audit.json` | No additional confirmed gap |
| Integrated Legacy newspaper clipping and standalone dispatch handoff | Reviewed the integrated actual newspaper clipping supplied by the career agent; readable printed content and conditional completed-job secondary action. Standalone Legacy offer/accepted/completed/expired/receipt layouts are owned by that agent, not duplicated here. `/workspace/scratch/a1f8739fcd72/starport-navigation-controls/build/quality-career/legacy/legacy-contract-news.png` | No additional confirmed gap |

## Review boundaries and decisions

- All eight landed-port identities, the 15 legal arrival samples, all 35 campaign definitions, the 52 encounter guidance/cadence cases, the full continuous-combat native suite, exact action/orbital outcomes, and newspaper state samples are current captures. Successful tests were followed by visual inspection; they were not treated as visual approval by themselves.
- All 316 newspaper art cuts were additionally inspected from current checked-in native tile assets. These source decodes are deliberately labeled and are not counted as live-ROM captures. The stable renderer/state samples have separate native evidence.
- The broad manual/wide combat effects already provide distinct weapon shots, shield absorption, hull wear and burst/scatter/debris. The confirmed animation problem is the visible redraw around them, not absence of effects. No blanket request for extra motion on tools or menus is proposed.
- Port T0–T6 simpler architecture and the four arrival tiers are intentional technology identities. The evidence does not justify replacing them wholesale. Moon sale is the concrete older composition with a direct same-subject family comparison.
- Root owns empty Quest Log / destination-picker secondary hints and cross-screen terminology. The career agent owns integrated menu/Legacy dispatch variants and the finale audit. Those are not duplicated here.
- Physical Chromatic appearance and listening remain outside this software audit. Per-seed gameplay combinations and every possible remote newspaper world inset were not exhaustively replayed; the complete family/asset mapping and the exact granularity above avoid implying otherwise.
