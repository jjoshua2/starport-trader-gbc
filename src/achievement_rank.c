/* Explicit fixed-width NG+ ranking records, inside the same CRC transaction.
 * GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 76
#endif
#include "achievement_rank.h"
#ifdef ST_ACHIEVEMENT_SAVE_LAB
#include "career.h"
#include <string.h>
#define NG_ENDING (ST_SCORE_MAX_NAME+1u)
#define NG_BUDGET ST_SAVE_SCORE_ENTRY_BYTES
static uint8_t eligible(uint8_t mode,uint8_t scenario,uint8_t budget,uint8_t difficulty){
    if(budget<20u || budget>25u || difficulty>=ST_DIFFICULTIES)return 0u;
    if(!mode)return !scenario && budget>20u;
    if(mode==3u)return !scenario && difficulty==4u;
    if(!scenario || scenario>8u || (scenario&(scenario-1u)))return 0u;
    return mode==1u || (mode==2u && difficulty==3u && scenario<8u);
}
static uint8_t read_row(STNGScore *e,const volatile uint8_t *p){
    uint8_t i;uint32_t worth=0u;
    memset(e,0,sizeof(*e));
    if(!p[0])return 1u;
    for(i=0u;i<=ST_SCORE_MAX_NAME;i++)e->score.name[i]=(char)p[i];
    e->score.ending=p[NG_ENDING];e->score.difficulty=p[NG_ENDING+1u];
    e->score.days=(uint16_t)p[NG_ENDING+2u]|((uint16_t)p[NG_ENDING+3u]<<8);
    for(i=0u;i<4u;i++)worth|=(uint32_t)p[NG_ENDING+4u+i]<<(i*8u);
    e->score.worth=(int32_t)worth;e->budget=p[NG_BUDGET];e->mode=p[NG_BUDGET+1u];e->scenario=p[NG_BUDGET+2u];
    if(e->score.worth< -200000000L || e->score.worth>200000000L || e->score.name[ST_SCORE_MAX_NAME] || !st_career_name_valid(e->score.name) || e->score.ending>ST_SCORE_MOON ||
        !eligible(e->mode,e->scenario,e->budget,e->score.difficulty)){memset(e,0,sizeof(*e));return 0u;}
    return 1u;
}
static void write_row(volatile uint8_t *p,const STNGScore *e){
    uint8_t i;uint32_t worth=(uint32_t)e->score.worth;
    for(i=0u;i<=ST_SCORE_MAX_NAME;i++)p[i]=(uint8_t)e->score.name[i];
    p[NG_ENDING]=e->score.ending;p[NG_ENDING+1u]=e->score.difficulty;
    p[NG_ENDING+2u]=(uint8_t)e->score.days;p[NG_ENDING+3u]=(uint8_t)(e->score.days>>8);
    for(i=0u;i<4u;i++)p[NG_ENDING+4u+i]=(uint8_t)(worth>>(i*8u));
    p[NG_BUDGET]=e->budget;p[NG_BUDGET+1u]=e->mode;p[NG_BUDGET+2u]=e->scenario;
}
uint8_t st_ng_read_scores(STNGScores *out,const volatile uint8_t *ram,uint8_t index) ST_SAVE_BANKED {
    uint8_t i;const volatile uint8_t *p;
    memset(out,0,sizeof(*out));if(index>=2u)return 0u;
    p=&ram[(uint16_t)ST_SAVE_NG_OFFSET(index)];
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++,p+=ST_SAVE_NG_ENTRY_BYTES)
        if(!read_row(&out->entries[i],p)){memset(out,0,sizeof(*out));return 0u;}
    return 1u;
}
void st_ng_write_scores(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g,
    const STAchievementState *achievement,uint8_t prior_ending) ST_SAVE_BANKED {
    STNGScores table;STNGScore entry;uint8_t i,j;int32_t points,old_points;
    volatile uint8_t *dst=&ram[(uint16_t)ST_SAVE_NG_OFFSET(next)];
#ifdef ST_ACHIEVEMENT_REVIEW
    if(g->frontier.charter)prior_ending=1u;
#endif
    if(prior_ending || !eligible(achievement->mode,achievement->modifier_mask,achievement->starting_budget,g->difficulty) ||
        (g->game_over!=ST_CAREER_DEFEAT && g->game_over!=ST_CAREER_RETIRED && g->game_over!=ST_CAREER_CHARTERED)){
        if(previous<2u){const volatile uint8_t *src=&ram[(uint16_t)ST_SAVE_NG_OFFSET(previous)];for(i=0u;i<ST_SAVE_NG_BYTES;i++)dst[i]=src[i];}
        else for(i=0u;i<ST_SAVE_NG_BYTES;i++)dst[i]=0u;
        return;
    }
    (void)st_ng_read_scores(&table,ram,previous);
    {
        memset(&entry,0,sizeof(entry));memcpy(entry.score.name,g->commander_name,sizeof(entry.score.name));
        entry.score.ending=g->game_over==ST_CAREER_CHARTERED?ST_SCORE_MOON:g->game_over==ST_CAREER_RETIRED?ST_SCORE_RETIRED:ST_SCORE_KILLED;
        entry.score.difficulty=g->difficulty;entry.score.days=g->days;entry.score.worth=st_career_worth(g);
        entry.budget=achievement->starting_budget;entry.mode=achievement->mode;entry.scenario=achievement->modifier_mask;
        points=st_career_entry_points(&entry.score);
        for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
            const STHighScore *old=&table.entries[i].score;old_points=st_career_entry_points(old);
            if(!old->name[0] || points>old_points || (points==old_points && (entry.score.worth>old->worth ||
                (entry.score.worth==old->worth && entry.score.days>old->days)))){
                for(j=ST_SCORE_HIGHSCORES-1u;j>i;--j)table.entries[j]=table.entries[j-1u];
                table.entries[i]=entry;break;
            }
        }
    }
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++,dst+=ST_SAVE_NG_ENTRY_BYTES)write_row(dst,&table.entries[i]);
}
#endif
