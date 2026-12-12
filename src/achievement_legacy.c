/* Shared cartridge/host legacy survey rules. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 89
#endif
#include "achievement_legacy.h"
#include "career.h"
#include <string.h>
#ifndef __SDCC
#include <stdio.h>
#endif
static uint8_t port(const STGame *g){
    return g && g->hull && !g->game_over && !g->encounter.active && !g->encounter.arrival_pending;
}
uint8_t st_legacy_offer(STAchievementState *s,const STGame *g,const volatile uint8_t *ram) ST_ACH_BANKED {
    STAchievementStory best;
    unsigned i;
    uint8_t fact=255u,target=ST_SYSTEMS;
    unsigned best_distance=255u;
    if(!port(g) || g->days || s->assignment.phase || !st_career_name_valid(g->commander_name) ||
        !st_save_find_achievement_story(&best,ram,g->commander_name,&fact))return 0u;
    /* The moon itself can unlock wealth badges. Prefer what this
     * particular captain actually did to a generic net-worth milestone. */
    if(st_legacy_paid(s)){
        if(st_ach_has(best.facts,ST_ACH_MERCHANT))fact=ST_ACH_MERCHANT;
        else if(st_ach_has(best.facts,ST_ACH_MEDICINE))fact=ST_ACH_MEDICINE;
        else if(st_ach_has(best.facts,ST_ACH_CARTOGRAPHER))fact=ST_ACH_CARTOGRAPHER;
        else if(st_ach_has(best.facts,ST_ACH_EXPLORER))fact=ST_ACH_EXPLORER;
    }
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g->current &&
        !st_is_wormhole_route(&g->galaxy,g->current,(uint8_t)i) &&
        !st_is_wormhole_route(&g->galaxy,(uint8_t)i,g->current)){
        unsigned dist=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]);
        /* Nearest first preserves short round trips. Refuel at longer stops. */
        if(dist && dist<=g->fuel && dist<best_distance){target=(uint8_t)i;best_distance=dist;}
    }
    if(target>=ST_SYSTEMS)return 0u;
    memcpy(s->assignment.name,best.name,sizeof(best.name));
    s->assignment.fact=fact;s->assignment.ending=best.ending;
    s->assignment.origin=g->current;s->assignment.target=target;
    s->assignment.phase=ST_LEGACY_OFFER;
    return 1u;
}
#ifndef __SDCC
uint8_t st_legacy_headline(const STAchievementState *s,char out[96]){
    const STLegacyAssignment *q=&s->assignment;
    out[0]=0;
    if(!q->phase || !st_legacy_assignment_valid(q))return 0u;
    if(st_legacy_paid(s)){
        const char *news=q->phase==ST_LEGACY_DONE?"Last job finished":
            q->phase==ST_LEGACY_EXPIRED?"Deadline missed":
            st_legacy_delivery(q)?"Deliver the manifest":"Survey the route";
        snprintf(out,96,"%s: %s. %s.",q->name,st_ach_catalog[q->fact].title,news);
        return 1u;
    }
    snprintf(out,96,"%s %s: %s. Survey office seeks a follow-up report.",
        q->ending==ST_CAREER_DEFEAT?"Remembering":"Honoring",q->name,st_ach_catalog[q->fact].title);
    return 1u;
}
#endif
uint8_t st_legacy_read(STAchievementState *s,const STGame *g) ST_ACH_BANKED {
    STLegacyAssignment *q=&s->assignment;
    if(!port(g) || !g->news_paid || q->phase!=ST_LEGACY_OFFER || q->origin!=g->current || q->read)return 0u;
    q->read=1u;st_ach_record(s,ST_ACH_LEGACY_NEWS);return 1u;
}
uint8_t st_legacy_accept(STAchievementState *s,const STGame *g) ST_ACH_BANKED {
    STLegacyAssignment *q=&s->assignment;
    if(!port(g) || q->phase!=ST_LEGACY_OFFER || !q->read || q->origin!=g->current)return 0u;
    if(st_legacy_paid(s) && st_travel_distance(&g->galaxy.systems[q->origin],
        &g->galaxy.systems[q->target])>g->fuel)return 0u;
    q->phase=ST_LEGACY_ACCEPTED;return 1u;
}
/* Only the accepted travel command consumes a jump. Contacts may delay
 * landing across a checkpoint. Resolve against the actual port, never the
 * requested destination. Filing remains a separate player action. */
void st_legacy_progress(STAchievementState *s,STGame *g,uint8_t departure) ST_ACH_BANKED {
    STLegacyAssignment *q=&s->assignment;
    if(q->phase!=ST_LEGACY_ACCEPTED && q->phase!=ST_LEGACY_REPORT)return;
    if(st_legacy_paid(s)){
        if(departure){
            if(q->jumps==ST_LEGACY_JUMPS){q->phase=ST_LEGACY_EXPIRED;return;}
            ++q->jumps;
        }
        if(!port(g))return;
        if(q->jumps==ST_LEGACY_JUMPS && (q->phase!=ST_LEGACY_REPORT || g->current!=q->origin)){
            q->phase=ST_LEGACY_EXPIRED;return;
        }
        /* The courier must hand over the manifest from the dispatch. */
        if(st_legacy_delivery(q))return;
    }
    if(q->phase==ST_LEGACY_ACCEPTED)(void)st_legacy_advance(s,g);
}
uint8_t st_legacy_advance(STAchievementState *s,STGame *g) ST_ACH_BANKED {
    STLegacyAssignment *q=&s->assignment;
    if(!port(g))return 0u;
    if(q->phase==ST_LEGACY_ACCEPTED && g->current==q->target){q->phase=ST_LEGACY_REPORT;return 1u;}
    if(q->phase==ST_LEGACY_REPORT && g->current==q->origin){
        uint32_t reward=st_legacy_paid(s)?ST_LEGACY_REWARD:0u;
        if(reward>ST_MAX_CREDITS-g->credits)reward=ST_MAX_CREDITS-g->credits;
        g->credits+=reward;q->phase=ST_LEGACY_DONE;
        st_ach_record(s,ST_ACH_LEGACY_QUEST);return 1u;
    }
    return 0u;
}
