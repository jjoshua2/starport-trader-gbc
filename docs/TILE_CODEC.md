# Native tile codec and upload policy

Use one format implementation across screens, not one codec per asset.

## Reusable components

* `scripts/tile_codec.mjs`: deterministic lossless byte-mask and whole-tile-mask packers. Both validate input, block alignment, exact decode and source consumption. Native 2bpp tiles are 16 bytes. Byte masks encode eight bytes per mask; tile masks encode four whole tiles per low-nibble mask. Tail tiles not fitting the whole-tile format may stay raw. Generated source remains the authority.
* `src/tile_codec.h`: select only required kernels with ST_TILE_CODEC_BYTES / ST_TILE_CODEC_FOUR / ST_TILE_CODEC_COPY, then include. The same source is compiled in the caller's ROM bank; pointers are ordinary near pointers, not banked far pointers. Byte decode accepts 0..255 eight-byte groups; four-tile decode emits 64 bytes. All return advanced source. Callers provide sufficient stack/WRAM output and keep the ROM/WRAM bank selected. No DMA, bank switching, interrupts changes, or VRAM writes in the codecs. The runtime trusts generated streams; don't pass unvalidated save or external data.
* Existing ending/showroom grouping still determines which dictionary tiles to upload. Their byte streams are unchanged. Wide battle raw remains the default; optional compressed builds and diagnostic probes use the same kernels. The upload policy remains separate from packing.

## Choose the fastest full-screen path

| Format | Best candidate |
| --- | --- |
| Raw + aligned direct ROM GDMA | Large frequently loaded art; no CPU staging if available and verified |
| Whole-tile masks | Sparse sprite frames; skip literal reads and clear entire blank tiles quickly |
| Byte masks | More compact art where individual bytes are often zero |
| Build-time tile dedup / native flips | Whenever exact output permits; can reduce actual VRAM traffic |
| Scene-use groups | Shared dictionaries; avoid uploading tiles the current scene cannot display |

The prior normal-speed probe on 5eb29ec measured 896-byte paired CPU upload 31.982 ms average / 32.715 ms max, staged DMA 16.113 / 20.508 ms, direct ROM DMA 7.812 / 16.113 ms. Tile masks reduced hull storage 4,480 to 2,794 B and staging 7.080 to 6.592 ms versus raw assembly copy. These are emulator probe results, not physical timing or automatic selection thresholds for all art.

Keep direct-DMA integration independent (#264). Caller owns VBK, VRAM range, transfer timing, alignment, source bank and safe fallback. Do not block gameplay input on decompression or add WRAM caches without evidence. For each migration verify generated data, actual linked bank capacity, native VRAM/pixels and complete screen entry at normal speed; retain existing stricter latency gates. No per-round battle reload. Do not force compression merely because it saves bytes in a 4 MiB ROM. No new saved fields.

The shared benchmark covers every byte mask, every four-tile mask, variable-length byte decode and source/output guards, real hull data and actual DMA comparisons. Keep full-game tests for ending/showroom visual correctness and responsiveness. Do not treat green diagnostics as physical cartridge approval.
