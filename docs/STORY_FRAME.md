# Narrative panel prototype (#279)

A shared native CGB frame uses five original 8x8 2bpp tiles (80 bytes) and hardware X mirroring. Existing palette 0 supplies the scene-local colors; no palette reassignment, decoder, persistent RAM or new input/animation state. Page-local VRAM bank 1 tiles 240–244 only. Callers reserve both outer columns in the declared rows and the full divider row. Keep full-width text, numeric fields and choice/footer rows outside the framed region.

- Academy pages 1–5: eighteen-cell text body on rows 4–15, metallic side rails and star-divider row 16. Existing 12-line lesson information is reflowed to fit, preserving navigation, practice entry, and all key semantics. Settings and live practice remain unchanged.
- Event illustrations: matching frame on the outer columns of rows 2–5; divider on unused row 14 before the explicit accept/back choices. The 144x32 scene, text, exact prices, requirements and feedback are unchanged. No added confirmation or pagination.
- The real ROM tests verify native tile/attribute geometry, visible pixel contrast, preserved interior art and exact timing and SRAM behavior. Existing capture names and native acceptance inventory remain authoritative. Original frame source: src/story_frame.c. Actual screenshots require owner review before broader migration.

This is intentionally a visual prototype rather than a new introduction or a generalized dialogue controller. Keep frequent market, finance, route and equipment menus unmodified. Do not add story state to the save ABI.
