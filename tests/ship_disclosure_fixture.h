/* Native ship-review oracles use the existing production fixture and rules.
 * No runtime patches or alternate save layouts.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_SHIP_DISCLOSURE_FIXTURE_H
#define ST_TEST_SHIP_DISCLOSURE_FIXTURE_H
#include "game.h"
#include "save_codec.h"
#include <stdio.h>
#include <string.h>

static int st_test_ship_disclosure_command(int argc,char **argv){
    STGame g,restored;
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES],selection[2],i;
    const char *kind;
    if(argc!=2 || strncmp(argv[1],"--ship-disclosure-",18u))return -1;
    kind=argv[1]+18u;
    if(!strcmp(kind,"game") || !strcmp(kind,"cap") || !strcmp(kind,"settled")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        if(!strcmp(kind,"game"))return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
        {
            STHighScores scores;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            STAchievementState achievement;
            if(!st_save_load_achievements(&achievement,ram))return 1;
#endif
            if(!st_save_load_scores_slots(&scores,ram))return 1;
            if(!strcmp(kind,"settled")){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
                /* A real ship purchase can earn Shipwright. Its notice waits
                 * until the player returns to Hub, then persists only its
                 * acknowledgement through the ordinary checkpoint writer. */
                if(memcmp(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES)){
                    memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
                    if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
                }
#endif
                return fwrite(ram,1,sizeof(ram),stdout)==sizeof(ram)?0:1;
            }
            /* A legal credit-cap boundary, encoded before the ROM starts. */
            g.credits=ST_MAX_CREDITS;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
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
            return fwrite(ram,1,sizeof(ram),stdout)==sizeof(ram)?0:1;
        }
    }
    if(!strcmp(kind,"quote") || !strcmp(kind,"trade")){
        if(fread(selection,1,sizeof(selection),stdin)!=sizeof(selection))return 1;
    }
    if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
    if(!strcmp(kind,"state")){
        printf("{\"bytes\":%u,\"ship\":%u,\"credits\":%lu,\"hold\":%u,\"rng\":%lu,\"cargo\":[",
            (unsigned)sizeof(g),(unsigned)g.ship_type,(unsigned long)g.credits,
            (unsigned)st_game_hold(&g),(unsigned long)g.galaxy.rng_state);
        for(i=0u;i<ST_GOODS;i++)printf("%s[%u,%lu]",i?",":"",(unsigned)g.cargo[i],(unsigned long)g.cost_basis[i]);
        printf("],\"weapons\":[");
        for(i=0u;i<ST_SLOTS;i++)printf("%s%d",i?",":"",(int)g.weapon[i]);
        printf("],\"shields\":[");
        for(i=0u;i<ST_SLOTS;i++)printf("%s[%d,%u]",i?",":"",(int)g.shield[i],(unsigned)g.shield_strength[i]);
        printf("],\"gadgets\":[");
        for(i=0u;i<ST_SLOTS;i++)printf("%s%d",i?",":"",(int)g.gadget[i]);
        printf("]}\n");return 0;
    }
    if(!strcmp(kind,"quote")){
        int32_t delta;
        uint8_t status=st_game_ship_offer(&g,selection[0],selection[1],&delta);
        printf("{\"status\":%u,\"delta\":%ld,\"after\":%lu,\"available\":%u,\"counts\":[",
            (unsigned)status,(long)delta,(unsigned long)(g.credits-delta),
            (unsigned)st_game_ship_transfer_mask(&g,selection[0]));
        for(i=0u;i<3u;i++)printf("%s[%u,%u]",i?",":"",(unsigned)st_game_ship_transfer_count(&g,g.ship_type,i),
            (unsigned)st_game_ship_transfer_count(&g,selection[0],i));
        printf("]}\n");return 0;
    }
    if(!strcmp(kind,"water")){
        if(st_game_buy(&g,ST_GOOD_WATER,2u)!=ST_TRADE_OK)return 1;
    }else if(!strcmp(kind,"trade")){
        if(st_game_purchase_ship_selected(&g,selection[0],selection[1])!=ST_TRADE_OK)return 1;
    }else return 1;
    return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
}
#endif
