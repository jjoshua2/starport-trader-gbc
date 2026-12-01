/* Standalone destructive SRAM diagnostic; never link into the game.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 0
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>

#ifndef PROBE_BANKS
#define PROBE_BANKS 4
#endif
#if PROBE_BANKS != 4 && PROBE_BANKS != 16
#error Expected four or sixteen MBC5 RAM banks
#endif

#define RAM ((volatile uint8_t *)0xa000u)
#define BANK_BYTES 8192u

/* Each address line and each bank changes the pattern. The complementary
 * second phase checks both states of every bit. Write higher selectors
 * first: on a mirroring mapper the lowest selector wins. Report masks,
 * not a capacity assertion about absent or inaccessible banks. */
static uint8_t pattern(uint8_t bank, uint16_t offset) {
    return (uint8_t)(offset ^ (offset >> 8) ^ (bank * 13u) ^ 0x53u);
}

static void write_phase(uint8_t phase) {
    uint8_t bank = PROBE_BANKS;
    uint16_t i;
    ENABLE_RAM;
    while (bank) {
        --bank;
        SWITCH_RAM(bank);
        for (i=0; i<BANK_BYTES; ++i)
            RAM[i] = pattern(bank,i) ^ phase;
    }
    SWITCH_RAM(0);
    DISABLE_RAM;
}

static void read_masks(uint16_t *first, uint16_t *second) {
    uint8_t bank, a, b, v, expected;
    uint16_t i;
    *first = *second = 0;
    ENABLE_RAM;
    for (bank=0; bank<PROBE_BANKS; ++bank) {
        a=b=1;
        SWITCH_RAM(bank);
        for (i=0; i<BANK_BYTES; ++i) {
            expected=pattern(bank,i);
            v=RAM[i];
            if (v!=expected) a=0;
            if (v!=(uint8_t)(expected^0xffu)) b=0;
            if (!a && !b) break;
        }
        if (a) *first |= (uint16_t)1u<<bank;
        if (b) *second |= (uint16_t)1u<<bank;
    }
    SWITCH_RAM(0);
    DISABLE_RAM;
}

#ifdef PROBE_ROM_4M
/* Signatures are inserted into the otherwise unused upper-bank tails
 * by scripts/stamp_cartridge_probe.py. Code is in the fixed bank. */
static uint8_t probe_upper_rom(void) {
    volatile const uint8_t *signature=(volatile const uint8_t *)0x7ff0u;
    uint16_t bank;
    uint8_t i,ok=1;
    for (bank=2; bank<256u; ++bank) {
        SWITCH_ROM((uint8_t)bank);
        for (i=0;i<16u;++i) {
            if (signature[i]!=(uint8_t)((bank*13u)^i^0xa5u)) ok=0;
        }
    }
    SWITCH_ROM(1);
    return ok;
}
#endif

/* GBDK printf does not promise field-width/zero-padding support. */
static void print_mask(const char *label, uint16_t mask) {
    static const char hex[]="0123456789abcdef";
    printf("%s",label);
    putchar(hex[(mask>>12)&15u]);
    putchar(hex[(mask>>8)&15u]);
    putchar(hex[(mask>>4)&15u]);
    putchar(hex[mask&15u]);
    putchar('\n');
}

static void report(void) {
    uint16_t first,second;
    cls();
    printf("CART MEMORY PROBE\n");
    printf("TEST BANKS: %u\n",(unsigned int)PROBE_BANKS);
#ifdef PROBE_ROM_4M
    printf("ROM 2-255: %s\n",probe_upper_rom()?"PASS":"FAIL");
#endif
    printf("READING SRAM...\n");
    read_masks(&first,&second);
    print_mask("P1 MASK: ",first);
    print_mask("P2 MASK: ",second);
    printf("\nERASES ALL SAVES!\n");
    printf("BACK UP FIRST.\n");
    printf("A+START WRITE P1\n");
    printf("B+START WRITE P2\n");
    printf("POWER OFF TO CHECK\n");
    printf("READY\n");
}

void main(void) {
    uint8_t keys;
    DISPLAY_ON;
    report(); /* Cold boot is strictly read-only. */
    for (;;) {
        /* Require release after boot and each phase, then an exact chord.
         * Holding buttons during boot cannot trigger an automatic write. */
        while (joypad()) wait_vbl_done();
        do {
            wait_vbl_done();
            keys=joypad();
        } while (keys!=(J_A|J_START) && keys!=(J_B|J_START));
        cls();
        printf("WRITING SRAM...\n");
        write_phase(keys==(J_A|J_START)?0u:0xffu);
        report();
    }
}
