/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Optional controller and cartridge smoke test with the SameBoy core. */
#include <gb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { COLUMNS = 20, ROWS = 18, SCREEN_BYTES = ROWS * (COLUMNS + 1) };
static uint32_t pixels[160 * 144];

static uint32_t encode_rgb(GB_gameboy_t *gb, uint8_t r, uint8_t g, uint8_t b){
    (void)gb;
    return (uint32_t)r << 16 | (uint32_t)g << 8 | b;
}

static void read_screen(GB_gameboy_t *gb, char screen[SCREEN_BYTES]){
    const uint8_t *vram=GB_get_direct_access(gb,GB_DIRECT_ACCESS_VRAM,NULL,NULL);
    for(size_t row=0;row<ROWS;row++){
        for(size_t col=0;col<COLUMNS;col++){
            uint8_t tile=vram[0x1800+32*row+col];
            screen[(COLUMNS+1)*row+col]=tile<95u ? (char)(tile+' ') : '.';
        }
        screen[(COLUMNS+1)*row+COLUMNS]='\0';
    }
}

static void frames(GB_gameboy_t *gb, unsigned count){
    while(count--)GB_run_frame(gb);
}

static void expect(GB_gameboy_t *gb, const char *label){
    char screen[SCREEN_BYTES];
    for(unsigned elapsed=0;elapsed<2000;elapsed++){
        read_screen(gb,screen);
        for(size_t row=0;row<ROWS;row++){
            if(strstr(screen+(COLUMNS+1)*row,label)){
                frames(gb,45);
                return;
            }
        }
        GB_run_frame(gb);
    }
    fprintf(stderr,"SameBoy timed out waiting for: %s\n",label);
    for(size_t row=0;row<ROWS;row++)fprintf(stderr,"%s\n",screen+(COLUMNS+1)*row);
    exit(EXIT_FAILURE);
}

static void press(GB_gameboy_t *gb, GB_key_t key){
    GB_set_key_state(gb,key,true);
    frames(gb,12);
    GB_set_key_state(gb,key,false);
    frames(gb,45);
}

static GB_gameboy_t *boot(const char *rom, const char *boot_rom,
                          const uint8_t *battery, size_t battery_size){
    GB_gameboy_t *gb=GB_init(GB_alloc(),GB_MODEL_CGB_E);
    if(GB_load_rom(gb,rom) || GB_load_boot_rom(gb,boot_rom)){
        fprintf(stderr,"Cannot load cartridge or SameBoy boot ROM\n");
        exit(EXIT_FAILURE);
    }
    if(battery)GB_load_battery_from_buffer(gb,battery,battery_size);
    GB_set_pixels_output(gb,pixels);
    GB_set_rgb_encode_callback(gb,encode_rgb);
    GB_set_turbo_mode(gb,true,true);
    expect(gb,"START: NEW GAME");
    if(!GB_is_cgb_in_cgb_mode(gb)){
        fprintf(stderr,"Expected native Game Boy Color mode\n");
        exit(EXIT_FAILURE);
    }
    return gb;
}

int main(int argc, char **argv){
    uint8_t battery[8192];
    char before[SCREEN_BYTES],after[SCREEN_BYTES];
    GB_gameboy_t *gb;

    if(argc!=3){
        fprintf(stderr,"Usage: %s GAME.gbc cgb_boot.bin\n",argv[0]);
        return EXIT_FAILURE;
    }
    gb=boot(argv[1],argv[2],NULL,0);
    press(gb,GB_KEY_SELECT);
    expect(gb,"NEW COMMANDER");
    press(gb,GB_KEY_B);
    expect(gb,"START: NEW GAME");
    press(gb,GB_KEY_START);
    expect(gb,"Credits: 1000");
    press(gb,GB_KEY_A);
    expect(gb,"BUY  Cr:1000");
    press(gb,GB_KEY_A);
    expect(gb,"Buy: Water");
    press(gb,GB_KEY_A);
    expect(gb,"A: Quantity");
    press(gb,GB_KEY_B);
    expect(gb,"1/15 bays");
    press(gb,GB_KEY_START);
    expect(gb,"START: SAVE");
    read_screen(gb,before);
    if(!strncmp(before+3*(COLUMNS+1),"Credits: 1000",13)){
        fprintf(stderr,"Buying Water did not deduct credits\n");
        return EXIT_FAILURE;
    }
    if(GB_save_battery_size(gb)!=(int)sizeof(battery) ||
       GB_save_battery_to_buffer(gb,battery,sizeof(battery))){
        fprintf(stderr,"Expected 8192 bytes of cartridge SRAM\n");
        return EXIT_FAILURE;
    }
    GB_dealloc(gb);

    gb=boot(argv[1],argv[2],battery,sizeof(battery));
    expect(gb,"A: CONTINUE");
    press(gb,GB_KEY_A);
    expect(gb,"1/15 bays");
    read_screen(gb,after);
    if(memcmp(before,after,sizeof(before))){
        fprintf(stderr,"Cold start changed the saved port state\n");
        return EXIT_FAILURE;
    }
    GB_dealloc(gb);
    puts("PASS: SameBoy CGB-E boot, controller trade and exact hub restore from battery SRAM");
    return EXIT_SUCCESS;
}
