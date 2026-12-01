/* Compatibility names for the existing timing probe; shared kernels
 * are also available to any native art generator/renderer. */
#ifndef ST_WIDE_DMA_PROBE_CODEC_H
#define ST_WIDE_DMA_PROBE_CODEC_H
#define ST_TILE_CODEC_FOUR
#define ST_TILE_CODEC_COPY
#include "../src/tile_codec.h"
#define wide_copy64 st_tile_copy64
#define wide_tile_decode64 st_tile_decode_four_tiles
#endif
