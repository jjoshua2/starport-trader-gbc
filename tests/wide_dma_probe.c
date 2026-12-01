/* Standalone normal-speed transfer benchmark. Not game code.
 * No SRAM writes or persistent game scratch allocation.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdio.h>
#include <string.h>
#define ST_WIDE_DECODE_BENCH
#include "../src/wide_battle_tiles.h"
#include "../src/wide_mask_decode.h"
#include "wide_dma_probe_codec.h"

/* Generated from the same raw assets in a data-only ROM bank 1. */
extern const uint8_t wide_direct_rom[10][448u];

#define RAW_CPU 0u
#define RAW_DMA 1u
#define MASK_DMA 2u
#define TILE_DMA 3u
#define DIRECT_DMA 4u
#define VRAM_START 0x8800u
#define PAIR_BYTES 896u

/* Diagnostic-only work area; align the address without compiler extensions.
 * Both 448-byte hulls are multiples of 16. Never change SVBK or ROM bank
 * during the blocking DMA. This pair needs about 4.2 scanlines; start
 * on lines 144..147, with at least six complete lines remaining.
 * HIDE_SPRITES does not disable the LCD.
 */
static uint8_t scratch[PAIR_BYTES+15u];
static uint8_t *stage;
static uint8_t results[10][5];
static uint16_t phase_sum[5];
static uint8_t direct_ok;
static uint8_t verify_general_tiles(void){
    uint8_t input[65u],expected[64u],output[66u],m,i,j,k;
    for(m=0u;m<16u;m++){
        input[0]=m;k=1u;
        for(i=0u;i<4u;i++)for(j=0u;j<16u;j++){
            uint8_t v=(m&(1u<<i))?(uint8_t)(i*16u+j+1u):0u;
            expected[i*16u+j]=v;
            if(v)input[k++]=v;
        }
        memset(output,0x5au,sizeof(output));
        if(st_tile_decode_four_tiles(input,output+1u)!=input+k ||
           memcmp(output+1u,expected,64u) || output[0]!=0x5au || output[65]!=0x5au)return 0u;
    }
    return 1u;
}
static uint8_t verify_pair(uint8_t a,uint8_t b){
    const volatile uint8_t *v=(const volatile uint8_t *)VRAM_START;
    uint16_t i;
    for(i=0u;i<448u;i++)if(v[i]!=wide_hulls[a][i] || v[448u+i]!=wide_hulls[b][i])return 0u;
    return 1u;
}
static void timer_begin(void){
    TAC_REG=0u;DIV_REG=0u;TMA_REG=0u;TIMA_REG=0u;IF_REG&=(uint8_t)~4u;TAC_REG=4u;
}
static uint8_t timer_end(void){
    TAC_REG=0u;return (IF_REG&4u)?255u:TIMA_REG;
}
static uint8_t stage_one(uint8_t hull,uint8_t mode,uint8_t *dst){
    const uint8_t *src,*end;
    uint8_t i;
    if(mode==RAW_DMA){src=wide_hulls[hull];end=src+448u;}
    else if(mode==MASK_DMA){src=wide_hull_packed+wide_hull_offsets[hull];
        end=wide_hull_packed+(hull==9u?sizeof(wide_hull_packed):wide_hull_offsets[hull+1u]);}
    else {src=wide_tile_packed+wide_tile_offsets[hull];
        end=wide_tile_packed+(hull==9u?sizeof(wide_tile_packed):wide_tile_offsets[hull+1u]);}
    for(i=0u;i<7u;i++){
        if(mode==RAW_DMA)src=wide_copy64(src,dst);
        else if(mode==MASK_DMA)src=wide_decode_asm(src,dst);
        else src=wide_tile_decode64(src,dst);
        dst+=64u;
    }
    return src==end;
}
static void wait_dma_window(void){
    /* Fixed-bank diagnostic has only the normal VBlank ISR; avoid HALT.
     * At most two 28-block transfers, or one 56-block transfer,
     * with no intervening bank switches. Allow substantial PPU margin. */
    while(LY_REG<144u || LY_REG>147u){}
}
static void dma_blocks(const uint8_t *source,uint16_t destination,uint8_t blocks){
    uint16_t src=(uint16_t)source;
    HDMA1_REG=(uint8_t)(src>>8u);
    HDMA2_REG=(uint8_t)src;
    HDMA3_REG=(uint8_t)(destination>>8u)&0x1fu;
    HDMA4_REG=(uint8_t)destination;
    HDMA5_REG=blocks-1u;
}
static void safe_dma_pair(void){
    wait_dma_window();
    dma_blocks(stage,VRAM_START,56u);
}
static void direct_dma_pair(uint8_t a,uint8_t b){
    wait_dma_window();
    /* ROM bank 1 stays selected throughout. Source and destination are
     * 16-byte aligned; no copy to WRAM, no decompression, no VRAM read. */
    dma_blocks(wide_direct_rom[a],VRAM_START,28u);
    dma_blocks(wide_direct_rom[b],VRAM_START+448u,28u);
}
static uint8_t measure(uint8_t a,uint8_t b,uint8_t mode,uint8_t phase,uint8_t *ok){
    uint8_t elapsed;
    /* Different sentinel every sample; stale VRAM must never pass. */
    memset(stage,0x5au,PAIR_BYTES);
    set_sprite_data(128u,56u,stage);
    DISPLAY_ON;
    wait_vbl_done();
    if(phase!=255u){
        while(LY_REG>=144u){}
        while(LY_REG<phase){}
    }
    timer_begin();
    if(mode==RAW_CPU){
        set_sprite_data(128u,28u,wide_hulls[a]);
        set_sprite_data(156u,28u,wide_hulls[b]);
    }else if(mode==DIRECT_DMA){
        if(!direct_ok)*ok=0u;
        else direct_dma_pair(a,b);
        if(HDMA5_REG!=255u)*ok=0u;
    }else{
        if(!stage_one(a,mode,stage) || !stage_one(b,mode,stage+448u))*ok=0u;
        safe_dma_pair();
        if(HDMA5_REG!=255u)*ok=0u;
    }
    elapsed=timer_end();
    DISPLAY_OFF;
    if(!verify_pair(a,b) || elapsed==255u)*ok=0u;
    return elapsed;
}
void main(void){
    uint8_t h,p,mode,elapsed,ok=1u,stage_time[3]={0u,0u,0u};
    uint16_t rom_start=(uint16_t)wide_direct_rom;
    static const uint8_t phases[4]={255u,0u,48u,112u};
    DISPLAY_OFF;HIDE_SPRITES;
    stage=(uint8_t *)(((uint16_t)scratch+15u)&0xfff0u);
    if(_cpu!=CGB_TYPE || (KEY1_REG&0x80u))ok=0u;
    if((uint16_t)stage<0xc000u || (uint16_t)stage+PAIR_BYTES>0xe000u)ok=0u;
    /* The sole bank-1 data object must be aligned and entirely in ROM. */
    SWITCH_ROM(1u);
    direct_ok=rom_start>=0x4000u && rom_start<=0x8000u-4480u && !(rom_start&15u);
    if(!direct_ok)ok=0u;
    if(!verify_general_tiles())ok=0u;
    IE_REG&=(uint8_t)~4u;
    VBK_REG=VBK_ATTRIBUTES;
    for(h=0u;h<10u;h++){
        uint8_t b=(h+7u)%10u;
        if(direct_ok && memcmp(wide_direct_rom[h],wide_hulls[h],448u)){direct_ok=0u;ok=0u;}
        for(mode=RAW_DMA;mode<=TILE_DMA;mode++){
            timer_begin();
            if(!stage_one(h,mode,stage) || !stage_one(b,mode,stage+448u))ok=0u;
            elapsed=timer_end();
            if(elapsed>stage_time[mode-1u])stage_time[mode-1u]=elapsed;
            if(elapsed==255u || memcmp(stage,wide_hulls[h],448u) || memcmp(stage+448u,wide_hulls[b],448u))ok=0u;
        }
        for(p=0u;p<4u;p++)for(mode=RAW_CPU;mode<=DIRECT_DMA;mode++){
            elapsed=measure(h,b,mode,phases[p],&ok);
            phase_sum[mode]+=elapsed;
            if(elapsed>results[h][mode])results[h][mode]=elapsed;
        }
    }
    VBK_REG=VBK_TILES;DISPLAY_ON;
    printf("PAIR DMA BENCH\nH CPU R M T DIRECT\n");
    for(h=0u;h<10u;h++)printf("%u %u %u %u %u %u\n",(unsigned)h,
        (unsigned)results[h][0],(unsigned)results[h][1],(unsigned)results[h][2],(unsigned)results[h][3],(unsigned)results[h][4]);
    printf("STAGE %u %u %u\n",(unsigned)stage_time[0],(unsigned)stage_time[1],(unsigned)stage_time[2]);
    /* Means across all 40 phase samples, rounded to nearest timer tick.
     * Keep the report inside the native 20x18 console. */
    printf("AVG %u %u %u %u %u\n",(unsigned)((phase_sum[0]+20u)/40u),
        (unsigned)((phase_sum[1]+20u)/40u),(unsigned)((phase_sum[2]+20u)/40u),
        (unsigned)((phase_sum[3]+20u)/40u),(unsigned)((phase_sum[4]+20u)/40u));
    printf("ROM ALIGN: %s\n",direct_ok?"PASS":"FAIL");
    printf("ALL PAIRS: %s\n",ok?"PASS":"FAIL");
    printf("NORMAL CPU\n");
    for(;;)wait_vbl_done();
}
