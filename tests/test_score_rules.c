/* Exact high-score and point formulas in original Palm Space Trader. */
#include "score_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STHighScores scores;
static STHighScore item(const char *name,uint8_t ending,
                        uint16_t days,int32_t worth,uint8_t level){
    STHighScore s;
    memset(&s,0,sizeof(s));
    strncpy(s.name,name,ST_SCORE_MAX_NAME);
    s.name[ST_SCORE_MAX_NAME]='\0';
    s.ending=ending;s.days=days;s.worth=worth;s.difficulty=level;
    return s;
}
int main(void){
    STHighScore a,b,c,d,empty;
    uint8_t ending,difficulty;
    uint16_t days;
    int32_t worth;
    uint32_t cases=0;
    assert(st_score_current_worth(9000,1000,500,0)==9500);
    assert(st_score_current_worth(9000,1000,500,1)==509500);
    assert(st_score_points(ST_SCORE_KILLED,100,100000,2)==540);
    assert(st_score_points(ST_SCORE_RETIRED,100,100000,2)==570);
    assert(st_score_points(ST_SCORE_MOON,100,100000,2)==1800);
    assert(st_score_points(ST_SCORE_MOON,301,100000,2)==600);
    assert(st_score_points(ST_SCORE_MOON,300,100000,2)==600);
    assert(st_score_points(ST_SCORE_RETIRED,0,1000000,0)==1900);
    assert(st_score_points(ST_SCORE_RETIRED,0,2000000,0)==2090);
    assert(st_score_points(ST_SCORE_RETIRED,0,-99999999L,4)==-949995L);
    assert(st_score_points(3,10,1000,0)==-1);
    assert(st_score_points(ST_SCORE_MOON,0,1000,5)==-1);

    st_scores_clear(&scores);
    a=item("Alpha",ST_SCORE_RETIRED,20,1000,2);
    b=item("Beta",ST_SCORE_RETIRED,30,1000,2);
    c=item("Gamma",ST_SCORE_RETIRED,5,2000,2);
    d=item("Delta",ST_SCORE_KILLED,10,0,0);
    assert(st_scores_insert(&scores,&a)==0);
    assert(st_scores_insert(&scores,&b)==0); /* Original later-day tie order */
    assert(strcmp(scores.entries[1].name,"Alpha")==0);
    assert(st_scores_insert(&scores,&c)==0); /* Higher worth/points wins */
    assert(strcmp(scores.entries[1].name,"Beta")==0);
    assert(strcmp(scores.entries[2].name,"Alpha")==0);
    assert(st_scores_insert(&scores,&d)==-1);
    assert(strcmp(scores.entries[0].name,"Gamma")==0);
    assert(st_scores_insert(&scores,0)==-1);
    empty=item("",ST_SCORE_KILLED,0,100000,0);
    assert(st_scores_insert(&scores,&empty)==-1);
    assert(st_scores_insert(0,&a)==-1);
    st_scores_clear(&scores);
    assert(scores.entries[0].name[0]=='\0');

    for(ending=0;ending<3;ending++)
      for(difficulty=0;difficulty<5;difficulty++)
        for(worth=0;worth<=1000000L;worth+=25000L)
          for(days=0;days<=500;days+=25){
            int32_t score=st_score_points(ending,days,worth,difficulty);
            assert(score>=0);
            assert(st_score_points(ending,days,worth+25000L,difficulty)>=score);
            if(ending!=ST_SCORE_MOON)
                assert(st_score_points(ending,(uint16_t)(days+1u),worth,difficulty)==score);
            ++cases;
          }
    assert(cases==12915UL);
    printf("PASS: %lu scoring invariant cases, original endings, high-score ties and rankings\n",
           (unsigned long)cases);
    return 0;
}
