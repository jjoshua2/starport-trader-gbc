/* Saved quest identities and public map targets. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 31
#endif
#include "map_projection.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif

/* Only worlds already named by st_draw_campaign_log. Never disclose
 * procedurally placed offers, the artifact buyer or future boss clues. */
/* Stored IDs never depend on the order of visible quest cards or on the
 * current step of a multi-port mission. Do not renumber these values. */
enum { PIN_MOON=1, PIN_MEDICINE=2, PIN_JAREK=3, PIN_INVASION=4, PIN_WILD=5,
       PIN_REACTOR=6, PIN_MONSTER=7, PIN_DRAGONFLY=8, PIN_EXPERIMENT=9, PIN_SURVEY=10 };
static uint8_t objective(const STGame *g,uint8_t id){
    switch(id){
    case PIN_MOON:if(g->campaign.moon_bought)return ST_EVENT_UTOPIA;break;
    case PIN_MEDICINE:if(g->campaign.medicine==1u)return ST_EVENT_JAPORI;break;
    case PIN_JAREK:if(g->campaign_extra.jarek==1u)return ST_EVENT_DEVIDIA;break;
    case PIN_INVASION:
        if((g->campaign_extra.invasion && g->campaign_extra.invasion<ST_INVASION_FAILED) ||
           g->campaign_extra.invasion==ST_INVASION_REWARD)return ST_EVENT_GEMULON;
        break;
    case PIN_WILD:if(g->wild.status==1u)return ST_EVENT_KRAVAT;break;
    case PIN_REACTOR:
        if((g->cargo_quests.reactor && st_reactor_active(g)) ||
           g->cargo_quests.reactor==ST_REACTOR_REWARD)return ST_REACTOR_NIX;
        break;
    case PIN_MONSTER:if(g->monster_status==1u || g->monster_status==2u)return ST_BOSS_ACAMAR;break;
    case PIN_DRAGONFLY:
        if(g->dragonfly_status>=1u && g->dragonfly_status<=6u)
            return st_boss_dragonfly_target(g->dragonfly_status);
        break;
    case PIN_EXPERIMENT:if(g->experiment_status && st_experiment_open(g))return ST_EX_DALED;break;
#ifdef ST_ACHIEVEMENT_REVIEW
    case PIN_SURVEY:return st_ach_live_legacy_target(g,0);
#endif
    }
    return ST_SYSTEMS;
}
uint8_t st_map_pinned_world(const STGame *g) ST_MAP_BANKED {
    return objective(g,g->career_extension[ST_QUEST_PIN_BYTE]);
}
void st_map_pin(STGame *g,uint8_t world,uint8_t prefer_legacy) ST_MAP_BANKED {
    uint8_t id;
    g->career_extension[ST_QUEST_PIN_BYTE]=0u;
    if(world>=ST_SYSTEMS)return;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(prefer_legacy && objective(g,PIN_SURVEY)==world){
        g->career_extension[ST_QUEST_PIN_BYTE]=PIN_SURVEY;return;
    }
#else
    (void)prefer_legacy;
#endif
    for(id=1u;id<=ST_MAP_QUEST_MAX;id++)if(objective(g,id)==world){
        g->career_extension[ST_QUEST_PIN_BYTE]=id;return;
    }
}
uint8_t st_map_quest_targets(const STGame *g,uint8_t worlds[ST_MAP_QUEST_MAX]) ST_MAP_BANKED {
    uint8_t id,n=0u;
    for(id=1u;id<=ST_MAP_QUEST_MAX;id++){
        uint8_t world=objective(g,id);
        if(world>=ST_SYSTEMS)continue;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(id==PIN_SURVEY){
            uint8_t i;
            for(i=0u;i<n;i++)if(worlds[i]==world)return n;
        }
#endif
        worlds[n++]=world;
    }
    return n;
}
