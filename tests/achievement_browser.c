/* Read-only terminal prototype for private experimental saves. */
#include "achievement_experience.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static STGame game;
static STAchievementState state;
int main(int argc,char **argv){
    FILE *f;
    unsigned i,slot=1u;uint8_t hit;
    char cmd[32],headline[96];
    STAchView view;STAchUI ui;STProfileProgress progress={0};char row[21];
    if(argc<2 || argc>3){fprintf(stderr,"Usage: %s PRIVATE_SAVE [1..4]\n",argv[0]);return 2;}
    if(argc==3)slot=(unsigned)strtoul(argv[2],0,10);
    if(slot<1u || slot>4u)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    if(fseek(f,(long)(slot-1u)*ST_SAVE_RAM_BANK_BYTES,SEEK_SET) || fread(ram,1,sizeof(ram),f)!=sizeof(ram)){fclose(f);return 2;}
    fclose(f);
    if(!st_save_recover_slots(&game,ram) || !st_save_load_achievements(&state,ram)){
        fputs("Not a readable private achievement save.\n",stderr);return 1;
    }
    (void)st_save_load_progress_slots(&progress,ram);
    st_ach_view(&view,&state,&game,progress.moon_victories,(uint8_t)(slot-1u));st_ach_ui_open(&ui);
    for(;;){
        puts("");
        for(i=0;i<ST_ACH_UI_ROWS;i++){st_ach_ui_row(&ui,&view,(uint8_t)i,row);printf("|%-20s|\n",row);}
        puts("w/s: up/down  a/d: page  e: A  b: B  f: SELECT  q: quit");
        if(!fgets(cmd,sizeof(cmd),stdin) || cmd[0]=='q')break;
        hit=cmd[0]=='w'?ST_ACH_UI_UP:cmd[0]=='s'?ST_ACH_UI_DOWN:cmd[0]=='a'?ST_ACH_UI_LEFT:cmd[0]=='d'?ST_ACH_UI_RIGHT:cmd[0]=='e'?ST_ACH_UI_A:cmd[0]=='b'?ST_ACH_UI_B:cmd[0]=='f'?ST_ACH_UI_SELECT:0u;
        if(st_ach_ui_key(&ui,&view,hit)==ST_ACH_UI_EXIT)break;
    }
    if(st_legacy_headline(&state,headline))printf("%s\n",headline);
    return 0;
}
