# Galaxy generation acceptance

A seed does not need to reproduce a pre-v1 map or Palm's RNG stream. The
entire generated galaxy remains serialized, so a resumed career must not
regenerate it. The relevant acceptance criteria are gameplay and speed.

- Retain 120 worlds, the same 150×110 map, the original minimum separation
  (squared distance >49), and a new world's attachment within 13 parsecs
  of an earlier world. Preserve the six directed wormhole anchors and ring.
  The resulting graph has a bidirectional physical backbone plus a directed
  wormhole cycle, so every world is reachable and returnable with tank 12.
- The starting Gnat has tank 14. Its selected starting port must have at least
  three outgoing routes including wormholes, and at least two direct
  destinations. Upgrades to 17–20 should open shortcuts rather than gate
  entire regions. The Flea has tank 20; the fuel compactor sets tank 18,
  not 20 or a bonus of 18.
- Retain all original government/technology pair probabilities conditional on
  being compatible. Do not alter commodity stock, price, encounter or quest
  formulas merely to speed generation.
- Compare an ensemble of new and reference maps rather than requiring exact
  seed parity. Audit distance bands <=12, 13–14, 15–17 and 18–20; mean
  shortest paths from the start at 14,17,18,20; starting choices; the joint
  market distribution; and timed quest shortest-path feasibility.
- Proposed statistical guardrails for 2,500 galaxies per generator:
  within 8% for average neighbor counts, hop counts and starting choices,
  4% joint market total-variation distance, 3% candidate-vs-uniform
  distance, 2% tech/government marginal distance, and 4 percentage points
  for timed-quest feasibility. Each candidate cell must also be within
  five estimated standard deviations (or 15%, whichever is larger) of
  its uniform target. The audit uses 500 distinct seeds across five
  difficulties, not 2,500 independent market draws.
  These are engineering comparison thresholds, not new gameplay rules.
- Verify same-build determinism, host and controller tests, save/reload,
  independent directed graph reachability, and actual startup latency.

`make test-generation-balance` compares against the previous generator
compiled with ST_GENERATION_REFERENCE (identical other game logic).
`make test-generation-latency` compares both ROMs with the same loading-only
turbo policy. No need to maintain exact cross-build map bytes for an
intentional generator change. Existing timed quests can have impossible
deadlines even under the previous generator; record and address that
separately rather than silently changing the deadlines.

Starting-port sampling may use a bounded uniform rejection loop followed by
reservoir fallback. The eligible set is unchanged; individual RNG outcomes
can differ. Temporary coordinate caches contain only the current world
coordinates and are discarded after generation. The diagnostic
`make test-startup-kernel-latency` keeps the old sampling/lookup paths.

Independent quest and crew placement streams may use the same byte-oriented
RNG as the main stream without consuming its state. Initial stock drift can be
sampled as one of 100 equally probable ordered pairs instead of two separate
ten-way draws; live-world restocks retain their established draw sequence. Both changes preserve the intended probabilities, not the old
seed outcomes. `make test-sub2-latency` retains the previous draw paths for A/B.
