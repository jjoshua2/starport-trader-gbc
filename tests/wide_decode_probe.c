/* Standalone timing and byte-equivalence probe, not game ROM.
 * Uses exactly the same packed bytes and decoder as the game experiment.
 * Timer reconfiguration is deliberately restricted to this diagnostic.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdio.h>
#include <string.h>
#define ST_WIDE_DECODE_BENCH
#include "../src/wide_battle_tiles.h"
#include "../src/wide_mask_decode.h"

#define RAW 0u
#define C_MASK 1u
#define ASM_MASK 2u
#define TILE 128u
/* 4096 Hz timer at normal speed (1024 clocks/tick, ~0.244ms).
 * Detect overflow explicitly; allow up to 62ms per 448-byte hull. */
static void timer_begin(void){
    TAC_REG=0u;
    DIV_REG=0u;
    TMA_REG=0u;
    TIMA_REG=0u;
    IF_REG &= (uint8_t)~4u;
    TAC_REG=4u;
}
static uint8_t timer_end(void){
    TAC_REG=0u;
    return (IF_REG&4u)?255u:TIMA_REG;
}
static const uint8_t *unpack_hull(uint8_t hull,uint8_t mode,uint8_t upload){
    const uint8_t *src=wide_hull_packed+wide_hull_offsets[hull];
    uint8_t chunk[64],batch,tile=TILE;
    if(mode==RAW){
        set_sprite_data(TILE,28u,wide_hulls[hull]);
        return 0;
    }
    for(batch=0u;batch<7u;batch++){
        if(mode==C_MASK)src=wide_decode_c(src,chunk);
        else src=wide_decode_asm(src,chunk);
        if(upload)set_sprite_data(tile,4u,chunk);
        tile+=4u;
    }
    return src;
}
/* Exercise every byte mask and non-eight group counts used by ending
 * and showroom. Check guard bytes and source consumption independently. */
static uint8_t verify_general_bytes(void){
    uint8_t input[144],expected[128],output[130],i,j,k,mask,count;
    uint16_t m;
    for(m=0u;m<256u;m++){
        mask=(uint8_t)m;k=1u;input[0]=mask;
        for(j=0u;j<8u;j++){
            expected[j]=(mask&(1u<<j))?(uint8_t)(17u+j):0u;
            if(expected[j])input[k++]=expected[j];
        }
        memset(output,0x5au,10u);
        if(st_tile_decode_bytes(input,output+1u,1u)!=input+k ||
           memcmp(output+1u,expected,8u) || output[0]!=0x5au || output[9]!=0x5au)return 0u;
    }
    for(count=0u;count<=16u;count++){
        k=0u;
        for(i=0u;i<count;i++){
            mask=(uint8_t)(i*37u+count);
            input[k++]=mask;
            for(j=0u;j<8u;j++){
                uint8_t v=(mask&(1u<<j))?(uint8_t)(17u+i+j):0u;
                expected[i*8u+j]=v;
                if(v)input[k++]=v;
            }
        }
        memset(output,0x5au,sizeof(output));
        if(st_tile_decode_bytes(input,output+1u,count)!=input+k ||
           memcmp(output+1u,expected,(uint16_t)count*8u) ||
           output[0]!=0x5au || output[1u+count*8u]!=0x5au)return 0u;
    }
    return 1u;
}
static uint8_t verify(uint8_t hull){
    const uint8_t *a=wide_hull_packed+wide_hull_offsets[hull],*b=a;
    uint8_t c[64],d[64],n;
    for(n=0u;n<7u;n++){
        a=wide_decode_c(a,c);
        b=wide_decode_asm(b,d);
        if(a!=b || memcmp(c,d,64u) || memcmp(d,wide_hulls[hull]+(uint16_t)n*64u,64u))return 0u;
    }
    return a==wide_hull_packed+(hull==9u?sizeof(wide_hull_packed):wide_hull_offsets[hull+1u]);
}
static uint8_t verify_vram(uint8_t hull){
    const volatile uint8_t *vram=(const volatile uint8_t *)0x8800u;
    uint16_t i;
    for(i=0u;i<448u;i++)if(vram[i]!=wide_hulls[hull][i])return 0u;
    return 1u;
}
static uint8_t measure_upload(uint8_t hull,uint8_t mode,uint8_t phase,uint8_t *ok){
    uint8_t elapsed;
    DISPLAY_ON;
    wait_vbl_done();
    /* Sample VBlank and three active-display phases. */
    if(phase!=255u){
        while(LY_REG>=144u){}
        while(LY_REG<phase){}
    }
    timer_begin();
    unpack_hull(hull,mode,1u);
    elapsed=timer_end();
    DISPLAY_OFF;
    if(!verify_vram(hull) || elapsed==255u)*ok=0u;
    return elapsed;
}
void main(void){
    uint8_t hull,p,mode,ok=1u,raw,c,a,extra=0u;
    static const uint8_t phases[4]={255u,0u,48u,112u};
    uint8_t result[10][5];
    DISPLAY_OFF;
    HIDE_SPRITES;
    if(_cpu!=CGB_TYPE || (KEY1_REG&0x80u))ok=0u;
    /* No timer interrupt; VBlank remains enabled for active-LCD samples. */
    IE_REG &= (uint8_t)~4u;
    VBK_REG=VBK_ATTRIBUTES;
    if(!verify_general_bytes())ok=0u;
    memset(result,0,sizeof(result));
    for(hull=0u;hull<10u;hull++){
        if(!verify(hull))ok=0u;
        for(mode=C_MASK;mode<=ASM_MASK;mode++){
            timer_begin();
            unpack_hull(hull,mode,0u);
            result[hull][mode-1u]=timer_end();
            if(result[hull][mode-1u]==255u)ok=0u;
        }
        for(p=0u;p<4u;p++){
            raw=measure_upload(hull,RAW,phases[p],&ok);
            c=measure_upload(hull,C_MASK,phases[p],&ok);
            a=measure_upload(hull,ASM_MASK,phases[p],&ok);
            if(raw>result[hull][2])result[hull][2]=raw;
            if(c>result[hull][3])result[hull][3]=c;
            if(a>result[hull][4])result[hull][4]=a;
            if(a>raw && a-raw>extra)extra=a-raw;
        }
    }
    VBK_REG=VBK_TILES;
    DISPLAY_ON;
    printf("WIDE MASK BENCH\nH C ASM RAW C+ A+\n");
    for(hull=0u;hull<10u;hull++)printf("%u %u %u %u %u %u\n",(unsigned)hull,
        (unsigned)result[hull][0],(unsigned)result[hull][1],(unsigned)result[hull][2],
        (unsigned)result[hull][3],(unsigned)result[hull][4]);
    printf("MAX EXTRA: %u\n",(unsigned)extra);
    printf("ALL HULLS: %s\n",ok?"PASS":"FAIL");
    printf("NORMAL CPU\n");
    for(;;)wait_vbl_done();
}
