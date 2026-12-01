/* Fixed 64-byte zero-mask decoder for native GBC hull assets.
 * GPL-2.0-or-later. Source/output pointers may be unaligned.
 * Shared unchanged by the production experiment and standalone probe.
 */
#ifndef ST_WIDE_MASK_DECODE_H
#define ST_WIDE_MASK_DECODE_H
#include <stdint.h>

#if defined(ST_WIDE_C_REFERENCE) || defined(ST_WIDE_DECODE_BENCH)
static const uint8_t *wide_decode_c(const uint8_t *src,uint8_t *dst){
    uint8_t group,i,mask;
    for(group=0u;group<8u;group++){
        mask=*src++;
        for(i=0u;i<8u;i++){
            *dst++=(mask&1u)?*src++:0u;
            mask>>=1u;
        }
    }
    return src;
}
#endif

#if !defined(ST_WIDE_C_REFERENCE) || defined(ST_WIDE_DECODE_BENCH)
#define ST_TILE_CODEC_BYTES
#include "tile_codec.h"
#define wide_decode_asm(src,dst) st_tile_decode_bytes((src),(dst),8u)
#endif
#endif
