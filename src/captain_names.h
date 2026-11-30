/* Independent name-only randomness; no gameplay RNG or save state. */
#ifndef ST_CAPTAIN_NAMES_H
#define ST_CAPTAIN_NAMES_H
#include "score_rules.h"
#define ST_CAPTAIN_NAME_POOL 128u
#define ST_CAPTAIN_NAME_CHOICES 5u
/* Both pools live in ROM bank 13. Public helpers copy into caller buffers. */
void st_captain_options(uint16_t *state,uint8_t options[ST_CAPTAIN_NAME_CHOICES]) ST_SCORE_BANKED;
void st_captain_part(char *out,uint8_t surname,uint8_t index) ST_SCORE_BANKED;
void st_captain_full_name(char *out,uint8_t first,uint8_t last) ST_SCORE_BANKED;
#endif
