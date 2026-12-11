#ifndef ST_PRACTICE_HOST_CGB_H
#define ST_PRACTICE_HOST_CGB_H
#include "gb.h"
typedef uint16_t palette_color_t;
#define RGB(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define VBK_ATTRIBUTES 1u
#define VBK_TILES 0u
static uint8_t VBK_REG;
static inline void set_bkg_palette(uint8_t a,uint8_t b,const palette_color_t *c){(void)a;(void)b;(void)c;}
static inline void set_bkg_data(uint8_t a,uint8_t b,const uint8_t *c){(void)a;(void)b;(void)c;}
static inline void set_bkg_tiles(uint8_t a,uint8_t b,uint8_t c,uint8_t d,const uint8_t *e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static inline void fill_bkg_rect_attributes(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint8_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static inline void fill_bkg_rect(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint8_t e){(void)a;(void)b;(void)c;(void)d;(void)e;}
#endif
