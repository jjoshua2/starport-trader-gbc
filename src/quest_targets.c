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
static uint8_t objective(const STGame *g,uint8_t id){
    switch(id){
    case ST_QUEST_PIN_MOON:if(g->campaign.moon_bought)return ST_EVENT_UTOPIA;break;
    case ST_QUEST_PIN_MEDICINE:if(g->campaign.medicine==1u)return ST_EVENT_JAPORI;break;
    case ST_QUEST_PIN_JAREK:if(g->campaign_extra.jarek==1u)return ST_EVENT_DEVIDIA;break;
    case ST_QUEST_PIN_INVASION:
        if((g->campaign_extra.invasion && g->campaign_extra.invasion<ST_INVASION_FAILED) ||
           g->campaign_extra.invasion==ST_INVASION_REWARD)return ST_EVENT_GEMULON;
        break;
    case ST_QUEST_PIN_WILD:if(g->wild.status==1u)return ST_EVENT_KRAVAT;break;
    case ST_QUEST_PIN_REACTOR:
        if((g->cargo_quests.reactor && st_reactor_active(g)) ||
           g->cargo_quests.reactor==ST_REACTOR_REWARD)return ST_REACTOR_NIX;
        break;
    case ST_QUEST_PIN_MONSTER:if(g->monster_status==1u || g->monster_status==2u)return ST_BOSS_ACAMAR;break;
    case ST_QUEST_PIN_DRAGONFLY:
        if(g->dragonfly_status>=1u && g->dragonfly_status<=6u)
            return st_boss_dragonfly_target(g->dragonfly_status);
        break;
    case ST_QUEST_PIN_EXPERIMENT:if(g->experiment_status && st_experiment_open(g))return ST_EX_DALED;break;
#ifdef ST_ACHIEVEMENT_REVIEW
    case ST_QUEST_PIN_FRONTIER:
        if(g->frontier.charter && !g->frontier.here)
            return g->frontier.stage==F_LEAD?g->frontier.origin:g->frontier.gate;
        break;
    case ST_QUEST_PIN_SURVEY:return st_ach_live_legacy_target(g,0);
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
    if(prefer_legacy && objective(g,ST_QUEST_PIN_SURVEY)==world){
        g->career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_SURVEY;return;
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
        /* Read-only availability query for contextual controls. */
        if(!worlds)return 1u;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(id>=ST_QUEST_PIN_SURVEY){
            uint8_t i;
            for(i=0u;i<n;i++)if(worlds[i]==world)break;
            if(i<n)continue;
        }
#endif
        worlds[n++]=world;
    }
    return n;
}
