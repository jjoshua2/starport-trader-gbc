/* Screen-local raw BG upload; included once in each vista's own ROM bank.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ARRIVAL_VISTA_DRAW_H
#define ST_ARRIVAL_VISTA_DRAW_H
static void draw_vista(uint8_t accent){
    if(accent>=5u)accent=0u;
    set_bkg_palette(1u,5u,vista_inks[0]);
    /* Common scenery plus only the selected entrance variant. Both
     * pattern spans stay below sprite tile 224 in VRAM bank 1. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,VISTA_COMMON_COUNT,vista_common);
    if(vista_extra_counts[accent])
        set_bkg_data(VISTA_COMMON_COUNT,vista_extra_counts[accent],vista_extras[accent]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,14u,vista_maps[accent]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,0u,20u,14u,vista_attrs);
    VBK_REG=VBK_TILES;
}
#endif
