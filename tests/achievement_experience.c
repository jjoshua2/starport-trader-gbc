/* Host-only presentation and opt-in legacy gameplay. GPL-2.0-or-later */
#include "achievement_experience.h"
#include "career.h"
#include <stdio.h>
#include <string.h>

static unsigned category(unsigned id){
    if(st_ach_catalog[id].hidden)return 6u;
    if(id<=8u)return 0u;
    if(id<=13u)return 1u;
    if(id<=25u)return 2u;
    if(id<=33u)return 3u;
    if(id<=40u || id==ST_ACH_LEGEND || id==ST_ACH_COMPLETIONIST)return 4u;
    return 5u;
}
void st_ach_page(const STAchievementState *s,uint8_t cat,unsigned page,STAchievementPage *out){
    unsigned i,index=0;
    memset(out,0,sizeof(*out));
    if(cat>=ST_ACH_CATEGORIES)return;
    for(i=0u;i<ST_ACH_COUNT;i++)if(category(i)==cat){
        uint8_t earned=st_ach_has(s->profile,i);
        ++out->total;out->earned+=earned;
        if(index++/ST_ACH_PAGE_ROWS==page){
            unsigned n=out->count++;
            out->ids[n]=(uint8_t)i;
            /* Full 20-character title remains available in detail view. */
            snprintf(out->rows[n],sizeof(out->rows[n]),"%c %.18s",earned?'*':'-',st_ach_title(s->profile,i));
        }
    }
}
unsigned st_ach_progress(const STAchievementState *s,const STGame *g,unsigned id,unsigned *goal){
    unsigned n=0,i;
    *goal=1u;
    if(id>=ST_ACH_COUNT)return 0u;
    /* No numerical hints about unearned hidden goals. */
    if(st_ach_catalog[id].hidden && !st_ach_has(s->profile,id))return 0u;
    switch(id){
    case ST_ACH_COMPLETIONIST:n=st_ach_completion_progress(s,goal);break;
    case ST_ACH_FLEET:
        *goal=ST_BUYABLE_SHIPS;
        for(i=0u;i<ST_BUYABLE_SHIPS;i++)n+=(s->purchased_models>>i)&1u;
        break;
    case ST_ACH_ACE:*goal=25u;n=s->pirate_victories;break;
    case ST_ACH_EXPLORER:case ST_ACH_CARTOGRAPHER:
        *goal=id==ST_ACH_EXPLORER?30u:ST_SYSTEMS;
        if(g)for(i=0u;i<ST_SYSTEMS;i++)n+=st_game_visited(g,(uint8_t)i)!=0u;
        break;
    case ST_ACH_ALL_DIFFICULTIES:
        *goal=ST_DIFFICULTIES;
        for(i=0u;i<ST_DIFFICULTIES;i++)n+=st_ach_has(s->profile,ST_ACH_MOON_BEGINNER+i);
        break;
    case ST_ACH_ALL_MODIFIERS:
        *goal=3u;
        for(i=0u;i<3u;i++)n+=s->scenario_best[i]!=0u;
        break;
    case ST_ACH_MERCHANT:*goal=10000u;n=s->net_port_margin<=0?0u:s->net_port_margin>=10000?10000u:(unsigned)s->net_port_margin;break;
    default:n=st_ach_has(s->profile,id);break;
    }
    if(st_ach_has(s->profile,id))return *goal;
    return n>*goal?*goal:n;
}
static uint8_t port(const STGame *g){
    return g && g->hull && !g->game_over && !g->encounter.active && !g->encounter.arrival_pending;
}
void st_ach_view(STAchView *v,const STAchievementState *s,const STGame *g,uint16_t moon_wins,uint8_t slot){
    unsigned i;
    memset(v,0,sizeof(*v));v->slot=slot;v->moon_wins=moon_wins;
    memcpy(v->earned,s->profile,ST_ACH_MASK_BYTES);memcpy(v->acknowledged,s->acknowledged,ST_ACH_MASK_BYTES);
    for(i=0u;i<ST_BUYABLE_SHIPS;i++)v->ships+=(s->purchased_models>>i)&1u;
    for(i=0u;i<ST_DIFFICULTIES;i++)v->classic_clears+=st_ach_has(s->profile,ST_ACH_MOON_BEGINNER+i);
    for(i=0u;i<3u;i++)v->core_clears+=s->scenario_best[i]!=0u;
    if(!port(g))return;
    v->active=1u;v->difficulty=g->difficulty;v->mode=s->mode;v->budget=s->starting_budget;
    v->destroyed=s->opponent_destroyed || g->kills;v->large_ship=(s->career_models & ~3u)!=0u;
    v->days=g->days;v->pirates=s->pirate_victories;
    v->margin=s->net_port_margin<=0?0u:s->net_port_margin>=10000?10000u:(uint16_t)s->net_port_margin;
    for(i=0u;i<ST_SYSTEMS;i++)v->visited+=st_game_visited(g,(uint8_t)i)!=0u;
}
uint8_t st_ach_notice_safe(const STGame *g){
    return port(g) || (g && (g->game_over==ST_CAREER_CHARTERED || g->game_over==ST_CAREER_DEFEAT || g->game_over==ST_CAREER_RETIRED) && !g->encounter.active && !g->encounter.arrival_pending);
}
uint8_t st_legacy_offer(STAchievementState *s,const STGame *g,const volatile uint8_t *ram){
    STProfileProgress progress;
    STAchievementStory story,best;
    unsigned i,j,pass;
    uint8_t fact=255u,target=ST_SYSTEMS;
    unsigned best_distance=255u;
    if(!port(g) || g->days || s->assignment.phase || !st_save_load_progress_slots(&progress,ram) || !progress.moon_victories)return 0u;
    /* Two passes: recent newly unlocked story facts first, then repeated
     * feats. No references to hidden requirements of unearned achievements. */
    for(pass=0u;pass<2u && fact==255u;pass++)
        for(i=0u;i<progress.legacy_count && fact==255u;i++){
            if(!st_save_load_achievement_story(&story,ram,(uint8_t)i) || !strcmp(story.name,g->commander_name))continue;
            for(j=0u;j<ST_ACH_COUNT;j++)if(st_ach_has(pass?story.facts:story.new_facts,j)){
                fact=(uint8_t)j;best=story;break;
            }
        }
    if(fact==255u)return 0u;
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g->current &&
        !st_is_wormhole_route(&g->galaxy,g->current,(uint8_t)i) &&
        !st_is_wormhole_route(&g->galaxy,(uint8_t)i,g->current)){
        unsigned dist=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]);
        /* Prefer a nearby target with enough fuel for BOTH directions. */
        if(dist && 2u*dist<=g->fuel && dist<best_distance){target=(uint8_t)i;best_distance=dist;}
    }
    if(target>=ST_SYSTEMS)return 0u;
    memcpy(s->assignment.name,best.name,sizeof(best.name));
    s->assignment.fact=fact;s->assignment.ending=best.ending;
    s->assignment.origin=g->current;s->assignment.target=target;
    s->assignment.phase=ST_LEGACY_OFFER;
    return 1u;
}
uint8_t st_legacy_headline(const STAchievementState *s,char out[96]){
    const STLegacyAssignment *q=&s->assignment;
    out[0]=0;
    if(!q->phase || !st_legacy_assignment_valid(q))return 0u;
    snprintf(out,96,"%s %s: %s. Survey office seeks a follow-up report.",
        q->ending==ST_CAREER_DEFEAT?"Remembering":"Honoring",q->name,st_ach_catalog[q->fact].title);
    return 1u;
}
uint8_t st_legacy_read(STAchievementState *s,const STGame *g){
    STLegacyAssignment *q=&s->assignment;
    if(!port(g) || !g->news_paid || q->phase!=ST_LEGACY_OFFER || q->origin!=g->current || q->read)return 0u;
    q->read=1u;st_ach_record(s,ST_ACH_LEGACY_NEWS);return 1u;
}
uint8_t st_legacy_accept(STAchievementState *s,const STGame *g){
    STLegacyAssignment *q=&s->assignment;
    if(!port(g) || q->phase!=ST_LEGACY_OFFER || !q->read || q->origin!=g->current)return 0u;
    q->phase=ST_LEGACY_ACCEPTED;return 1u;
}
uint8_t st_legacy_advance(STAchievementState *s,STGame *g){
    STLegacyAssignment *q=&s->assignment;
    if(!port(g))return 0u;
    if(q->phase==ST_LEGACY_ACCEPTED && g->current==q->target){q->phase=ST_LEGACY_REPORT;return 1u;}
    if(q->phase==ST_LEGACY_REPORT && g->current==q->origin){
        uint32_t reward=ST_LEGACY_REWARD;
        if(reward>ST_MAX_CREDITS-g->credits)reward=ST_MAX_CREDITS-g->credits;
        g->credits+=reward;q->phase=ST_LEGACY_DONE;
        st_ach_record(s,ST_ACH_LEGACY_QUEST);return 1u;
    }
    return 0u;
}
