# Lossless stock snapshot encoding (introduced in preview schema 15)

The game still keeps `STSystem.stock[10]` as uint16_t. No market rule, RNG draw, stock cap or galaxy reconstruction has been introduced.

## Why a byte alone is unsafe

Initial/restock quantity is at most 95: base at most 65, the rare-good difficulty adjustment never increases this bound, cheap-resource multiplication gives at most 86, and the final two 0..9 rolls add at most 9. However, `game.c:travel()` resets the departing system's countdown to 3+difficulty, and `galaxy.c:st_advance_worlds()` decrements all positive countdowns. A still-positive world drifts each allowed stock by random(5)-random(5). Visiting two close worlds repeatedly can keep them active and their unsold goods can exceed 255. Selling does not add stock; buying only subtracts. A zero-countdown world is freshly stocked, or has not changed since generation/restock (except purchases). The Gemulon event changes tech/government, not stock.

At a valid save boundary, a world with a positive countdown was departed within the last six world advances at most (maximum 7 set, immediately decremented). There is one departure refresh per advance, including singularity travel, and no other production writer increases countdowns. Thus at most six worlds can require high bytes simultaneously. Reserve seven indexed overflow rows to leave one defensive row. This is a worst-case bound for current gameplay, not a heuristic or typical-case compression assumption. Future changes to stock/countdown rules must re-evaluate it.

## Record layout

The header and CRC commit-marker protocol are unchanged. For each world in index order, store its existing non-stock prefix followed by ten low bytes. Append seven 11-byte overflow records: world index and ten high bytes; unused entries use index 120 and zero payload. Rows are unique and sorted. Then store the entire raw tail of STGame after the systems array, including wormholes, RNG, quest, encounter and other state. Rankings, personal progress and legacy follow. No extra WRAM buffer; no RNG on load. The raw tail remains ABI-specific as before.

1200 removed high bytes minus 77 reserved overflow bytes = 1123 bytes saved per CRC copy. All four 8 KiB banks still contain two records; total new reserve is 8984 bytes across the cartridge, 2246 per player, in addition to any prior slack. The runtime STGame size is unchanged. Invalid synthetic/future states requiring more than seven rows cannot be published; the latest CRC copy is preserved. The decoder checks overflow indices, ordering and unused rows. The current schema 16 adds the ordinary-market reserve byte while retaining the same lossless stock encoding. Unsupported preview schemas are rejected; no migration branches.

Tests include a deterministic repeated-departure market simulation exceeding 255, active-world count and restock bounds, exact round trip for all 1200 stocks including seven overflowing worlds and UINT16_MAX, CRC rollback and invalid-row rejection, and host-generated SRAM restored, traded, rewritten and read back through the actual GBC ROM. Check actual frame timings and physical Chromatic SRAM before release.
