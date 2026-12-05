/* Generate the OLD schema-17 image with the actual ordinary native codec.
 * Test-only synthetic endings, not a claim of gameplay completion. */
#include "save_codec.h"
#include "career.h"
#include "campaign.h"
#include "experiment.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[ST_SAVE_RAM_BYTES];
static STGame g;
static STHighScores scores;
static void start(uint8_t *bank,uint32_t seed,uint8_t difficulty,const char *name){
    assert(st_game_new(&g,seed,difficulty));
    assert(st_career_copy_name(g.commander_name,name));
    st_save_store_profile_slots(bank,&g,&scores);
}
int main(int argc,char **argv){
    FILE *out;
    uint8_t *b1=ram+ST_SAVE_RAM_BANK_BYTES,*b2=b1+ST_SAVE_RAM_BANK_BYTES;
    uint8_t *b3=b2+ST_SAVE_RAM_BANK_BYTES;
    if(argc!=2 && argc!=3)return 2;
    if(argc==3 && strcmp(argv[2],"--legend"))return 2;
    assert(ST_SAVE_VERSION==17u);
    st_scores_clear(&scores);
    start(ram,110000u,4u,"MIRA VOSS");
    g.experiment_offer=ST_EVENT_NO_LOCATION;g.experiment_status=ST_EX_READY;
    g.days=199u;
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_save_store_profile_slots(ram,&g,&scores);
    assert(st_save_load_slots(&g,ram));
    start(ram,110001u,2u,"ORION VALE");
    st_scores_clear(&scores);
    start(b1,110002u,1u,"TESSA REED");
    assert(st_career_finish(&g,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(b1,&g,&scores);
    st_scores_clear(&scores);
    start(b2,110003u,3u,"DORIAN THORN");
    g.hull=0u;g.game_over=ST_CAREER_PENDING_DEFEAT;
    assert(st_career_finish(&g,&scores,ST_CAREER_DEFEAT));
    st_save_store_profile_slots(b2,&g,&scores);
    memset(b3,0xff,ST_SAVE_RAM_BANK_BYTES);
    ram[ST_SAVE_RAM_BANK_BYTES-2u]=0x42u;
    ram[ST_SAVE_RAM_BANK_BYTES-1u]=0x01u;
    if(argc==3){
        unsigned i;
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        /* Real old-codec publication of synthetic ending fixtures. The
         * fifth result and its active four-win predecessor are both valid. */
        for(i=0u;i<5u;i++){
            char name[21];
            snprintf(name,sizeof(name),"LEGEND TEST %u",i+1u);
            start(ram,110010u+i,2u,name);
            g.days=(uint16_t)(i==4u?200u:201u);
            g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
            assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
            st_save_store_profile_slots(ram,&g,&scores);
        }
    }
    out=fopen(argv[1],"wb");
    if(!out)return 2;
    if(fwrite(ram,1,sizeof(ram),out)!=sizeof(ram)){fclose(out);return 2;}
    if(fclose(out))return 2;
    printf("PASS: native schema-17 fixture from original codec, %u-byte records\n",(unsigned)ST_SAVE_SLOT_BYTES);
    return 0;
}
