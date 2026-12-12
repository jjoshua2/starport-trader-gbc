/* Cartridge write feedback. GPL-2.0-or-later */
#pragma bank 23
#include <gb/gb.h>
#include <gb/cgb.h>
#include "main_screen.h"
#include "audio.h"
#include "sram_gb.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif

/* Use GBDK's STAT-safe byte reader. Linking the full rectangle reader
 * exceeds the fixed ROM budget of the integrated cartridge. */
static void read_footer(uint8_t *dst){
    uint8_t i,*row=(uint8_t *)((LCDC_REG&0x08u)?0x9e00u:0x9a00u);
    for(i=0u;i<20u;i++){
        dst[i]=get_vram_byte(row+i);
        dst[20u+i]=get_vram_byte(row+32u+i);
    }
}

/* Borrow two console rows only on failure. Restore both tile and attribute
 * data so cancelling from an open menu leaves its selection intact. */
static uint8_t retry_prompt(void){
    uint8_t saved[80],prompt[40],i,keys;
    const char *message="    SAVE FAILED     " " A: Retry   B: Back ";
    st_audio_play(ST_AUDIO_DENIED);
    for(i=0;i<40u;i++)prompt[i]=(uint8_t)(message[i]-' ');
    VBK_REG=VBK_ATTRIBUTES;
    read_footer(saved+40u);
    fill_bkg_rect(0u,16u,20u,2u,0u);
    VBK_REG=VBK_TILES;
    read_footer(saved);
    set_bkg_tiles(0u,16u,20u,2u,prompt);
    /* A held START or a chord must not dismiss the warning. */
    do{wait_vbl_done();st_audio_tick();}while(joypad());
    do{wait_vbl_done();st_audio_tick();keys=joypad();}while(!(keys&(J_A|J_B)));
    do{wait_vbl_done();st_audio_tick();}while(joypad());
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,16u,20u,2u,saved+40u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,16u,20u,2u,saved);
    return !(keys&J_B);
}

uint8_t st_checkpoint(uint8_t result) ST_MAIN_BANKED {
    do{
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_ach_live_save(&st_main_game,result?&st_main_scores:0))return 1u;
#else
        if(result?st_sram_save_profile(&st_main_game,&st_main_scores):st_sram_save(&st_main_game))return 1u;
#endif
    }while(retry_prompt());
    /* Finishing already inserted the score in RAM. If the player backs
     * out of a failed result, Continue must see only committed scores. */
    if(result)st_main_saved_game_status=st_sram_load_status_scores(&st_main_scores);
    return 0u;
}
