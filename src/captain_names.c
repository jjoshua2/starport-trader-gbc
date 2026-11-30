/* Captain name pools. SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 13
#endif
#include "captain_names.h"
#include <string.h>
static const char first_names[ST_CAPTAIN_NAME_POOL][10]={
    "AARON","ABEL","ADA","AELIN","AIDEN","ALARIC","ALBA","ALDEN",
    "ALEXA","ALIA","ALINA","AMARA","AMIR","ANA","ANDER","ANIKA",
    "ANSEL","ARIA","ARLEN","ARLO","ASHA","ASTER","ATLAS","AUREL",
    "AYLA","BLAIR","BRAM","BRYNN","CAEL","CAI","CALA","CALDER",
    "CALLA","CASSIAN","CATO","CELIA","CIAN","CLEO","CORA","CYRA",
    "DAX","DARIA","DELIA","DEV","DORIAN","EIRA","ELIAS","ELISE",
    "ELIO","ELIZA","ELORA","EMBER","ERIN","EZRA","FAYE","FELIX",
    "FINN","FLORA","FREYA","GALEN","GEMMA","HANA","HAZEL","HELIA",
    "IDA","ILYA","IMANI","INA","IRA","IRIS","IVAN","IVY",
    "JACE","JADE","JASPER","JONAH","JORA","JULES","KAI","KAIYA",
    "KALE","KARA","KEIR","KESTA","KIAN","KIRA","LANA","LEO",
    "LEON","LIAN","LINA","LUCAN","LUNA","LYRA","MARA","MARCUS",
    "MAREN","MIKA","MILO","MIRA","NASH","NIA","NIKO","NOA",
    "NOVA","ORION","ORLA","OTTO","PAX","QUINN","REI","REMY",
    "RHEA","RION","ROWAN","SAGE","SERA","SEREN","SILAS","SOLA",
    "TALA","TESSA","THEO","TORIN","VERA","VESPER","ZARA","ZEV"
};
static const char last_names[ST_CAPTAIN_NAME_POOL][10]={
    "ALDER","ARC","ARDEN","ASH","AVERY","AXEL","BAIN","BARR",
    "BELL","BLACK","BLAKE","BLOOM","BOWEN","BRANT","BRIAR","BRIGGS",
    "BROOK","CADE","CAIRN","CARR","CHASE","CLAY","COLE","COMET",
    "CORBIN","COVE","CREST","CROSS","DALE","DANE","DAXON","DEAN",
    "DELL","DRAKE","DUNE","EAST","ECHO","EDEN","EMBER","FALK",
    "FENN","FINCH","FLINT","FORD","FROST","GALE","GARN","GATE",
    "GLASS","GLEN","GRAY","GROVE","HALE","HART","HAVEN","HAWK",
    "HAYES","HEATH","HOLT","HUNT","IRON","IVES","JETT","KANE",
    "KERR","KESTREL","KLINE","KNOX","LANE","LARK","LEIGH","LIND",
    "LOCKE","LOWE","LUX","LYNN","MARCH","MARSH","MERCER","MILES",
    "MOON","MOSS","NASH","NORTH","NOVAK","OAK","ONYX","PACE",
    "PARK","PAXTON","PIERCE","PIKE","QUILL","RAINE","RAY","REED",
    "REESE","RENN","RIDGE","RIVERS","ROOK","ROWE","RUNE","SABLE",
    "SAGE","SHAW","SHORE","SKY","SLATE","SNOW","SOL","STAR",
    "STEEL","STONE","STORM","SWIFT","TATE","THORN","VALE","VANCE",
    "VEGA","VENN","VOSS","WARD","WELLS","WREN","YATES","ZANE"
};
static uint16_t next(uint16_t *state){
    uint16_t x=*state;
    if(!x)x=0xace1u;
    x^=(uint16_t)(x<<7u);x^=(uint16_t)(x>>9u);x^=(uint16_t)(x<<8u);
    *state=x;return x;
}
void st_captain_options(uint16_t *state,uint8_t options[ST_CAPTAIN_NAME_CHOICES]) ST_SCORE_BANKED {
    uint8_t i,start=(uint8_t)(next(state)&127u);
    uint8_t stride=(uint8_t)((next(state)&127u)|1u);
    /* Odd stride modulo 128 guarantees distinct choices. */
    for(i=0u;i<ST_CAPTAIN_NAME_CHOICES;i++){
        options[i]=start;start=(uint8_t)((start+stride)&127u);
    }
}
void st_captain_part(char *out,uint8_t surname,uint8_t index) ST_SCORE_BANKED {
    strcpy(out,surname?last_names[index&127u]:first_names[index&127u]);
}
void st_captain_full_name(char *out,uint8_t first,uint8_t last) ST_SCORE_BANKED {
    strcpy(out,first_names[first&127u]);strcat(out," ");strcat(out,last_names[last&127u]);
}
