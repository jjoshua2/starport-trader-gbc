/* Existing showroom boundaries, encoded by each production save codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_EQUIPMENT_MANAGE_FIXTURE_H
#define ST_TEST_EQUIPMENT_MANAGE_FIXTURE_H
#include "initial_save_fixture.h"
#include "showroom_fixture.h"

static int st_test_equipment_manage_setup(STGame *g,const char *kind){
    STGame trial;
    if(!st_game_new(g,83837UL,2u))return 0;
    if(!strcmp(kind,"no-capacity")){
        g->credits=100000UL;g->galaxy.systems[g->current].market.tech=7u;
        return !st_shiptypes[g->ship_type].shield_slots &&
            st_game_equipment_buy_status(g,ST_EQUIP_SHIELD,0u)==ST_TRADE_NO_SLOT;
    }
    if(!strcmp(kind,"cargo")){
        /* The existing --equipment-sale-preview Firefly: removing its only
         * cargo-bay gadget would strand three carried units. */
        g->credits=500000UL;g->galaxy.systems[g->current].market.tech=7u;
        if(st_game_purchase_ship(g,2u)!=ST_TRADE_OK)return 0;
        g->credits=1000UL;g->weapon[0]=1;g->shield[0]=0;g->shield_strength[0]=22u;
        g->gadget[0]=ST_GADGET_EXTRA_BAYS;
        g->cargo[ST_GOOD_WATER]=23u;g->cost_basis[ST_GOOD_WATER]=230u;
        return st_game_equipment_buy_status(g,ST_EQUIP_GADGET,2u)==ST_TRADE_NO_SLOT;
    }
    if(strcmp(kind,"full") && strcmp(kind,"funds") && strcmp(kind,"debt") && strcmp(kind,"first-sellable"))return 0;
    if(!st_test_showroom_fixture(g,1u) || g->credits!=366500UL)return 0;
    if(!strcmp(kind,"funds"))g->credits=0u;
    if(!strcmp(kind,"debt"))g->debt=100u;
    if(!strcmp(kind,"first-sellable")){
        g->cargo[ST_GOOD_WATER]=31u;g->cost_basis[ST_GOOD_WATER]=310u;
    }
    if(st_game_equipment_buy_status(g,ST_EQUIP_GADGET,2u)!=ST_TRADE_NO_SLOT)return 0;
    trial=*g;
    if(st_game_sell_equipment(&trial,ST_EQUIP_GADGET,1u)!=ST_TRADE_OK || trial.credits!=g->credits+5625UL)return 0;
    if(!strcmp(kind,"full")){
        if(trial.credits!=372125UL || st_game_buy_equipment(&trial,ST_EQUIP_GADGET,2u)!=ST_TRADE_OK ||
           trial.credits!=357875UL || trial.gadget[0]!=0 || trial.gadget[1]!=5 || trial.gadget[2]!=2)return 0;
    }else if(!strcmp(kind,"funds") && st_game_equipment_buy_status(&trial,ST_EQUIP_GADGET,2u)!=ST_TRADE_NO_FUNDS)return 0;
    else if(!strcmp(kind,"debt") && st_game_equipment_buy_status(&trial,ST_EQUIP_GADGET,2u)!=ST_TRADE_DEBT)return 0;
    return 1;
}

static int st_test_equipment_manage_state(const STGame *g){
    uint8_t cat,i;
    printf("{\"game_bytes\":%u,\"current\":%u,\"world\":\"%s\",\"credits\":%lu,\"debt\":%lu,"
           "\"ship\":%u,\"fuel\":%u,\"capacity\":%u,\"hold\":%u,\"cargo_bays\":%u,\"equipment\":[",
        (unsigned)sizeof(*g),(unsigned)g->current,st_system_names[g->current],
        (unsigned long)g->credits,(unsigned long)g->debt,(unsigned)g->ship_type,
        (unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g),(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    for(cat=0u;cat<3u;cat++){
        const int8_t *slots=cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
        const STShipType *ship=&st_shiptypes[g->ship_type];
        uint8_t cap=cat==ST_EQUIP_WEAPON?ship->weapon_slots:cat==ST_EQUIP_SHIELD?ship->shield_slots:ship->gadget_slots;
        uint8_t count=cat==ST_EQUIP_WEAPON?ST_BUYABLE_WEAPONS:cat==ST_EQUIP_SHIELD?ST_BUYABLE_SHIELDS:ST_GADGET_OFFERS(g);
        printf("%s{\"category\":%u,\"capacity\":%u,\"slots\":[",cat?",":"",(unsigned)cat,(unsigned)cap);
        for(i=0u;i<ST_SLOTS;i++)printf("%s%d",i?",":"",(int)slots[i]);
        printf("],\"buy_status\":[");
        for(i=0u;i<count;i++)printf("%s%u",i?",":"",(unsigned)st_game_equipment_buy_status(g,cat,ST_SHOP_ITEM(cat,i)));
        printf("],\"sales\":[");
        for(i=0u;i<ST_SLOTS;i++){
            uint32_t refund;
            uint8_t status=st_game_equipment_sell_quote(g,cat,i,&refund);
            printf("%s{\"slot\":%u,\"status\":%u,\"refund\":%lu}",i?",":"",(unsigned)i,(unsigned)status,(unsigned long)refund);
        }
        printf("]}");
    }
    printf("],\"shield_strength\":[");
    for(i=0u;i<ST_SLOTS;i++)printf("%s%u",i?",":"",(unsigned)g->shield_strength[i]);
    puts("]}");return 0;
}

static int st_test_equipment_manage_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--equipment-manage-",19u))return -1;
    kind=argv[1]+19u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strcmp(kind,"sell") || !strcmp(kind,"buy")){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state"))return st_test_equipment_manage_state(&g);
        if((!strcmp(kind,"sell")?st_game_sell_equipment(&g,ST_EQUIP_GADGET,1u):
             st_game_buy_equipment(&g,ST_EQUIP_GADGET,2u))!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_equipment_manage_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"EQUIPMENT TEST"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        if(!bank && strcmp(kind,"no-capacity"))st_ach_ship(&achievement,g.ship_type);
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
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
