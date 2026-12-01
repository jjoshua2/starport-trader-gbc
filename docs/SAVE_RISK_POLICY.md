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


## RAM-only speculative rounds and momentary speed override

No cartridge writes occur during ordinary in-flight rounds. To permit cancellation right up to the reveal boundary, reserve CGB WRAM bank 2 for a complete rollback image of the last visible STGame. Prepare exactly one next action in the normal live buffer, including its RNG changes, while keeping the screen, audio and authoritative save unchanged. A fixed-bank VBlank input latch catches short taps during synchronous preparation. Copy the full game in bounded assembly chunks with interrupts disabled only while bank 2 is mapped, restoring bank 1 before interrupts/stack access. The linker continues to use ordinary WRAM and the stack in banks 0/1; compile-time size guard ensures the snapshot fits. No SRAM staging, extra permanent save, migration, or second live game. On cancellation restore the complete previous game and consume the input. No speculative game-state reads for autosave or unrelated UI. On the last input sample before reveal, accept the hidden action once and publish its HUD; for a terminal action close the visible stop window before its durable write and full transition. No rollback of an already revealed outcome. Input is sampled at VBlank, not continuously at electrical sub-frame resolution.

Fast ~250 ms, Medium ~500 ms, Slow ~750 ms. Holding D-pad Right temporarily uses the Fast interval; release restores the saved preference, measured from the last reveal. Any other new button, including a chord with Right, cancels; no catch-up turns, no bypass of low hull, changed posture or confirmation pauses. First manual action is unchanged. Same-contact rounds preformat three numeric rows and reuse ship art. Ordinary mid-voyage power-off restores the last checkpoint by design. No change to RNG, damage, score, difficulty, schema 17 or family slots. Physical timing and WRAM banking require Chromatic verification. The full observable-only customizable pause settings remain in #147.

ROM regression tests measure cadence in all modes and during hold/release, check late and preparation-time cancellation with zero SRAM writes, compare the complete post-cancel saved payload to a host one-round reference, and check explicit save/resume and bank isolation.

## Observable combat settings

Only the last revealed round can trigger the configured hull, shield depletion or heavy hull loss pause. The private WRAM turn never changes the visible gauges or pause reasons before reveal. Holding Right cannot bypass them. A performs one selected action; SELECT/B retain opt-in repetition. A one-byte combat_options field persists independently of speed and reserved NG+ fields; pre-v1 version 17 rejects incompatible earlier records. No migration.

The interrupted-save emulator regression also prepares a valid pre-claim moon fixture in player 4, performs the actual claim, independently decodes permanent progress/legacy, and cold-boots the captured interrupted and committed records. All three populated non-selected banks remain unchanged. A retry from the interrupted checkpoint must award the victory exactly once. This supplements the full fresh-career moon replay; it does not substitute for it.
