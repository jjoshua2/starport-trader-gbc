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

/* Borrow two console rows only on failure. Restore both tile and attribute
 * data so cancelling from an open menu leaves its selection intact. */
static uint8_t retry_prompt(void){
    uint8_t saved[80],prompt[40],i,keys;
    const char *message="    SAVE FAILED     " " A: Retry   B: Back ";
    st_audio_play(ST_AUDIO_DENIED);
    for(i=0;i<40u;i++)prompt[i]=(uint8_t)(message[i]-' ');
    VBK_REG=VBK_ATTRIBUTES;
    get_bkg_tiles(0u,16u,20u,2u,saved+40u);
    fill_bkg_rect(0u,16u,20u,2u,0u);
    VBK_REG=VBK_TILES;
    get_bkg_tiles(0u,16u,20u,2u,saved);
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
    return 0u;
}
