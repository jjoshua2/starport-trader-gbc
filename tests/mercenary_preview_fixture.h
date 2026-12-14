/* Named-crew previews encoded by the actual ordinary/integrated save codecs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_MERCENARY_PREVIEW_FIXTURE_H
#define ST_TEST_MERCENARY_PREVIEW_FIXTURE_H
#include "initial_save_fixture.h"
#include "mercenary.h"
#include "crew.h"
#include "campaign.h"

static int st_test_mercenary_preview_setup(STGame *g,const char *kind){
    uint8_t hard=(uint8_t)!strcmp(kind,"equipment-hard");
    uint8_t impossible=(uint8_t)!strcmp(kind,"impossible");
    uint8_t strong=(uint8_t)!strcmp(kind,"strong-crew");
    uint8_t caps=(uint8_t)!strcmp(kind,"bonus-cap");
    uint8_t large=(uint8_t)(hard || impossible || strong || caps);
    uint8_t difficulty=hard?3u:impossible?4u:caps?0u:2u;
    uint8_t gadget[3]={ST_GADGET_NAVIGATING,ST_GADGET_CLOAKING,ST_GADGET_AUTO_REPAIR},i;
    if(!large && strcmp(kind,"named") && strcmp(kind,"zero-cash") &&
       strcmp(kind,"blocked") && strcmp(kind,"zeethibal"))return 0;
    /* The named case uses the existing --named-crew seed, home, quote and
     * real Bumblebee purchase unchanged: Alyssa is naturally 7/5/3/10. */
    if(!st_game_new(g,83837UL,difficulty))return 0;
    g->current=g->mercenaries.home[0];g->credits=large?2000000UL:200000UL;
    g->galaxy.systems[g->current].market.tech=7u;st_game_quotes(g);
    if(st_game_purchase_ship(g,large?7u:4u)!=ST_TRADE_OK)return 0;
    if(large){
        /* Hold the legal raw values constant when comparing difficulty and
         * equipment. Strong/cap fixtures exercise the original 10 limit. */
        g->mercenaries.skills[0][0]=0x57u;g->mercenaries.skills[0][1]=0xa3u;
        if(hard)gadget[1]=ST_GADGET_TARGETING;
        if(impossible)gadget[2]=ST_GADGET_TARGETING;
        for(i=0u;i<3u;i++)if(st_game_buy_equipment(g,ST_EQUIP_GADGET,gadget[i])!=ST_TRADE_OK)return 0;
    }
    if(strong){
        g->mercenaries.skills[1][0]=g->mercenaries.skills[1][1]=0xaau;
        g->current=g->mercenaries.home[1];
        if(st_mercenary_hire(g,2u)!=ST_TRADE_OK)return 0;
    }else if(caps){
        g->mercenaries.skills[0][0]=g->mercenaries.skills[0][1]=0xaau;
        g->current=g->campaign_extra.jarek_location;
        if(st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        g->current=ST_EVENT_DEVIDIA;
        if(st_campaign_accept(g)!=ST_TRADE_OK || g->campaign_extra.jarek!=2u)return 0;
        g->services.crew_roles=1u<<ST_SKILL_TRADER;
    }else if(!strcmp(kind,"zeethibal")){
        g->current=g->wild.location;g->galaxy.systems[g->current].market.tech=7u;
        if(st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
        st_game_set_police_score(g,-6);
        if(st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        g->current=ST_EVENT_KRAVAT;
        if(st_campaign_accept(g)!=ST_TRADE_OK || g->wild.status!=2u)return 0;
    }
    if(strcmp(kind,"zeethibal"))g->current=g->mercenaries.home[0];
    if(!strcmp(kind,"blocked"))g->services.crew_roles=1u<<ST_SKILL_PILOT;
    if(!strcmp(kind,"zero-cash")){g->credits=0u;g->debt=200000UL;}
    st_crew_refresh(g);
    return st_crew_valid(g);
}

static int st_test_mercenary_preview_state(const STGame *g){
    uint8_t id=st_mercenary_offer(g),i;
    printf("{\"bytes\":%u,\"offer\":%u,\"status\":%u,\"wage\":%u,\"wages\":%u,"
           "\"berths\":%u,\"capacity\":%u,\"credits\":%lu,\"debt\":%lu,\"rng\":%lu,"
           "\"difficulty\":%u,\"jarek\":%u,\"contracts\":%u,\"aboard\":[%u,%u],\"raw\":[",
        (unsigned)sizeof(*g),(unsigned)id,(unsigned)st_mercenary_hire_status(g,id),
        (unsigned)st_mercenary_wage(g,id),(unsigned)st_crew_wages(g),
        (unsigned)st_crew_occupied_berths(g),(unsigned)st_crew_capacity(g->ship_type),
        (unsigned long)g->credits,(unsigned long)g->debt,(unsigned long)g->galaxy.rng_state,
        (unsigned)g->difficulty,(unsigned)g->campaign_extra.jarek,(unsigned)g->services.crew_roles,
        (unsigned)g->mercenaries.aboard[0],(unsigned)g->mercenaries.aboard[1]);
    for(i=0u;i<4u;i++)printf("%s%u",i?",":"",(unsigned)st_mercenary_skill(g,id,i));
    printf("],\"skills\":[");
    for(i=0u;i<4u;i++)printf("%s%u",i?",":"",(unsigned)st_game_effective_skill(g,i));
    printf("],\"preview\":[");
    for(i=0u;i<4u;i++)printf("%s%u",i?",":"",(unsigned)st_game_skill_after_hire(g,id,i));
    puts("]}");return 0;
}

static int st_test_mercenary_preview_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--mercenary-preview-",20u))return -1;
    kind=argv[1]+20u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strcmp(kind,"hire")){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state"))return st_test_mercenary_preview_state(&g);
        if(st_mercenary_hire(&g,st_mercenary_offer(&g))!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_mercenary_preview_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"CREW PREVIEW"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        if(!bank)st_ach_ship(&achievement,g.ship_type);
        st_ach_observe(&achievement,&g);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
#endif
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&g,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
