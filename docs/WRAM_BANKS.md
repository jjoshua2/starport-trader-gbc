# CGB WRAM ownership

32 KiB physical WRAM is eight 4 KiB banks, not a flat 32 KiB address range.
The fixed C000-CFFF window is always bank 0. D000-DFFF maps bank 1
(or selector 0, which aliases 1) and banks 2–7 via SVBK.

| Bank | Owner | Lifetime |
| --- | --- | --- |
| 0 | Game state / linker ordinary globals | live |
| 1 | Normal working RAM / stack | live |
| 2 | Auto-combat rollback snapshot (#154) | unpublished automatic turn |
| 3 | Navigator tech codes (162 bytes, #261) and raw base tiles (162 bytes, #267) | full map draw through cursor moves |
| 4 | Local chart sparse raster (3,744-byte span), 234 tile IDs and 29-byte exact key | uninterrupted landed chart/hub/warp session |
| 5 | Planet-wide idle chart preparation (#352/#360) | preparation scratch |
| 6 | Local chart admitted OAM prefix (157-byte span) | same exact raster-cache lifetime |
| 7 | Unassigned | future measured workloads |

Keep bank 1 mapped for normal C, stack and interrupt handlers. Bank 2
and bank 3 instantiate the same bank-local kernel from `src/wram_copy.h`
with compile-time bank selectors. They disable IRQs for at most 128
bytes at a time and restore bank 1 before EI/RET. No cartridge SRAM access. Do not call while IRQs are already
disabled. No function calls, stack operations or ordinary pointer reads
from bank 1 while another bank is mapped. Transfers involving bank-1
data ferry bytes through registers. The header's private chunk ABI
requires 1–128 bytes, valid in-bank intervals and splitting the live
range at CFFF/D000. Retain each caller's existing bounded wrapper and
ownership policy. The standalone memory probe tests all six header
instantiations in both directions with fixed and stack-bank buffers;
the game tests independently protect combat rollback and chart pixels.
Do not move live game state without a measured workload.

The Navigator cache contains only disclosed technology and base chart
reachability/collision codes and raw target-independent tiles. The raw
base replaces the former 41-byte packed ordinary WRAM allocation; the
two planes occupy offsets 0–323 in bank 3. It is regenerated on every full redraw
and never consulted by gameplay rules. Route/quest/target overlays are
still applied on every draw. Compare against the original repeated scan
with ST_MAP_CACHE_REFERENCE; the prior 41-byte packed base plus bank-3
tech cache is ST_MAP_RAW_REFERENCE. The dedicated A/B defaults to this
closer control, with the original scan available by manual dispatch.
Require exact visible tile/attribute/pixel output, unchanged SRAM,
other bank isolation, at least 41 fewer linked ordinary data bytes,
and no material regression in complete route or tech map redraws. No save schema change. Physical test remains outstanding.

Local chart raster experiment: bank 4 offsets 0–3743 contain occupied tile runs only; 3744–3977 hold the exact published tile IDs; 3978–4006 hold the current world/fuel/scale, normalized tracked destination, disclosed quest count/list and complete reachable bitset. A single ordinary validity byte is set only after the full miss is rendered. Header, actual planet projection/markers, and cursor/footer remain live. The dispatcher invalidates on other pages, title, arrival and any attempted voyage; this restricts reuse to a single immutable galaxy in an uninterrupted landed map session. Cache misses use the existing sparse renderer and populate the same bank-local 128-byte copy kernel; hits restore only occupied runs and exact tile IDs. No save bytes. Compare against ST_LOCAL_RASTER_CACHE_REFERENCE; the older reference switches also disable the new cache. Require exact native map/RGB/OAM and SRAM equality, substantially faster repeated opening, bounded cold-entry cost, no bank interference and full current-head CI before adoption.

Direct cached-chart GDMA experiment: only on a complete key hit, upload the 234 chart-owned pattern slots from bank 4 directly to VRAM bank 1 in 64/64/64/42-block chunks. Signed BG addressing splits at tile 128; unsigned mode uses the same chunks. Unreferenced raster slots are private to the local chart; blank and rail remain separately initialized, and no tile map references a stale hole. The blocking GDMA kernel loads its oldcall arguments before switching SVBK, restores bank 1 before RET, and runs with interrupts disabled only within a checked early-VBlank window. Register setup is followed by a final LY 144–147 check; a write may begin at the very start of 148, still within the 64-block margin. Retry at most once per chunk if the VBlank handler returned too late. It leaves VBK=0 and no active DMA; a failed/late window restores the existing sparse CPU path. No persistent state or extra WRAM bank. ST_LOCAL_CACHE_DMA_REFERENCE retains the exact CPU-cache control. Require warm-entry A/B, direct DMA hook coverage, exact mapped patterns, map/pixels/OAM, cold parity and unrelated-bank guards before adoption.

Bank 6 marker cache: exact count and admitted shadow-OAM y/x/tile/attributes, offsets 0–156. Snapshot from fixed WRAM after cold admission and before raster seal; restore only the admitted prefix on valid hits. Slot zero and hidden suffix remain live. Compare exact native output, invalidation, bank tails and normal-speed latency with ST_LOCAL_MARKER_CACHE_REFERENCE. Integrates independently verified #338 with #340 and #344; idle precache #343 must prepare markers too before sealing an integrated cache.

Integrated production preparation: bank 5 stores the shared geometry/strip plan and marker admission scratch. The idle worker must finish raster and admitted marker records before publishing a valid key in bank 4; bank 6 holds the exact OAM prefix. No live OAM/VRAM changes until display. No persistent save state. Full production rendering still falls back synchronously on early input. Retain normal-speed timing, exact native pixels and guards; The full production profile enables this verified implementation; `LOCAL_PRECACHE=0` retains a synchronous control.

**Planet-wide continuity.** Bank 4's sealed raster, bank 6's admitted sprite records and bank 5's partial plan survive every landed career menu, including banking, market, service/ship browsing, reports, quest log, news and ordinary help. Use the existing landed-page allowlist; active flight practice, combat, title/results, local chart display and actual save publication get priority or no work. Borrowing, trading, repair-only service, cursor changes and the five-second dirty-save countdown do not restart the plan. Recheck the exact context (planet, current fuel, scale and normalized disclosed quest list/tracked objective) after successful service, ship/equipment, quest and tracking changes; reset only when a dependency changed. Actual successful travel and career boundaries invalidate independently, since geometry/technology/wormhole data may change. Complete key comparison including reachability remains required for every rendered cache hit. Start only init/range slices during the final resolved arrival animation after the voyage save and automatic service are complete, within the remaining-frame guard; unresolved encounters never run the worker. Heavy work waits until landed. No 120-world raster store or extra persistent bytes: 120 × 4,007 bytes would be about 470 KiB and the dynamic inputs would still invalidate those maps. Test read-only menus and actual transactions, refuel invalidation, interrupted cold resume, arrival slices, normal-speed responsiveness, exact maps/RGB/OAM and SRAM parity.

Batched tile publication (from #349) preserves the existing renderer's exact tile values, attributes and OAM with two contiguous header rows, three contiguous footer rows and the full cached index rectangle. The reference flag remains independent. Measure complete audio/input loop cadence after every worker slice as well as individual cycle budget, before considering default promotion.

Idle-frame safety: after input, audio and scene work, skip preparation if LCD off or LY outside VBlank/visible lines 0–8. Same remaining-frame guard serves resolved arrival (init/range only) and ordinary planet menus. Reuse the optional four-byte WRAM ferry (#339) for bank-5 scratch only, six-tile base slices and narrower label slices. Require <60,000 worker cycles and zero missed main-loop audio/controller ticks in all six legal fixtures. The exact opt-in implementation passed the six-case cycle/cadence gate and all 26 gameplay scripts, all four title-slot routes, all 35 production quests, market and bank transactions, immediate refuel fallback, rebuilding in Shipyard and resolved arrival. Default production activation must pass the same native and software acceptance gates. No change to storage or timing budgets.

**Experimental exact-context cache hit (#301 follow-up).** The 29-byte sealed key and exact complete bitset remain stored. Coordinates, directed wormholes and technology are already invariant within a cache lifetime; actual travel, encounter and career boundaries invalidate independently. A complete raster/marker hit can therefore compare the five context bytes and all nine disclosed quest bytes directly and skip the derived 120-world reachability scan. A miss still runs the complete reachability calculation before sealing the identical key. ST_LOCAL_CONTEXT_REFERENCE preserves the prior full-bitset comparison; marker-cache-disabled builds also retain it. No extra RAM, no change to gameplay, scheduler or save format. Native A/B must prove zero range scans on warm hits, full recalculation on misses and exact tile/attribute/pixel/pattern/OAM/WRAM/SRAM parity, with the existing production refuel/travel/arrival/career invalidation tests. This remains a candidate until measured.

Raster transfer follow-up: try three guarded DMA chunks 64/64/106 instead of 64/64/64/42. The 106-block tail occupies ~7.44 scanlines and is only authorized by a final LY=144 check after IRQ masking/setup, leaving >1.5 lines even if the transfer starts just after 145. No LCD disable, extra storage, or changes to raster, tile IDs, sprites, cache lifetime or save bytes. Signed tile addressing still splits at 128. ST_LOCAL_CACHE_COALESCE_REFERENCE retains the four-chunk control; late or unsafe transfer retains the existing sparse CPU restore. Native A/B must verify actual 64/64/106 HDMA5 lengths, final window, exact mapped pattern/pixel/OAM/SRAM parity and actual warm improvement against the already-fast four-transfer path, in addition to the old CPU reference gates. Do not merge if timing or parity fails.

**Dense raster preview (opt-in ST_LOCAL_PACKED_CACHE_PREVIEW).** Keep bank 4's original maximum pattern span, index and exact key offsets, and bank 6 OAM ownership. During each existing publish slice compact only occupied non-border tiles into the prefix; share exact plain top/bottom border patterns in BG1 236/237 alongside blank 234 and rail 235. No dictionary, no second pass and no new bank. A single ordinary-RAM count is sealed with the key; bank-5 resumable state tracks one next-tile byte. Prepared and cold paths use the same packing helper; CPU restore reads contiguous packed IDs. Use the existing guarded GDMA up to 106 tiles per window, split safely at 128 for denser maps. Six measured host fixture rasters need 58–94 dynamic tiles rather than 234 slots. This is not native timing evidence. Verify cell patterns/attributes/RGB/OAM/SRAM with intentional raster index remap, one actual DMA for the measured fixtures, full preparation/interrupt/cadence and ordinary gameplay tests before default activation.

Partial-open experiment: the existing plan in bank 5 already records finalized geometry and the completed raster row prefix in bank 4. Under explicit ST_LOCAL_PARTIAL_PREVIEW, a synchronous miss can consume a compatible completed geometry plan, restore only fully published rows using the ordinary sparse CPU path, then render the interrupted row and remainder normally. Compare the exact variable context, reset the consumed phase, regenerate live OAM and seal only after complete output. No additional idle work, checkpoints, bytes of persistent or temporary storage, or SRAM writes. Early geometry and any partial row/OAM records are deliberately discarded. A/B measures real early/geometry/6/12/13-row checkpoints plus poisoned context rejection and exact full frame/pattern/OAM/SRAM parity; keep default unchanged unless speed and correctness are demonstrated.

Packed/partial integration: reconstruct the dense append cursor from the final dynamic ID of each complete restored row (the same tile-index bytes already read for display). Ignore the current incomplete row's IDs and its temporary next_tile. A regenerated row overwrites its entire ID span and any obsolete dense suffix. No extra idle state, checkpoint writes, cache bank or allocation. Test interruption after zero, one and two six-cell publication batches and compare exact sealed dense ID order and dynamic payload after synchronous completion. Both previews remain opt-in until combined native results and full production acceptance.
