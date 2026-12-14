/* Banked name picker and retained custom editor. GPL-2.0-or-later */
#pragma bank 13
#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "captain_names.h"
#include "career_ui.h"
#include "sram_gb.h"
#include "ui_colors.h"

static uint16_t name_rng;
/* 0: clear, 1: retained name, 2: empty custom draft. Transient only. */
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
/* Dark captain registry: explicit focus and retained selection are
 * distinguished by both markers and color, without reducing name width.
 * Only these foreground fields change on a same-mode key press. */
static const palette_color_t registry_ink[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static void choice_mark(uint8_t side,uint8_t row,uint8_t chosen){
    uint8_t role=chosen?(side==column?ST_UI_HEADING:ST_UI_INFO):0u;
    gotoxy(side*10u,7u+row);
    putchar(chosen?(side==column?'>':'*'):' ');
    fill_bkg_rect_attributes(side*10u,7u+row,10u,1u,role);
    VBK_REG=VBK_TILES;
}
static void draw_column(uint8_t side){
    uint8_t i;
    char part[ST_SCORE_MAX_NAME+1u];
    fill_bkg_rect(side*10u,7u,10u,ST_CAPTAIN_NAME_CHOICES,0u);
    for(i=0u;i<ST_CAPTAIN_NAME_CHOICES;i++){
        st_captain_part(part,side,options[side][i]);
        gotoxy(side*10u+1u,7u+i);printf("%s",part);
        choice_mark(side,i,i==selected[side]);
    }
}
static void draw_preview(void){
    char part[ST_SCORE_MAX_NAME+1u];
    st_captain_full_name(part,options[0][selected[0]],options[1][selected[1]]);
    fill_bkg_rect(0u,5u,20u,1u,0u);
    gotoxy((20u-(uint8_t)strlen(part))/2u,5u);printf("%s",part);
}
static void draw_duplicate(uint8_t row){
    fill_bkg_rect(0u,row,20u,1u,0u);
    st_ui_color_row(row,ST_UI_DANGER);
    if(duplicate){gotoxy(0u,row);printf(duplicate==2u?"NAME REQUIRED":"NAME ALREADY USED");}
}
static void mark_caret(uint8_t pos,uint8_t active){
    gotoxy(pos,8u);putchar(active?'^':' ');
    set_bkg_attribute_xy(pos,7u,active?ST_UI_HEADING:ST_UI_INFO);
    VBK_REG=VBK_TILES;
}

uint8_t st_name_editor_key(char *name,uint8_t key) __banked {
    uint8_t i,old,old_duplicate=duplicate;
    char candidate[ST_SCORE_MAX_NAME+1u];
    if(custom){
        if(key & J_B){custom=0u;duplicate=0u;return ST_NAME_REBUILD;}
        if(key & J_A){
            if(!st_career_copy_name(candidate,draft))duplicate=2u;
            else if(accept(name,candidate))return ST_NAME_EXIT;
            if(duplicate!=old_duplicate)draw_duplicate(14u);
            return ST_NAME_STAY;
        }
        duplicate=0u;
        old=cursor;
        if(key & J_LEFT)cursor=cursor?cursor-1u:ST_SCORE_MAX_NAME-1u;
        else if(key & J_RIGHT)cursor=(uint8_t)((cursor+1u)%ST_SCORE_MAX_NAME);
        else if(key & (J_UP|J_DOWN)){
            for(i=0u;alphabet[i] && alphabet[i]!=draft[cursor];i++){}
            if(!alphabet[i])i=0u;
            if(key & J_UP)i=(uint8_t)((i+1u)%(sizeof(alphabet)-1u));
            else i=i?i-1u:sizeof(alphabet)-2u;
            draft[cursor]=alphabet[i];
            gotoxy(cursor,7u);putchar(draft[cursor]);
        }
        if(old!=cursor){mark_caret(old,0u);mark_caret(cursor,1u);}
        if(old_duplicate)draw_duplicate(14u);
        return ST_NAME_STAY;
    }
    if(key & J_B)return ST_NAME_EXIT;
    if(key & J_SELECT){begin_custom(name);return ST_NAME_REBUILD;}
    if(key & J_A){
        st_captain_full_name(candidate,options[0][selected[0]],options[1][selected[1]]);
        if(accept(name,candidate))return ST_NAME_EXIT;
        if(duplicate!=old_duplicate)draw_duplicate(16u);
        return ST_NAME_STAY;
    }
    duplicate=0u;
    old=column;
    if(key & J_LEFT)column=0u;
    else if(key & J_RIGHT)column=1u;
    else if(key & J_START){
        refresh(column);
        draw_column(column);
        draw_preview();
    }else if(key & (J_UP|J_DOWN)){
        i=selected[column];
        if(key & J_UP)selected[column]=i?i-1u:ST_CAPTAIN_NAME_CHOICES-1u;
        else selected[column]=(uint8_t)((i+1u)%ST_CAPTAIN_NAME_CHOICES);
        choice_mark(column,i,0u);
        choice_mark(column,selected[column],1u);
        draw_preview();
    }
    if(old!=column){
        choice_mark(old,selected[old],1u);
        choice_mark(column,selected[column],1u);
    }
    if(old_duplicate)draw_duplicate(16u);
    return ST_NAME_STAY;
}
void st_draw_name_editor(void) __banked {
    set_bkg_palette(0u,1u,registry_ink);
    st_ui_colors_begin(1u);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_INFO);
    st_registry_vista(1u);
    if(custom){
        st_console_heading(0u,ST_HEAD_CUSTOM);
        gotoxy(2,5);printf("20 characters max");
        gotoxy(0,7);printf("%s",draft);
        st_ui_color_row(7u,ST_UI_INFO);
        mark_caret(cursor,1u);
        st_console_rule(9u,ST_UI_INFO);
        gotoxy(1,11);printf("L/R: Move cursor");
        gotoxy(1,12);printf("U/D: Change letter");
        draw_duplicate(14u);
        st_ui_action_footer(ST_CTL_ACCEPT,ST_CTL_CANCEL,7u);
        return;
    }
    st_console_heading(0u,ST_HEAD_PICK);
    draw_preview();
    st_ui_color_row(5u,ST_UI_INFO);
    gotoxy(1,6);printf("FIRST     SURNAME");
    st_ui_color_row(6u,ST_UI_HEADING);
    draw_column(0u);draw_column(1u);
    gotoxy(1,12);printf("L/R: Pick column");
    gotoxy(1,13);printf("U/D: Pick name");
    gotoxy(1,14);printf("Start: Refresh");
    gotoxy(1,15);printf("Select: Custom");
    st_ui_color_row(14u,ST_UI_INFO);
    st_ui_color_row(15u,ST_UI_INFO);
    draw_duplicate(16u);
    st_ui_action_footer(ST_CTL_ACCEPT,ST_CTL_BACK,7u);
}
void st_name_picker_prepare(char *name,uint32_t seed,uint8_t has_save) __banked {
    uint8_t f[ST_CAPTAIN_NAME_CHOICES],l[ST_CAPTAIN_NAME_CHOICES],i;
    uint16_t state=name_seed(seed);
    /* Quick start chooses a name automatically. Recheck after any semantic
     * save recovery; a stale selection must not reuse a retained name. */
    if(name[0] && (!has_save || !used(name)))return;
    st_captain_options(&state,f);st_captain_options(&state,l);
    /* Try one more distinct candidate than the current captain, every
     * enabled ranking row and all retained legacy entries combined. */
    for(i=0u;i<2u+ST_SCORE_HIGHSCORES+ST_SAVE_NG_ROWS+ST_LEGACY_ENTRIES;i++){
        st_captain_full_name(name,(uint8_t)((f[0]+i)&127u),l[0]);
        if(!has_save || !used(name))return;
    }
}
