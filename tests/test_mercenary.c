/* Original named roster, skills, wages and migration. */
#include "mercenary.h"
#include "crew.h"
#include "save_codec.h"
#include "recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint16_t crc(uint16_t c,const uint8_t *data,size_t n){
    while(n--){
        uint8_t i;c^=(uint16_t)*data++<<8;
        for(i=0;i<8u;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0u));
    }
    return c;
}
static void downgrade_v10(void){
    uint16_t c;
    ram[4]=ST_SAVE_QUEST_EXTRA_VERSION;
    c=crc(0xffffu,ram+4u,8u);
    c=crc(c,ram+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    ram[12]=(uint8_t)c;ram[13]=(uint8_t)(c>>8);
    c=crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES,ST_SAVE_SCORE_BYTES);
    c=crc(c,ram+ST_SAVE_SERVICES_OFFSET,ST_SAVE_SERVICE_BYTES);
    c=crc(c,ram+ST_SAVE_CAMPAIGN_OFFSET,ST_SAVE_CAMPAIGN_BYTES);
    c=crc(c,ram+ST_SAVE_NEWS_OFFSET,1u);
    c=crc(c,ram+ST_SAVE_QUEST_EXTRA_OFFSET,ST_SAVE_QUEST_EXTRA_BYTES);
    ram[14]=(uint8_t)c;ram[15]=(uint8_t)(c>>8);
}
int main(void){
    uint8_t i,j,k,id=1u,id2=2u,destination,skill,max;
    uint16_t wage;
    uint32_t rng,credits;
    for(i=1;i<=16u;i++){
        assert(st_game_new(&g,(uint32_t)i*123457UL,2u));
        assert(st_mercenary_valid(&g) && !st_mercenary_count(&g));
        rng=g.galaxy.rng_state;old=g;st_mercenary_init(&g);
        assert(g.galaxy.rng_state==rng && !memcmp(&g,&old,sizeof(g)));
        for(j=1u;j<=ST_MERCENARIES;j++){
            assert(g.mercenaries.home[j-1u]<ST_SYSTEMS && g.mercenaries.home[j-1u]!=50u);
            for(k=0;k<4u;k++){
                skill=st_mercenary_skill(&g,j,k);assert(skill>=1u && skill<=10u);
            }
            g.current=g.mercenaries.home[j-1u];assert(st_mercenary_offer(&g)==j);
        }
    }
    assert(st_game_new(&g,44199UL,2u));
    g.current=g.mercenaries.home[id-1u];
    old=g;
    assert(st_mercenary_hire(&g,id)==ST_TRADE_NO_SLOT && !memcmp(&g,&old,sizeof(g)));
    g.credits=1000000UL;g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,7u)==ST_TRADE_OK);
    old=g;
    assert(st_mercenary_hire(&g,id2)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&old,sizeof(g)));
    credits=g.credits;rng=g.galaxy.rng_state;
    assert(st_mercenary_hire(&g,id)==ST_TRADE_OK && g.credits==credits && g.galaxy.rng_state==rng);
    assert(!st_mercenary_offer(&g));
    g.current=g.mercenaries.home[id2-1u];
    assert(st_mercenary_hire(&g,id2)==ST_TRADE_OK && st_crew_count(&g)==2u);
    for(k=0;k<4u;k++){
        max=5u;skill=st_mercenary_skill(&g,id,k);if(skill>max)max=skill;
        skill=st_mercenary_skill(&g,id2,k);if(skill>max)max=skill;
        assert(st_game_effective_skill(&g,k)==max);
    }
    wage=0u;
    for(k=0;k<4u;k++)wage+=(uint16_t)(3u*(st_mercenary_skill(&g,id,k)+st_mercenary_skill(&g,id2,k)));
    assert(st_crew_wages(&g)==wage);
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    st_save_store_slots(ram,&g);assert(st_save_load_slots(&loaded,ram));
    assert(!memcmp(&g.mercenaries,&loaded.mercenaries,sizeof(g.mercenaries)));
    assert(st_mercenary_dismiss(&g,0u)==ST_TRADE_OK && g.mercenaries.aboard[0]==id2 && !g.mercenaries.aboard[1]);
    st_save_store_slots(ram,&g);
    ram[ST_SAVE_MERC_OFFSET+ST_SAVE_MERC_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && st_mercenary_count(&loaded)==2u);
    g=loaded;
    wage=st_crew_wages(&g);
    for(destination=0u;destination<ST_SYSTEMS;destination++)
        if(destination!=g.current && !st_is_wormhole_route(&g.galaxy,g.current,destination) &&
           st_within_travel_range(&g.galaxy.systems[g.current],&g.galaxy.systems[destination],g.fuel))break;
    assert(destination<ST_SYSTEMS);
    g.credits=wage-1u;old=g;
    assert(st_game_travel(&g,destination)==ST_TRAVEL_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    g.credits=wage;
    assert(st_game_travel(&g,destination)==ST_TRADE_OK && g.credits==0u && g.services.fees_paid==wage);
    g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !st_mercenary_count(&g));
    assert(st_game_new(&g,44199UL,2u));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);downgrade_v10();
    memset(ram+ST_SAVE_MERC_OFFSET,0xff,2u*ST_SAVE_MERC_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_mercenary_valid(&loaded));
    assert(!memcmp(&g.mercenaries,&loaded.mercenaries,sizeof(g.mercenaries)));
    puts("PASS: named mercenary locations, original skill and wage rules, hiring, dismissal, recovery and v10 migration");
    return 0;
}
