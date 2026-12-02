# Art-first quest scene batch 1

Three opt-in 160×96 scenes: sealed crates in a loading bay, planetary invasion briefing and organic space monster at Acamar. All original offer words, requirement/reward/price, world sign and existing A/B preserved. A shared star divider uses a spare row; warnings take precedence. No additional gameplay information, save data, RNG, or input.

- SEALED CARGO: bank 35, 113 native patterns, 2960 bytes including native stride maps.
- ALIEN INVASION: bank 36, 113 native patterns, 2960 bytes including native stride maps.
- SPACE MONSTER: bank 37, 120 native patterns, 3072 bytes including native stride maps.

One editable generator emits all three headers; a compile-time specialized uploader keeps data pointers in the mapped bank and retains guarded GDMA and CPU fallback. Previous renderers unchanged. 12-frame gate and exact real-ROM tests required; no physical or emulator acceptance yet.
