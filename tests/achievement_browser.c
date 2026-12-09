/* Read-only terminal prototype for private experimental saves. */
#include "achievement_experience.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static STGame game;
static STAchievementState state;
int main(int argc,char **argv){
    static const char *const labels[]={"Getting started","Economy","Exploration","Combat","Victories","Challenges","Discoveries"};
    FILE *f;
    unsigned cat=0,page=0,i,goal,n,slot=1u;
    char cmd[32],headline[96];
    STAchievementPage view;
    if(argc<2 || argc>3){fprintf(stderr,"Usage: %s PRIVATE_SAVE [1..4]\n",argv[0]);return 2;}
    if(argc==3)slot=(unsigned)strtoul(argv[2],0,10);
    if(slot<1u || slot>4u)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    if(fseek(f,(long)(slot-1u)*ST_SAVE_RAM_BANK_BYTES,SEEK_SET) || fread(ram,1,sizeof(ram),f)!=sizeof(ram)){fclose(f);return 2;}
    fclose(f);
    if(!st_save_recover_slots(&game,ram) || !st_save_load_achievements(&state,ram)){
        fputs("Not a readable private achievement save.\n",stderr);return 1;
    }
    for(;;){
        st_ach_page(&state,(uint8_t)cat,page,&view);
        n=st_ach_completion_progress(&state,&goal)+st_ach_has(state.profile,ST_ACH_COMPLETIONIST);
        printf("\nACHIEVEMENTS %u/%u\n%s %u/%u\n",n,ST_ACH_COUNT,labels[cat],view.earned,view.total);
        for(i=0;i<view.count;i++)printf("%u %s\n",i+1u,view.rows[i]);
        puts("n/p: page  c: category  1-8: details  q: quit");
        if(!fgets(cmd,sizeof(cmd),stdin) || cmd[0]=='q')break;
        if(cmd[0]=='c'){cat=(cat+1u)%ST_ACH_CATEGORIES;page=0;}
        else if(cmd[0]=='n' && (page+1u)*ST_ACH_PAGE_ROWS<view.total)++page;
        else if(cmd[0]=='p' && page)--page;
        else if(cmd[0]>='1' && cmd[0]<='8' && (i=(unsigned)(cmd[0]-'1'))<view.count){
            unsigned id=view.ids[i];
            n=st_ach_progress(&state,&game,id,&goal);
            printf("%s\n%s\n",st_ach_title(state.profile,id),st_ach_requirement(state.profile,id));
            if(!st_ach_catalog[id].hidden || st_ach_has(state.profile,id))printf("%u/%u\n",n,goal);
        }
    }
    if(st_legacy_headline(&state,headline))printf("%s\n",headline);
    return 0;
}
