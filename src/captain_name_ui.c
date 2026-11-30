/* Banked name picker and retained custom editor. GPL-2.0-or-later */
#pragma bank 13
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "captain_names.h"
#include "career_ui.h"
#include "sram_gb.h"

static uint16_t name_rng;
static uint8_t options[2][ST_CAPTAIN_NAME_CHOICES],selected[2],column,custom,cursor,duplicate;
static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-'";
static char draft[ST_SCORE_MAX_NAME+1u];

static uint16_t name_seed(uint32_t seed){
    return (uint16_t)(seed^(seed>>16u)^0x93d7u^((uint16_t)st_sram_selected_slot()<<12u));
}
static uint8_t used(const char *name){
    uint8_t result;
    ENABLE_RAM;SWITCH_RAM(st_sram_selected_slot());
    result=st_save_name_used_slots((volatile uint8_t *)0xA000u,name);
    DISABLE_RAM;
    return result;
}
static void refresh(uint8_t side){
    uint8_t previous=options[side][0];
    st_captain_options(&name_rng,options[side]);
    if(options[side][0]==previous){
        /* Guarantee a visibly different first option on refresh. */
        uint8_t t=options[side][0];options[side][0]=options[side][1];options[side][1]=t;
    }
    selected[side]=0u;duplicate=0u;
}
void st_name_editor_begin(uint32_t seed) __banked {
    name_rng=name_seed(seed);
    refresh(0u);refresh(1u);column=0u;custom=0u;duplicate=0u;
}
static void begin_custom(const char *name){
    uint8_t i=0u;
    if(!name[0])name="COMMANDER";
    memset(draft,' ',ST_SCORE_MAX_NAME);
    while(i<ST_SCORE_MAX_NAME && name[i]){draft[i]=name[i];i++;}
    draft[ST_SCORE_MAX_NAME]=0;cursor=0u;custom=1u;duplicate=0u;
}
static uint8_t accept(char *name,const char *candidate){
    if(used(candidate)){duplicate=1u;return 0u;}
    return st_career_copy_name(name,candidate);
}
uint8_t st_name_editor_key(char *name,uint8_t key) __banked {
    uint8_t i;
    char candidate[ST_SCORE_MAX_NAME+1u];
    if(custom){
        if(key & J_B){custom=0u;duplicate=0u;return 0u;}
        if(key & J_A){
            if(st_career_copy_name(candidate,draft))return accept(name,candidate);
            return 0u;
        }
        duplicate=0u;
        if(key & J_LEFT)cursor=cursor?cursor-1u:ST_SCORE_MAX_NAME-1u;
        else if(key & J_RIGHT)cursor=(uint8_t)((cursor+1u)%ST_SCORE_MAX_NAME);
        else if(key & (J_UP|J_DOWN)){
            for(i=0u;alphabet[i] && alphabet[i]!=draft[cursor];i++){}
            if(!alphabet[i])i=0u;
            if(key & J_UP)i=(uint8_t)((i+1u)%(sizeof(alphabet)-1u));
            else i=i?i-1u:sizeof(alphabet)-2u;
            draft[cursor]=alphabet[i];
        }
        return 0u;
    }
    if(key & J_B)return 1u;
    if(key & J_SELECT){begin_custom(name);return 0u;}
    if(key & J_A){
        st_captain_full_name(candidate,options[0][selected[0]],options[1][selected[1]]);
        return accept(name,candidate);
    }
    duplicate=0u;
    if(key & J_LEFT)column=0u;
    else if(key & J_RIGHT)column=1u;
    else if(key & J_START)refresh(column);
    else if(key & J_UP)selected[column]=selected[column]?selected[column]-1u:ST_CAPTAIN_NAME_CHOICES-1u;
    else if(key & J_DOWN)selected[column]=(uint8_t)((selected[column]+1u)%ST_CAPTAIN_NAME_CHOICES);
    return 0u;
}
void st_draw_name_editor(void) __banked {
    uint8_t i,j;
    char part[ST_SCORE_MAX_NAME+1u];
    if(custom){
        gotoxy(0,0);printf("COMMANDER NAME");
        gotoxy(0,3);printf("Choose up to 20");
        gotoxy(0,4);printf("characters.");
        gotoxy(0,7);printf("%s",draft);
        gotoxy(cursor,8);putchar('^');
        gotoxy(0,11);printf("L/R: MOVE");
        gotoxy(0,12);printf("U/D: CHANGE LETTER");
        if(duplicate){gotoxy(0,14);printf("NAME ALREADY USED");}
        gotoxy(0,15);printf("A: ACCEPT NAME");
        gotoxy(0,17);printf("B: CANCEL");
        return;
    }
    gotoxy(0,0);printf("CHOOSE CAPTAIN");
    st_captain_full_name(part,options[0][selected[0]],options[1][selected[1]]);
    gotoxy(0,2);printf("%s",part);
    gotoxy(0,4);printf("FIRST     SURNAME");
    for(j=0u;j<2u;j++)for(i=0u;i<ST_CAPTAIN_NAME_CHOICES;i++){
        st_captain_part(part,j,options[j][i]);
        gotoxy(j*10u,5u+i);
        putchar(i==selected[j]?(j==column?'>':'*'):' ');
        printf("%s",part);
    }
    gotoxy(0,11);printf("L/R COLUMN U/D NAME");
    gotoxy(0,12);printf("START: REFRESH");
    gotoxy(0,13);printf("SELECT: CUSTOM");
    if(duplicate){gotoxy(0,15);printf("NAME ALREADY USED");}
    gotoxy(0,17);printf("A: ACCEPT B: BACK");
}
void st_name_picker_prepare(char *name,uint32_t seed,uint8_t has_save) __banked {
    uint8_t f[ST_CAPTAIN_NAME_CHOICES],l[ST_CAPTAIN_NAME_CHOICES],i;
    uint16_t state=name_seed(seed);
    /* Quick start chooses a name automatically. Recheck after any semantic
     * save recovery; a stale selection must not reuse a retained name. */
    if(name[0] && (!has_save || !used(name)))return;
    st_captain_options(&state,f);st_captain_options(&state,l);
    /* At most nine names are remembered (current + three rankings + five
     * legacy entries). Ten distinct candidates suffice even in worst case. */
    for(i=0u;i<10u;i++){
        st_captain_full_name(name,(uint8_t)((f[0]+i)&127u),l[0]);
        if(!has_save || !used(name))return;
    }
}
