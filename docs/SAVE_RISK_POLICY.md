# Career risk and persistence policy

Owner decision: permanent single-save careers; convenience saves must protect progress, not provide an undo of risky gameplay. Preserve original difficulty, rewards, escape pods, all four family slots, and the current schema.

## Original Palm behavior

The archived Space Trader 1.2.2 source (commit 64aec5d376679c0a9d1ca50f19af2951d33ea87c) saves on application exit (Src/Merchant.c AppStop, lines 743–747) and loads the active career at startup (AppStart, line 477). The docked menu also offers Snapshot (Src/AppHandleEvent.c lines 58–61). Entering Timewarp in the system search restores that snapshot only after confirming a scoring warning (Src/WarpFormEvent.c lines 702–724); GameLoaded is set and Src/Traveler.c EndOfGame lines 331–355 suppresses persistent high-score insertion. This differs from the port: there is no separate user-restorable snapshot.

## Policy

- New careers, voyage entry (including the first generated contact), completed arrivals, meaningful port milestones, quests, recovery/arrest and endings are immediately committed.
- Owner's latest clarification: retain intermediate manual and continuous combat, orbital trades, salvage, boarding, and jettison/plunder in the live WRAM game. Save at completed arrival (including arrest and rescue), final defeat, or explicit START; no per-round SRAM writes and no speculative save transactions. Power-off mid-voyage can restore the departure or last manual checkpoint. This is an intentional convenience trade-off, not a player-visible undo mechanic. No gameplay/RNG changes.
- Ordinary port trades/services retain the dirty-only five-second inactivity save. Manual START and exit-to-title flush pending changes. Idle browsing, rejected actions and proposed/cancelled confirmation quantities should not save (an orbital refusal that actually advances the route is an action).
- No manual restore-earlier-save UI. Continue is a normal resume, not cheating. Defeat is a durable ending, not a chance to load the backup; only genuine moon victories count toward future NG+.
- Retain the two CRC-protected records and atomic publication protocol. If power is cut during a write, the last valid record remains recoverable. This is not absolute anti-tamper protection; hard power cuts at just the right moment and external SRAM edits are outside the scope of v1.

## Verification

Controller autosave tests check no mid-round SRAM changes, cold resume from the last checkpoint, repeating an action with identical RNG result, explicit mid-battle save and exact resume. Continuous-combat tests measure Fast/Medium/Slow visible intervals, zero intermediate SRAM writes, consumed late interruption, manual save and reboot without automation. Boarding/plunder tests explicitly save before reboot. Existing full defeat, moon and four-career replay/corruption/interrupted-save tests must still pass. Measure ordinary port transaction latency separately from encounter commit time. Physical Chromatic verification remains outstanding.


## RAM-only round pacing (latest owner decision)

The original Palm application saved when it exited rather than after every shot. Our earlier speculative cartridge transaction was unnecessary for the single-player threat model. Keep one live STGame in WRAM and only execute an automatic action once the scheduled VBlank deadline arrives and no cancel input is pending. No unseen game state or alternate CRC record is created, so no rollback, spare game buffer, SRAM cloning or extra interrupt handler is needed. Preserve the last result until the next accepted action; subsequent continuing rounds update three numeric HUD rows and restart the existing animation rather than clearing the screen and reloading art.

Fast targets <=250 ms, Medium ~500 ms, Slow ~750 ms. Start-to-start scheduling uses GBDK's actual VBlank counter; a costly transition/overrun cannot trigger a burst of catch-up turns. Exact frame measurements are reported by emulator CI, and physical timing remains unverified. Speed is a per-career preference using two previously unused bits; old zero bits mean Medium, save layout stays at version 16. Only UI pacing and persistence frequency change, never combat RNG, damage, score or difficulty. #147 retains observable-only safety controls as follow-up. Normal Continue can restore a voyage checkpoint after an abrupt power-off; completed defeat and arrival remain durable before display.
