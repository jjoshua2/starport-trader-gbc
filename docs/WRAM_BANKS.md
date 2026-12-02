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
| 5 | Reserved for opt-in idle precache (#343) | preparation scratch |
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

Integrated opt-in preparation: bank 5 stores the shared geometry/strip plan and marker admission scratch. The idle worker must finish raster and admitted marker records before publishing a valid key in bank 4; bank 6 holds the exact OAM prefix. No live OAM/VRAM changes until display. No persistent save state. Full production rendering still falls back synchronously on early input. Retain normal-speed timing, exact native pixels and guards; opt-in only until tested.

**Idle lifecycle clarification:** preparation is opportunistic during normal gameplay, not a landing-only feature. The preview allows idle work and retains complete/partial cache across market/trade, bank/coverage, ship/equipment browsing and service pages. Ordinary money/cargo transactions and repairs do not change chart inputs. Successful refueling, a changed service fuel level, successful ship/equipment purchases or sales, new travel, encounters, career changes and report/quest entry invalidate; normal exact key validation remains the final guard. Start as soon as the destination is actually settled, including the arrival display: encounter outcomes and automatic arrival fueling may still change the key during a voyage. No precomputation of uncommitted future state or compulsory delay. The reference and default paths are unchanged until the preview is accepted.
