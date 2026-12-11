#ifndef ST_ACH_SRAM_HOST_GB_H
#define ST_ACH_SRAM_HOST_GB_H
#include <stdint.h>
#define __banked
#define __nonbanked
/* Exercise the real adapter with an instrumented MBC5 SRAM window. */
void st_mock_enable_ram(void);
void st_mock_disable_ram(void);
void st_mock_switch_ram(uint8_t bank);
volatile uint8_t *st_mock_ram_window(void);
#define ENABLE_RAM st_mock_enable_ram()
#define DISABLE_RAM st_mock_disable_ram()
#define SWITCH_RAM(bank) st_mock_switch_ram(bank)
#define ST_SRAM_BASE st_mock_ram_window()
#endif
