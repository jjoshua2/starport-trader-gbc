# V1 release gate

See [source-parity audit](V1_PARITY_AUDIT.md) for the evidence and remaining differences. The historical preview checklists do not supersede the current pre-v1 policy.

## Implemented and verified on main (through #77)
- [x] Original 120 systems, six wormholes, five difficulties, skill allocation, ten goods and seventeen governments.
- [x] Original tables and deterministic market/stock, map, fuel, travel, banking, ship, gear and score regression tests.
- [x] Original campaign branches implemented, including moon, Japori, Jarek, Wild, Gemulon, artifact, tribbles, reactor, Monster, Dragonfly, Scarab, experiment, Og, and six very rare contacts. Scenario tests cover quest success/failure and persistence; independent exhaustive source comparison remains open.
- [x] Source-derived patrol/inspection/bribe, pirate/trader AI, orbital trade, retreat/surrender/plunder, salvage, encounter warnings, opponent crew skills, in-flight repairs and rescue/insurance (#68–#77).
- [x] Native GBC chart, ship catalog, market icons, title/arrival scenes, dedicated special encounter art, audio/reduced motion.
- [x] Original newspaper headlines/mastheads and persisted scripted edition history (#67).
- [x] Dual-slot CRC SRAM, rankings, permanent ending history and reserved post-v1 bytes. Old preview saves are deliberately unsupported.
- [x] Controller-only fresh-career retirement, moon victory and defeat replays, including cold boot and ranking validation (#73); 120-seed state stress and save-corruption rollback.
- [x] GCC, Clang, original table checks, GBDK-2020 ROM/header/bank checks and PyBoy on the verified baseline.

## Remaining acceptance
- [ ] Merge and verify open commander name/statistics, flight preference and purchase-restriction changes; run combined CI at the final candidate commit.
- [ ] Close remaining source-level differences or record a justified v1 exception, including optional automation, exact news text and any outstanding quest edge cases. No new content or balance changes.
- [ ] Confirm all tests, including repeated career replacement and the complete ending replays, run on the final candidate schema; record ROM hash and corresponding source commit.
- [ ] Complete [physical Chromatic checklist](CHROMATIC_TEST.md), including battery SRAM cold boot and controls.
- [ ] Final GPL/source/asset review; freeze only the accepted v1 save marker, preserve reserved NG+ bytes, tag v1 and publish matching source and ROM.

Post-v1 issue #64 remains deferred. Do not use an arbitrary kill count or ranking position as an NG+ unlock. No new NG+ content is part of the v1 gate.
