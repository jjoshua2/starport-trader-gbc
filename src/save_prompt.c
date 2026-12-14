/* Cartridge write feedback. GPL-2.0-or-later */
#pragma bank 23
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "main_screen.h"
#include "audio.h"
#include "career.h"
#include "cinematic.h"
#include "sram_gb.h"
#include "ui_colors.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif
#ifdef ST_MOON_FINALE_PREVIEW
#define PAGE_MOON_FINALE 47u
#endif

/* Result retry must survive reloading the committed rankings after a
 * failed write. The finished game stays live; never finish it twice. */
static STHighScores pending_result_scores;
static uint8_t pending_result_cue;

/* Use GBDK's STAT-safe byte reader. Linking the full rectangle reader
 * exceeds the fixed ROM budget of the integrated cartridge. */
static void read_footer(uint8_t *dst){
    uint8_t i,*row=(uint8_t *)((LCDC_REG&0x08u)?0x9e00u:0x9a00u);
    for(i=0u;i<20u;i++){
        /* Keep an audio VBlank interrupt from separating the library's
         * STAT check from its VRAM read. Release interrupts each column. */
        __critical {
            dst[i]=get_vram_byte(row+i);
            dst[20u+i]=get_vram_byte(row+32u+i);
        }
    }
}

/* Borrow two console rows only on failure. Restore both tile and attribute
 * data so cancelling from an open menu leaves its selection intact. */
static uint8_t retry_prompt(uint8_t initial){
    uint8_t saved[80],prompt[40],i,keys;
    /* Local owns palette zero for its technology key. Its ordinary
     * information palette stays readable without recoloring the map. */
    uint8_t palette=st_main_page==PAGE_MAP && st_main_map_local?ST_UI_INFO:0u;
    const char *message=initial?
        "  NEW SAVE FAILED   " " A:Retry B:Title    ":
        "    SAVE FAILED     " " A: Retry   B: Back ";
    st_audio_play(ST_AUDIO_DENIED);
    for(i=0;i<40u;i++)prompt[i]=(uint8_t)(message[i]-' ');
    VBK_REG=VBK_ATTRIBUTES;
    read_footer(saved+40u);
    fill_bkg_rect(0u,16u,20u,2u,palette);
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

static uint8_t checkpoint(uint8_t result,uint8_t initial){
    do{
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_ach_live_save(&st_main_game,result?&st_main_scores:0))return 1u;
#else
        if(result?st_sram_save_profile(&st_main_game,&st_main_scores):st_sram_save(&st_main_game))return 1u;
#endif
        /* Terminal failures get their own unsaved-result page. Ordinary
         * active checkpoints keep the existing retry/back footer. */
        if(result)break;
    }while(retry_prompt(initial));
    /* Finishing already inserted the score in RAM. Keep the public table
     * committed-only; the separate pending snapshot survives for Retry.
     * Cancelling creation also refreshes any recovered prior slot status. */
    if(result || initial)st_main_saved_game_status=st_sram_load_status_scores(&st_main_scores);
    return 0u;
}

uint8_t st_checkpoint(uint8_t result) ST_MAIN_BANKED {
    return checkpoint(result,0u);
}

uint8_t st_initial_checkpoint(void) ST_MAIN_BANKED {
    /* The constructor has run once. Retry only the writer, preserving
     * the generated galaxy, captain, setup and live achievement evidence. */
    if(!checkpoint(0u,1u))return 0u;
    st_main_saved_game_status=ST_SAVE_ACTIVE;
    return 1u;
}

static void commit_result(void){
    st_main_final_frames=0u;
    if(!st_checkpoint(1u)){
        st_main_page=PAGE_RESULT_UNSAVED;
        st_audio_play(ST_AUDIO_DENIED);
        return;
    }
    st_main_saved_game_status=ST_SAVE_RESULT;
    st_main_page=PAGE_ENDING;
    /* No ending art, interlude, cue or durable achievement notice may
     * be published until the same atomic result has committed. */
    if(!st_cinematic_reduced_motion()){
        if(st_main_game.game_over!=ST_CAREER_CHARTERED)st_main_final_frames=105u;
#ifdef ST_MOON_FINALE_PREVIEW
        else if(st_main_game.campaign.moon_bought)st_main_page=PAGE_MOON_FINALE;
#endif
    }
    if(pending_result_cue!=ST_AUDIO_CUE_COUNT)st_audio_play(pending_result_cue);
}

void st_result_checkpoint(uint8_t cue) ST_MAIN_BANKED {
    memcpy(&pending_result_scores,&st_main_scores,sizeof(pending_result_scores));
    pending_result_cue=cue;
    commit_result();
}

uint8_t st_result_key(uint8_t key) ST_MAIN_BANKED {
    if(st_main_page!=PAGE_RESULT_UNSAVED && st_main_page!=PAGE_RESULT_DISCARD)return 0u;
    /* Back wins every chord, and changing pages retains the controller's
     * edge barrier so a held secondary button cannot accept the next page. */
    if(key&J_B){
        st_main_page=st_main_page==PAGE_RESULT_UNSAVED?PAGE_RESULT_DISCARD:PAGE_RESULT_UNSAVED;
        st_audio_play(ST_AUDIO_CANCEL);
    }else if(key&J_A){
        if(st_main_page==PAGE_RESULT_DISCARD){
            /* Continue, if available, reloads the last committed career.
             * Neither this discard nor returning to Title writes SRAM. */
            st_main_page=PAGE_TITLE;
            st_audio_play(ST_AUDIO_CANCEL);
        }else{
            memcpy(&st_main_scores,&pending_result_scores,sizeof(st_main_scores));
            commit_result();
        }
    }else return 1u;
    st_main_draw();
    return 1u;
}
