/* Diagnostic upper ROM bank; not part of the game. GPL-2.0-or-later. */
#pragma bank 16
#include <stdint.h>
uint16_t st_probe_rom16(void) __banked { return 0x16a5u; }
