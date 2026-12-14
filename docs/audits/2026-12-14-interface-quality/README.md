# Interface quality audit — December 14, 2026

## Result

The current game has a coherent shared body font and substantial authored artwork across its principal screens. This audit found specific remaining interaction, message, transition and composition gaps. They are recorded individually below so fixes can be reviewed against native evidence.

The most consequential visual finding is a visible intermediate-frame corruption during manual combat redraws and related cinematic handoffs. A settled screenshot and a passing completion-time check do not catch it. Other actionable findings concern unavailable quest actions, ambiguous financial refusals, empty states, two misleading messages and the older integrated career layouts.

This is a software/ROM review. It does not establish physical Chromatic display, audio or cartridge acceptance, and it does not claim exhaustive coverage of every possible save-state combination.

## Reproducible baseline

| Item | Value |
| --- | --- |
| Audited `main` | `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0` |
| Main tree | `87699ebefb9699098d60effe9f9daf5c6cd28dd7` |
| Production `src` tree | `d7841700e6f849b9621057c34027fbac819bcdb0` |
| Ordinary ROM SHA-256 | `64bacb48863a565b2a6040e726296fc693cca3422e857cbe44e250cf15704e40` |
| Integrated ROM SHA-256 | `1b70050f3fcc9d79a868812371a590c54e2f4f0bb9b7277603582bb9815e268c` |
| Clock used for new captures | Shipping double-speed |
| Native screen | 160 × 144 pixels |

