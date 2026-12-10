# Gameplay audio coverage

Presentation only: preserve original gameplay, RNG, checkpoint boundaries, save layout and separate music/master sound options. Never emit sound from controller-neutral rules or speculative auto-combat preparation.

## Existing base
Original title motif, dock/encounter loops, menu move/confirm/cancel, warp and shared attack/flee. Pulse 1 + wave 3 for music; pulse 2 for effects. Noise channel 4 is available. PR #390 expands scene coverage; its exact green head is included as a second parent here so the combined audio and bank budget are tested.

## Added action effects

| Event | Cue |
| --- | --- |
| Committed market/orbit trade, bank borrow/repay, salvage, boarding, bribe | Trade |
| Blocked trade/equipment/warp, invalid encounter | Denied |
| Manual fuel/repair/combined service | Service |
| Ship/equipment purchase, crew and coverage changes | Equipment |
| Manual newspaper purchase | Paper |
| Accepted quest/event and positive rare encounter | Quest |
| Failed quest acknowledgement, police fines/arrest, surrender, artifact loss, ransom, automatic safety stop | Alert |
| Attack attempt, flee attempt, revealed hull/shield damage | Combat, evade, hit or shield |
| Opponent defeated, player destroyed, escape pod rescue | Win, loss, rescue |
| End of animated approach; passive pass to next contact or port | Landing or contact |
| Manual save | Save |
| Jettison and dumping | Discard |

Result cues replace generic button beeps; one effects voice is intentional. Reduced-motion travel uses the warp cue without a second arrival cue. Idle autosaves and automatic service/news remain quiet. No audio for unpublished combat rounds or redraws.

## Remaining work / listening acceptance
- Flight Academy now uses the same navigation, transaction, warp, service, equipment, combat and simulated-save cues, with no writes to gameplay or SRAM.
- Achievement jingle when the achievement branch lands (not on base main at audit time).
- Consider hardware noise effects for laser/impact and continuous warp sequencing after bank and listening tests.
- Measure soundtrack cadence during blocking render/save/generation work: foreground loop advances audio once per sampled VBlank, so long work can stretch playback.
- Emulator tests check title/menu, settings, dock/encounter tracks and actual bank success, denial and manual save sound. Add scenario coverage for other effects and all endings.
- Listen on Chromatic speaker and headphones: distinctness, volume, fast combat, reduced motion, mute and resumed careers. Intended coverage is not listening acceptance.

## Bank placement
The controller bank (5) exceeded 16 KiB by about 300 bytes after the result cues. The renderer now lives in bank 31, which had 13,090 contiguous free bytes in the green soundtrack build. Shared transient UI fields stay in one instance in main.c; no save layout change or extra copy of STGame. The existing fatal bank-overlap check and all latency comparisons remain enabled. Combined ROM/latency verification pending.
