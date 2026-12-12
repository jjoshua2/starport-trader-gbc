/* Minimal host APU register shim; not linked into the cartridge. GPL-2.0-or-later. */
#ifndef ST_TEST_AUDIO_GB_H
#define ST_TEST_AUDIO_GB_H
#include <stdint.h>
#include <assert.h>
#define __banked
#define NONBANKED
#define __critical
#define AUDENA_OFF 0u
#define AUDENA_ON 0x80u
#define AUDLEN_DUTY_12_5 0u
#define AUDLEN_DUTY_25 0x40u
#define AUDLEN_DUTY_50 0x80u
#define AUDHIGH_RESTART 0x80u
#define AUDHIGH_LENGTH_ON 0x40u
#define AUDVOL_VOL_LEFT(n) ((n)<<4)
#define AUDVOL_VOL_RIGHT(n) (n)
static volatile uint16_t sys_time;
static uint8_t NR10_REG, NR11_REG, NR12_REG, NR13_REG, NR14_REG;
static uint8_t NR21_REG, NR22_REG, NR23_REG, NR24_REG;
static uint8_t NR30_REG, NR31_REG, NR32_REG, NR33_REG, NR34_REG;
static uint8_t NR41_REG, NR42_REG, NR43_REG, NR44_REG;
static uint8_t NR50_REG, NR51_REG, NR52_REG, AUD3WAVE[16];
static void (*vblank)(void);
static inline void add_VBL(void (*handler)(void)) {
    assert(!vblank);
    vblank = handler;
}
static inline void remove_VBL(void (*handler)(void)) {
    assert(vblank == handler);
    vblank = 0;
}
#endif
