# Codex cartridge capability (physical results pending)

The approved production target is up to 4 MiB MBC5 ROM as needed, 32 KiB
persistent cartridge RAM, four family careers with two CRC copies each.
The game already uses four save banks. The development ROM now defaults
to 4 MiB, with optional smaller build sizes while the linked banks fit.
The current save format is unchanged; do not fill the ROM for its own sake. Standard
non-rumble MBC5 addresses up to 8 MiB ROM and 128 KiB SRAM, but the Codex
cartridge's actual SRAM, mapper and programmer support are unconfirmed.
See [GBDK banking](https://gbdk.org/docs/api/docs_rombanking_mbcs.html)
and [Pan Docs MBC5](https://gbdev.io/pandocs/MBC5.html).

## Standalone diagnostics, not the game

Download the `destructive-cartridge-probes-NOT-THE-GAME` artifact from the
successful cartridge-probe workflow. Verify its SHA256SUMS. These ROMs
are deliberately destructive when the write chords are used. **Use a
disposable writable MBC5 cartridge or back up the full existing ROM and
SRAM and verify the backup first.** Do not use an original game cartridge.
Follow the cartridge maker's programming instructions. The probe never
programs flash itself. Programming software may erase/initialize SRAM
even though the diagnostic's boot is read-only.

| File | ROM header | RAM header | Purpose |
| --- | ---: | ---: | --- |
| sram32.gbc | 32 KiB | 32 KiB | Four-bank production SRAM requirement |
| sram128.gbc | 32 KiB | 128 KiB | Optional full 16-selector investigation |
| rom4m-sram32.gbc | 4 MiB | 32 KiB | Read unique signatures in ROM banks 2–255 and verify four SRAM banks |

Start with sram32.gbc. A programmer may refuse a header describing more
RAM than the cartridge supports. A refusal is not a capacity measurement.
Run the optional 128 KiB probe only if the cartridge/programmer explicitly
supports attempting that header and MBC5 RAM selectors; it writes across
all sixteen selectors and can overwrite mirrored banks. Run the 4 MiB
probe only with an appropriate 4 MiB-capable programmer and cartridge.

1. Boot; note the initial masks. Boot never writes SRAM. The diagnostic
   may take several seconds to read or write all banks.
2. Release all buttons, then press A+START together. This fills every
   selected bank with a distinct address-dependent pattern, then reads
   every byte. Photograph the P1/P2 masks.
3. Turn off completely, wait a few seconds, then power on without holding
   buttons. The same masks must be present. Do not re-run the write
   before recording the cold result.
4. Press B+START together to write the complementary pattern. Repeat the
   immediate and cold checks. Each phase overwrites all selected SRAM.
5. On the 4 MiB image also require ROM 2-255: PASS on every boot. This
   verifies distinct signatures in every upper bank, not every ROM byte.
   If supported, full programmer ROM readback against SHA256SUMS provides
   stronger evidence.

For the four-bank image, require P1=000f/P2=0000 after phase 1, then
P1=0000/P2=000f after phase 2, both immediately and cold. For the sixteen-
bank image, ffff means all 16 selectors match; 000f, 00ff or 0001 can
indicate 4, 8 or 1 independently accessible banks respectively under
common mirroring behavior. Report the actual masks rather than asserting
capacity on irregular masks; missing banks, mapper mirroring, unsupported
writes and programmer/firmware behavior can all affect them. Passing the
four-bank build establishes four accessible independent banks under that
header, not the maximum physical SRAM. The second pattern exercises both
bit states; these checks are not an exhaustive electrical reliability test.

| Result to record | Observed |
| --- | --- |
| Cartridge model/revision, handheld and firmware | pending |
| Programmer/tool version, accepted ROM headers | pending |
| Exact diagnostic SHA-256 and source commit | pending |
| P1 immediate and cold masks | pending |
| P2 immediate and cold masks | pending |
| 4 MiB upper-bank signatures and optional readback | pending |

Restore backed-up contents or flash the game after the probe. Complete
[the production four-career hardware acceptance](CHROMATIC_TEST.md)
separately; the diagnostic is not a gameplay or interrupted-save test.
Do not post private save files. Emulator CI only verifies diagnostic logic,
not the real cartridge. If the Codex cannot provide four distinct
persistent banks, first consider another compatible writable cartridge
before reducing the family's save slots. Do not add speculative runtime
mapper detection or more save compression solely for an 8 KiB cartridge.
