# CGB bank capability experiment

The game uses four 8 KiB SRAM banks; its development ROM now defaults to 4 MiB. This earlier 512 KiB diagnostic remains an independent test. This independent diagnostic tests a potential path to more ROM capacity and use of the six spare 4 KiB CGB WRAM banks. It is **not a Starport Trader game ROM** and is never linked into the release.

The diagnostic writes and rereads distinctive address/bank patterns in WRAM banks 2–7. Its naked foreground assembly disables interrupts before switching SVBK, avoids all stack accesses and calls while another bank is mapped, restores the previous bank before returning, and checks a bank-1 sentinel. It also exercises the shared production WRAM copy kernel for each selector 2–7, both directions, using 128-byte fixed-WRAM and stack-bank buffers, one-byte copies, bank-end writes, full-bank guard comparisons and a restored stack sentinel. It then executes two distinct banked functions in cartridge ROM banks 16 and 31 of an actual 512 KiB image. It never enables or writes cartridge SRAM; emulator verification checks all four banks.

Build with the pinned GBDK v4.6.0 toolchain:
```sh
mkdir -p build
"$GBDK_HOME/bin/lcc" -Wl-m -Wl-j -Wm-yC -Wm-ynSTMEMPROBE -Wm-yt0x1B -Wm-yo32 -Wm-ya4 -o build/memory-probe.gbc tests/memory_probe.c tests/memory_probe_rom16.c tests/memory_probe_rom31.c
python3 scripts/emulator_memory_probe.py build/memory-probe.gbc
```

## Physical gate

First verify the flash cartridge and programmer explicitly support MBC5, at least 512 KiB ROM and 32 KiB SRAM. Use a disposable test cartridge or back up the entire ROM and SRAM before programming; a programmer may erase SRAM independently of what the diagnostic executes. Never overwrite an unbacked family career. Follow the maker's programming instructions. Expected screen: WRAM 2-7: PASS; COPY 2-7: PASS; ROM 16,31: PASS; NO SRAM WRITES. Record the hardware/firmware, exact image SHA-256, result and raw SRAM before/after. A PyBoy pass is not evidence that a particular physical cartridge has 512 KiB capacity.

## Production follow-up

Do not select another WRAM bank from ordinary C while the stack lives in bank 1. A future scoped scratch kernel should use fixed-bank input/output or register-only operations, restore SVBK before any calls or stack access, and bound interrupt-off duration to avoid missed VBlank/audio. Benchmark against existing ordinary RAM; prefer no additional complexity unless measurable. No change to save format or physical hardware acceptance is authorized by this diagnostic alone. The owner's separate approval in #258 authorizes the larger development ROM; #259 tracks scoped scratch use.
