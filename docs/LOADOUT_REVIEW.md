# Installed ship equipment — native loadout prototype

Companion to #394, using the approved compact terminal direction. Retain all nine numbered equipment rows, full-length weapon/gadget names, the existing abbreviated shield names and exact strength values, category counts, and exact hull/fuel condition. No new page, action, mechanic, or save field.

- Heading moves to row 0, world plus hull name (where it fits) on row 1, single-pixel divider in row 2. Only the optional hull name is abbreviated or omitted for extreme widths.
- Occupied, empty, and unsupported slot diagrams are filled, outlined, and crossed out respectively, in the previously unused columns 12–14 of each group heading. Counts remain exact at columns 17–19.
- Hull and fuel use the existing shared native 40-pixel gauge artwork on the right, with exact values at left. Align display thresholds with the shop/service/combat instrument convention (red at/below 25%, green at/above 75%); no gameplay threshold changes. Shield strength remains exact text, using the same color rule.
- BG0 221–224 chrome and 225–233 gauge tiles, 13 patterns total (208 bytes). Preserve existing semantic palettes 0–7 and graphical Back keycap.
- Native workflow checks starting, full/special gear, and sale-preview fixtures, compares all actual text rows 3–16 to the same controller state on the baseline, verifies slot states, gauges, no writes, and exact leave/reopen redraw. Full native tests, bank limits, physical and owner visual review remain acceptance gates.
