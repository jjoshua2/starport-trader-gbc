# Career risk and persistence policy

Owner decision: permanent single-save careers; convenience saves must protect progress, not provide an undo of risky gameplay. Preserve original difficulty, rewards, escape pods, all four family slots, and the current schema.

## Original Palm behavior

The archived Space Trader 1.2.2 source (commit 64aec5d376679c0a9d1ca50f19af2951d33ea87c) saves on application exit (Src/Merchant.c AppStop, lines 743–747) and loads the active career at startup (AppStart, line 477). The docked menu also offers Snapshot (Src/AppHandleEvent.c lines 58–61). Entering Timewarp in the system search restores that snapshot only after confirming a scoring warning (Src/WarpFormEvent.c lines 702–724); GameLoaded is set and Src/Traveler.c EndOfGame lines 331–355 suppresses persistent high-score insertion. This differs from the port: there is no separate user-restorable snapshot.

## Policy

- New careers, voyage entry (including the first generated contact), completed arrivals, meaningful port milestones, quests, recovery/arrest and endings are immediately committed.
- Every accepted encounter action, including manual and continuous rounds, retreat, orbital trades, salvage, boarding, confiscation, surrender and jettison/plunder, commits the complete game before the result is drawn or another round begins. No gameplay/RNG changes.
- Ordinary port trades/services retain the dirty-only five-second inactivity save. Manual START and exit-to-title flush pending changes. Idle browsing, rejected actions and proposed/cancelled confirmation quantities should not save (an orbital refusal that actually advances the route is an action).
- No manual restore-earlier-save UI. Continue is a normal resume, not cheating. Defeat is a durable ending, not a chance to load the backup; only genuine moon victories count toward future NG+.
- Retain the two CRC-protected records and atomic publication protocol. If power is cut during a write, the last valid record remains recoverable. This is not absolute anti-tamper protection; hard power cuts at just the right moment and external SRAM edits are outside the scope of v1.

## Verification

The existing controller autosave test now powers off after a committed round without START, checking the exact latest CRC sequence, both hulls and round. The continuous-combat suite checks both manual and automatic round commits, interruption without extra writes, and reboot without restarting automation. Boarding/plunder tests reboot without explicit save. Existing full defeat, moon and four-career replay/corruption/interrupted-save tests must still pass. Measure ordinary port transaction latency separately from encounter commit time. Physical Chromatic verification remains outstanding.


## Staged round pacing (owner clarification)

Continuous combat is a two-phase transaction, not a rollback of a known outcome. The screen, audio, and authoritative CRC record represent the last revealed action. While it remains visible, simulate exactly one future action in-place and encode the complete game (including RNG, possible defeat, rankings and profile) into the inactive record. Its leading magic byte stays invalid. No candidate information or attack sound is published. On a button edge (including taps latched by a fixed-bank VBlank handler during synchronous work), discard the candidate, decode the last committed game and clone its CRC record to restore redundancy without incrementing the sequence. A cold boot during preparation also sees only the last authorized record. At the selected deadline, input wins, otherwise a single magic-byte write commits the candidate before any UI change. No future RNG inspection influences pause decisions. A completed defeat is never reversible.

Medium uses 32 VBlanks (~0.54s, including guard margin for the half-second observation window), Fast 24 (~0.40s, explicit opt-in), Slow 60 (~1.00s). For same-contact continuing rounds, prepare numeric HUD tiles in WRAM and update three rows at publication; reuse loaded ship art. Full transition/ending redraws happen only after commit. On an overrun wait for the next safe input sample; never skip visible rounds or run catch-up actions. Save schema 16 layout is unchanged: additive speed flags in formerly unused preference bits decode old zero bits as Medium. No extra STGame allocation, no NG+ bytes, no new RNG draw for presentation. During staging only the current record is valid, as during any normal alternating write; after a canceled turn both copies again contain that exact valid state. Physical timing and electrical power-cut behavior require cartridge testing.

Host tests check invisible staged defeat/score/legacy, byte-identical rollback and RNG, stale publish rejection and exact sequence advancement. PyBoy checks three speeds, short taps during staging, last-window cancellation, unchanged latest record during preparation, reset from unpublished CRC-complete candidate, exact repeated action, cold resume and independent banks. Exact measured cadence may differ by a frame due to scanout; report it rather than claim cycle-perfect timing.
