# CGB WRAM ownership

32 KiB physical WRAM is eight 4 KiB banks, not a flat 32 KiB address range.
The fixed C000-CFFF window is always bank 0. D000-DFFF maps bank 1
(or selector 0, which aliases 1) and banks 2–7 via SVBK.

| Bank | Owner | Lifetime |
| --- | --- | --- |
| 0 | Game state / linker ordinary globals | live |
| 1 | Normal working RAM / stack | live |
| 2 | Auto-combat rollback snapshot (#154) | unpublished automatic turn |
| 3 | Navigator tech base-color cache, 162 bytes (#259 candidate) | full map draw through cursor moves |
| 4–7 | Unassigned | future measured workloads |

Keep bank 1 mapped for normal C, stack and interrupt handlers. Bank 2
and bank 3 have independent bounded foreground transfer routines; they
disable IRQs for at most 128 bytes at a time and restore bank 1 before
EI/RET. No cartridge SRAM access. Do not call while IRQs are already
disabled. No function calls, stack operations or ordinary pointer reads
from bank 1 while another bank is mapped. Transfers involving bank-1
data ferry bytes through registers. Use the existing routines as a
reference; do not generalize or move live game state without a benchmark.

The Navigator cache contains only disclosed technology and base chart
reachability/collision codes. It is regenerated on every full redraw
and never consulted by gameplay rules. Route/quest/target overlays are
still applied on every draw. Compare against the original repeated scan
with ST_MAP_CACHE_REFERENCE; require exact visible tile/attribute/pixel
output, unchanged SRAM, other bank isolation, and faster complete
cursor updates. No save schema change. Physical test remains outstanding.
