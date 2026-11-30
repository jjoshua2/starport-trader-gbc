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


## Round pacing

Use GBDK's VBlank ISR frame counter (`sys_time`) to time the entire accepted round including save and drawing, not just foreground loop ticks. Aim for 30 frames (502 ms) from action start to the next action, with a minimum 12 sampled frames (201 ms) after the complete result and stop prompt are drawn. Never skip an observation window to catch up. The frame counter's low byte is atomic on SM83. Keep normal CGB speed and check input every available frame; a button already released during synchronous work may not be seen, so the post-draw pause is mandatory. The current round is committed before its result, and stopping only prevents the following round. Adjustable speed and observable hull/shield/damage pauses are a separate workstream; no hidden enemy calculations or lookahead.