The two ROMs were built from `e5c6cd0de2e00dae35675ef134693c9c464dbcf2`. Its production source and build inputs are identical to audited main; the intervening final-head follow-up changes only an emulator assertion. Existing reviewed source, ROM hashes and new-capture provenance are kept explicit rather than describing these as freshly rebuilt main binaries. The previous final-head PR checks and targeted overlay/teaching evidence belong to [PR #522](https://github.com/jjoshua2/starport-trader-gbc/pull/522).

No production code changed during this audit. The evidence branch contains reports, probes and captures.

## Findings

| Key | Finding | Kind / relative order |
| --- | --- | --- |
| cinematic-transitions | Manual combat and related cinematic handoffs expose old art tiles as font glyphs during redraw | Visual defect; fix first |
| quest-availability | Eight additional quest offers retain Accept when a known restriction prevents acceptance | Interaction defect |
| bank-feedback | Distinct loan/repayment blockers collapse into `NO FUNDS / LIMIT`, with unhelpful zero-amount states | Message / availability defect |
| pod-reserve | Pod purchase shows sufficient raw cash and “not enough credits” without disclosing reserved funds | Message defect |
| blank-name | Blank custom name advertises Accept and silently refuses it | Interaction / feedback defect |
| achievement-context | Title-context achievement detail says no active career while the selected slot has a resumable career | Message defect |
| market-footer | Main Market uses a literal A prompt apart from circular B, unlike its Profit and quantity views | Button consistency |
| empty-objectives | Empty Quest Log advertises movement and sends Select to an empty tracking picker | Empty-state usability |
| integrated-setup | Integrated commander setup and unused-points confirmation retain the older pale presentation | Visual improvement |
| legacy-dispatch | Legacy contracts lack the authored composition and field hierarchy of current quest/dossier screens | Visual improvement |
| ng-rankings | NG+ records lack Classic hierarchy; an actual loss uses neutral information styling instead of the established loss style | Visual / outcome consistency |
| moon-offer | Moon-sale screen retains the older generic event header, cropped illustration and unused lower space | Visual improvement |

All twelve findings are filed as [issues #523–534](issue-index.md). Each issue carries its reproduction, source anchors, native evidence and acceptance criteria. The evidence commit remains immutable; [the machine-readable issue index](issue-index.json) records the mapping.

## Coverage

The [current screen inventory](../../SCREEN_COVERAGE.md) defines **43 ordinary controller pages and 48 integrated pages**, plus nested compositions. Page counts are coverage organization, not a visual-acceptance percentage. The audit divided the complete inventory into these owned groups:

| Area | Ordinary IDs / count | Review coverage |
| --- | --- | --- |
| Opening and identity | Title, Setup, Restart, Name, Slot Select — 5 | Illustrated title and Career Menu, four slots and unreadable/result states, generated/custom names, allocation, replacement and initial checkpoint paths |
| Port and objectives | Hub, Port Report, Special, Quest Log, News, Track — 6 | All eight port technologies, government reports, arrivals, quest scene catalog and refusals, newspaper, populated/empty objective flow and picker |
| Navigator | Map, Warp, Average — 3 | Galaxy, Tech, Local, no-route, directed wormhole, singularity, integrated Explore, route/fee/risk review and price estimates |
| Commerce and finance | Market, Trade, Bank, Coverage, Bank Amount — 5 | Buy/Sell/Profit, quantity/dump and empty/refused states, bank quick/edited amounts, loan/cash limits, pod and insurance/reserve cases |
| Shipyard and service | Ship, Ship List/Confirm, Gear List/Confirm/Sell/Sell Confirm, Equipment Overview, Service, Service Tip — 10 | All purchasable hulls and comparison panels, equipment categories and Manage return, transfer consequences, service quotes and blocked/partial completion |
| Personnel | Crew, Roster — 2 | Offers, no room, passenger/named crew cases, actual before/after skill effects, hire/dismiss and integrated caps |
| Encounters | Encounter — 1 | Manual/auto actions, choices, confirmations, orbital trades, rare encounters, impacts, wrecks, escape pod and reduced motion; intermediate frames inspected |
| Career and results | Ending, Career, Retire, Rankings, Stats, Moon Finale, Lifetime, Result Unsaved/Discard — 9 | Signed/full-width values, three results, ranking contexts, retirement/defeat/moon animation, skip, failed result and recovery paths |
| Settings and teaching | Flight Help, Flight Options — 2 | Controls, five lessons, credits, ordinary/integrated drill, toggles/reserve actions and Combat Options; current production evidence from the just-completed #522 work is retained where reused |
| Integrated additions | Legacy, NG Rankings, Bonus Confirm, Challenge Confirm, Level Guide — 5 | Survey/courier contracts and their outcomes, optional/Purist points, rule cards and guides, Hard+/Impossible+ creation and rankings |
| Other nested states | No additional page count | Achievement categories/lists/details/filters and notices; creation/loading; save-warning overlays; motion and reduced-motion alternatives |

The domain reports distinguish fresh executions from reused evidence on identical production sources. The new scene sweep included 32 legal port samples, 17 government reports, 15 arrival tier/motif variants, all 35 quest scene definitions and 52 encounter-guidance cases. These are samples and authored variants, not additional page IDs.

### Font and readability checks

The direct cross-screen probe checked the exact 95 canonical body glyphs on 16 console/menu screens. All retained the canonical font, and the read-only journey preserved all four SRAM banks. On recognized body/heading glyph cells in those captures, the lowest measured rendered contrast was approximately **5.33:1** (the Market Sell heading). This measurement excludes composited scene lettering, packed text, unrecognized tile art and physical-screen characteristics. It is supporting evidence, not a universal accessibility or hardware certification.

The [shared-font report](reports/shared-fonts.json) summarizes recognized cells, source/ROM identity and decoded rows; [full cell measurements](reports/shared-font-cells.json.gz) are also retained. [Current menu reference](evidence/current-menu-reference.png) is a nearest-neighbor comparison of actual ROM captures.

### Motion review

Contiguous native frames, actual controller actions and raw tile/attribute samples establish the cinematic transition defect in both ordinary and integrated shipping ROMs. Automatic combat provides the working comparison. The ending probes also checked actual animation, A/B/Start skipping and unchanged post-commit SRAM during presentation. Existing reduced-motion behavior remains an acceptance constraint for fixes.

![Manual action before, during and after the corrupt redraw](evidence/manual-round-transition.png)

## Domain ledgers

- [Scenes, quests, combat and newspaper](scenes/report.md)
- [Commerce, personnel and navigation](commerce/audit-report.md)
- [Opening, career, teaching and integrated menus](career/AUDIT_REPORT.md)

This branch keeps selected screenshots, comparison sheets, decisive animation frames/GIFs and reports. Full local capture manifests retain every reviewed file’s identity; unarchived repeats are reproducible through the recorded capture scripts and existing repository suites. Reports explicitly distinguish source-reviewed variants from native captures.

## Evidence conventions

- Native PNGs originate from the real emulated cartridge at 160 × 144. Contact sheets identify enlargement; image scaling uses nearest-neighbor sampling.
- Screenshots establish a rendered state. Frame sequences establish movement and transients. Source inspection identifies ownership and intended rules.
- Probes that validate passive input compare the complete stored cartridge where specified. Successful transactions, intentional preferences, tracking checkpoints and achievement acknowledgements are not described as zero-write operations.
- Deliberate data screens can stay static. Proposed art improvements preserve the existing information and action count; they do not require decorative delay or an extra confirmation.
- The audit did not duplicate the 11 open Frontier expansion issues and found no open PR backlog at the baseline check.

## Running the two direct probes

From the repository root, with the project emulator dependencies available:

```sh
ST_TEST_ALWAYS_DOUBLE_SPEED=1 PYTHONPATH=scripts python docs/audits/2026-12-14-interface-quality/probe_shared_fonts.py build/ordinary.gbc build/career-replay-planner build/audit-fonts
ST_TEST_ALWAYS_DOUBLE_SPEED=1 PYTHONPATH=scripts python docs/audits/2026-12-14-interface-quality/probe_empty_objectives.py build/ordinary.gbc build/career-replay-planner build/audit-empty-objectives
```

Use a production-code-matched ROM and planner. The archived probe metadata intentionally names the audited baseline; a new implementation must record its own commit, ROM hash, captures and results.
