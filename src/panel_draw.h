/* Bank-local publishing helper. GPL-2.0-or-later. */
typedef struct {
    const uint8_t *tiles,*map,*attr;
    uint8_t count,width,height;
} Strip;
static void publish(const Strip *s,uint8_t x,uint8_t y,uint8_t first,uint8_t rows){
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(first,s->count,s->tiles);
    set_bkg_tiles(x,y,s->width,rows,s->attr);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,y,s->width,rows,s->map);
}
