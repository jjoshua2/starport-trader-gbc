/* Diagnostic upper ROM bank; not part of the game. GPL-2.0-or-later. */
#pragma bank 31
#include <stdint.h>
uint16_t st_probe_rom31(void) __banked { return 0x31b7u; }
