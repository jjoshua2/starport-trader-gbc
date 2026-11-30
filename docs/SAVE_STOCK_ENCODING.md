# Lossless stock snapshot encoding (introduced in preview schema 15)

The game still keeps `STSystem.stock[10]` as uint16_t. No market rule, RNG draw, stock cap or galaxy reconstruction has been introduced.

## Why a byte alone is unsafe

Initial/restock quantity is at most 95: base at most 65, the rare-good difficulty adjustment never increases this bound, cheap-resource multiplication gives at most 86, and the final two 0..9 rolls add at most 9. However, `game.c:travel()` resets the departing system's countdown to 3+difficulty, and `galaxy.c:st_advance_worlds()` decrements all positive countdowns. A still-positive world drifts each allowed stock by random(5)-random(5). Visiting two close worlds repeatedly can keep them active and their unsold goods can exceed 255. Selling does not add stock; buying only subtracts. A zero-countdown world is freshly stocked, or has not changed since generation/restock (except purchases). The Gemulon event changes tech/government, not stock.

At a valid save boundary, a world with a positive countdown was departed within the last six world advances at most (maximum 7 set, immediately decremented). There is one departure refresh per advance, including singularity travel, and no other production writer increases countdowns. Thus at most six worlds can require high bytes simultaneously. Reserve seven indexed overflow rows to leave one defensive row. This is a worst-case bound for current gameplay, not a heuristic or typical-case compression assumption. Future changes to stock/countdown rules must re-evaluate it.

## Record layout

The header and CRC commit-marker protocol are unchanged. For each world in index order, store its existing non-stock prefix followed by ten low bytes. Append seven 11-byte overflow records: world index and ten high bytes; unused entries use index 120 and zero payload. Rows are unique and sorted. Then store the entire raw tail of STGame after the systems array, including wormholes, RNG, quest, encounter and other state. Rankings, personal progress and legacy follow. No extra WRAM buffer; no RNG on load. The raw tail remains ABI-specific as before.

1200 removed high bytes minus 77 reserved overflow bytes = 1123 bytes saved per CRC copy. All four 8 KiB banks still contain two records; total new reserve is 8984 bytes across the cartridge, 2246 per player, in addition to any prior slack. The runtime STGame size is unchanged. Invalid synthetic/future states requiring more than seven rows cannot be published; the latest CRC copy is preserved. The decoder checks overflow indices, ordering and unused rows. The current schema 16 adds the ordinary-market reserve byte while retaining the same lossless stock encoding. Unsupported preview schemas are rejected; no migration branches.

Tests include a deterministic repeated-departure market simulation exceeding 255, active-world count and restock bounds, exact round trip for all 1200 stocks including seven overflowing worlds and UINT16_MAX, CRC rollback and invalid-row rejection, and host-generated SRAM restored, traded, rewritten and read back through the actual GBC ROM. Check actual frame timings and physical Chromatic SRAM before release.

## Measuring post-v1 expansion headroom

The compact-stock emulator test reads the real CRC-verified record length from
both ROM-written headers. CI now prints the schema and SRAM budget from that
test. Reserve two bytes at the end of every 8192-byte bank conservatively
(the cartridge-wide settings and selected-slot markers live in bank zero).
For record stride S, the maximum additional CRC-covered bytes per record are
floor((8192 - 2 - 2*S) / 2). Do not treat the free bytes per bank as the
capacity of a single record: every persistent field must fit twice.
The existing test requires S < 3100, so a passing build has at least 996 bytes
of such headroom per record. This is a lower bound, not a new allocation or
an exact claim for an untested build.

The achievement/legacy proposal (#159, #79) can likely fit comfortably without
removing any player slot or redundant record. A 128-achievement mask costs
16 bytes per CRC copy, or 32 bytes per profile bank. A separate bounded
per-career story-candidate mask, immutable snapshots for active legacy quests,
and optional challenge-clear masks can also be compact. Use stable achievement
IDs; award permanent flags from authoritative events and copy only proven
facts earned by the corresponding named captain. Do not add a separate captain
identity counter (#161). The current five-entry archive and its eight quest
milestone bits are not an exhaustive lifetime achievement record.

This report deliberately changes no save bytes, version, game structures,
production rules or SRAM reservations. Before implementing the post-v1
achievement schema, remeasure the combined ROM, keep the existing NG+ reserve
semantics, and design a tested migration from the frozen v1 format. Do not
store independent achievement writes outside the CRC transaction, or assume
that SRAM headroom implies enough WRAM or room in any specific ROM bank.
