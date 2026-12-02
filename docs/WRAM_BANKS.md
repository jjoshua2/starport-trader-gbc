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
| 5 | Reserved for idle precache experiment (#343) | preparation scratch |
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

Marker cache experiment: replace the compressed bank-4 world/style list with the complete admitted shadow-OAM prefix in bank 6 (count at offset 0, at most 39 four-byte y/x/tile/attribute records at offsets 1–156). Preserve bank 4's existing layout and guard the remaining bank-6 tail. GBDK's shadow OAM is fixed at C000 in the verified linker map, so the bulk snapshot and restore use the fast fixed-bank path of the shared copy kernel. On cold draws the normal admission logic writes sprites exactly as before; snapshot only after admission and seal the raster key afterward. On warm hits restore the exact prefix without reprojecting or admitting any planet. Slot zero and the hidden suffix are not cached: selection and existing hide semantics remain live. The same exact key and dispatcher invalidation apply. No new ordinary persistent data or SRAM. This uses bank 6 independently of the bank-5 idle plan in #343; integrate only after actual native parity and latency gates pass.
