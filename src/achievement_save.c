/* Achievement record helpers in a dedicated bank; the codec owns CRC and
 * publication order. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 82
#endif
#include "achievement_save.h"
#include "career.h"
#include "campaign.h"
#include <string.h>
#ifdef ST_ACHIEVEMENT_SAVE_LAB
uint8_t st_ach_save_read_story(STAchievementStory *out,const volatile uint8_t *ram,uint8_t position,uint8_t index) ST_SAVE_BANKED {
    STLegacyEntry entry;
    uint8_t i;
    const volatile uint8_t *src;
    memset(out,0,sizeof(*out));
    if(index>=2u || !st_save_read_legacy_entry_at(&entry,ram,position,index))return 0u;
    {uint16_t offset=(uint16_t)(ST_SAVE_ACH_OFFSET(index)+ST_ACH_STATE_BYTES+(uint16_t)position*2u*ST_ACH_MASK_BYTES);
     src=&ram[offset];}
    strcpy(out->name,entry.name);
    out->ending=entry.ending==ST_SCORE_MOON?ST_CAREER_CHARTERED:ST_CAREER_DEFEAT;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++){
        out->facts[i]=src[i];out->new_facts[i]=src[ST_ACH_MASK_BYTES+i];
    }
    if(!st_ach_story_valid(out)){memset(out,0,sizeof(*out));return 0u;}
    return 1u;
}
uint8_t st_ach_save_choose_story(STAchievementStory *out,const volatile uint8_t *ram,const char *name,uint8_t *fact,uint8_t index,uint8_t count) ST_SAVE_BANKED {
    uint8_t pass,i,j;
    for(pass=0u;pass<2u;pass++)for(i=0u;i<count;i++){
        if(!st_ach_save_read_story(out,ram,i,index) || !strcmp(out->name,name))continue;
        for(j=0u;j<ST_ACH_COUNT;j++)if((pass?out->facts:out->new_facts)[j>>3]&(1u<<(j&7u))){*fact=j;return 1u;}
    }
    memset(out,0,sizeof(*out));return 0u;
}
void st_ach_save_write(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g,
                       const STAchievementState *achievement,uint8_t prior_ending) ST_SAVE_BANKED {
    uint16_t offset=(uint16_t)ST_SAVE_ACH_OFFSET(next);
    volatile uint8_t *dst=&ram[offset];
    volatile uint8_t *history=dst+ST_ACH_STATE_BYTES;
    uint16_t i;
    st_ach_encode(dst,achievement);
    if(previous<2u){
        uint16_t prior_offset=(uint16_t)(ST_SAVE_ACH_OFFSET(previous)+ST_ACH_STATE_BYTES);
        const volatile uint8_t *src=&ram[prior_offset];
        for(i=0u;i<ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i++)history[i]=src[i];
    }else{
        for(i=0u;i<ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i++)history[i]=0u;
    }
    /* Rotate exactly when write_progress archives a captain, never on a
     * repeated result save or retirement. Names remain in the existing
     * parallel legacy entry, so no new identifier or duplicated name. */
    if(!prior_ending && (g->game_over==ST_CAREER_DEFEAT ||
        (g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought && g->current==ST_EVENT_UTOPIA))){
        STAchievementStory story;
        st_ach_story(achievement,g,&story);
        for(i=ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i>2u*ST_ACH_MASK_BYTES;i--)
            history[i-1u]=history[i-1u-2u*ST_ACH_MASK_BYTES];
        for(i=0u;i<ST_ACH_MASK_BYTES;i++){
            history[i]=story.facts[i];history[ST_ACH_MASK_BYTES+i]=story.new_facts[i];
        }
    }
}
#endif
