#ifdef __SDCC
#pragma bank 7
#endif
/* Two-slot SRAM save encoding and CRC-16/CCITT.
 * The unmodified second slot survives interrupted writes to the first.
 * Space Trader adaptation under GPL-2.0-or-later.
 */
#include "save_codec.h"
#include "career.h"
#include "crew.h"
#include "campaign.h"
#include "boss_quests.h"
#include "experiment.h"
#include "rare_encounters.h"
#include "mercenary.h"
#include "cargo_quests.h"
#include <stdint.h>
#include <string.h>

#define ST_SAVE_NO_SLOT 2u
#define ST_SCORE_ENDING_OFFSET (ST_SCORE_MAX_NAME+1u)
#define ST_SCORE_DIFFICULTY_OFFSET (ST_SCORE_ENDING_OFFSET+1u)
#define ST_SCORE_DAYS_OFFSET (ST_SCORE_DIFFICULTY_OFFSET+1u)
#define ST_SCORE_WORTH_OFFSET (ST_SCORE_DAYS_OFFSET+2u)
#define ST_SERVICE_FEES_OFFSET 0u
#define ST_SERVICE_CLAIMS_OFFSET 4u
#define ST_SERVICE_CREW_OFFSET 6u
#define ST_SERVICE_POD_OFFSET 7u
#define ST_SERVICE_INSURANCE_OFFSET 8u
static uint16_t crc_byte(uint16_t crc, uint8_t b){
    /* Fold a byte against the CCITT polynomial without eight bit steps.
     * A cartridge autosave can checksum three full game payloads. */
    uint8_t mix=(uint8_t)((crc>>8)^b);
    mix^=(uint8_t)(mix>>4);
    return (uint16_t)((crc<<8)^((uint16_t)mix<<12)^((uint16_t)mix<<5)^mix);
}
static uint16_t read16(const volatile uint8_t *buf,uint16_t off){
    return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off+1u]<<8));
}
static uint32_t read32(const volatile uint8_t *buf,uint16_t off){
    uint32_t x;
    x=read16(buf,off);
    x|=(uint32_t)read16(buf,(uint16_t)(off+2u))<<16;
    return x;
}
static void write16(volatile uint8_t *buf,uint16_t off,uint16_t v){
    buf[off]=(uint8_t)v;buf[off+1u]=(uint8_t)(v>>8);
}
static void write32(volatile uint8_t *buf,uint16_t off,uint32_t v){
    write16(buf,off,(uint16_t)v);
    write16(buf,(uint16_t)(off+2u),(uint16_t)(v>>16));
}
static uint16_t slot_checksum(const volatile uint8_t *s){
    uint16_t i,crc=0xffffu;
    for(i=4u;i<12u;i++)crc=crc_byte(crc,s[i]);
    for(i=0;i<ST_SAVE_CORE_BYTES;i++)
        crc=crc_byte(crc,s[(uint16_t)(ST_SAVE_HEADER_BYTES+i)]);
    return crc;
}
uint8_t st_save_slot_valid(const volatile uint8_t *s,uint32_t *seq) ST_SAVE_BANKED {
    if(s[0]!='S' || s[1]!='T' || s[2]!='G' || s[3]!='B')return 0;
    if(read16(s,4u)<ST_SAVE_LEGACY_VERSION || read16(s,4u)>ST_SAVE_VERSION ||
       read16(s,6u)!=ST_SAVE_CORE_BYTES)return 0;
    if(slot_checksum(s)!=read16(s,12u))return 0;
    if(seq)*seq=read32(s,8u);
    return 1;
}
static uint16_t score_offset(uint8_t slot_index){
    return (uint16_t)(2u*ST_SAVE_SLOT_BYTES+slot_index*ST_SAVE_SCORE_BYTES);
}
static uint16_t service_offset(uint8_t slot_index){
    return (uint16_t)(ST_SAVE_SERVICES_OFFSET+slot_index*ST_SAVE_SERVICE_BYTES);
}
static uint16_t campaign_offset(uint8_t index){
    return (uint16_t)(ST_SAVE_CAMPAIGN_OFFSET+index*ST_SAVE_CAMPAIGN_BYTES);
}
static uint16_t profile_checksum(const volatile uint8_t *ram,uint8_t index,uint16_t version){
    const volatile uint8_t *src=ram+score_offset(index);
    uint8_t i;
    uint16_t crc=0xffffu;
    for(i=0;i<ST_SAVE_SCORE_BYTES;i++)crc=crc_byte(crc,src[i]);
    if(version>=ST_SAVE_SERVICES_VERSION){
        src=ram+service_offset(index);
        for(i=0;i<ST_SAVE_SERVICE_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_CAMPAIGN_VERSION){
        src=ram+campaign_offset(index);
        for(i=0;i<ST_SAVE_CAMPAIGN_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_NEWS_VERSION)crc=crc_byte(crc,ram[ST_SAVE_NEWS_OFFSET+index]);
    if(version>=ST_SAVE_QUEST_EXTRA_VERSION){
        src=ram+ST_SAVE_QUEST_EXTRA_OFFSET+index*ST_SAVE_QUEST_EXTRA_BYTES;
        for(i=0;i<ST_SAVE_QUEST_EXTRA_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_MERC_VERSION){
        src=ram+ST_SAVE_MERC_OFFSET+index*ST_SAVE_MERC_BYTES;
        for(i=0;i<ST_SAVE_MERC_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_WILD_VERSION){
        src=ram+ST_SAVE_WILD_OFFSET+index*ST_SAVE_WILD_BYTES;
        for(i=0;i<ST_SAVE_WILD_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_CARGO_QUEST_VERSION){
        src=ram+ST_SAVE_CARGO_QUEST_OFFSET+index*ST_SAVE_CARGO_QUEST_BYTES;
        for(i=0u;i<ST_SAVE_CARGO_QUEST_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_QUOTE_BITS_VERSION){
        src=ram+ST_SAVE_QUOTE_BITS_OFFSET+index*ST_SAVE_QUOTE_BITS_BYTES;
        for(i=0u;i<ST_SAVE_QUOTE_BITS_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_LOTTERY_VERSION)crc=crc_byte(crc,ram[ST_SAVE_LOTTERY_OFFSET+index]);
    if(version>=ST_SAVE_BOSS_VERSION){
        src=ram+ST_SAVE_BOSS_OFFSET+index*ST_SAVE_BOSS_BYTES;
        for(i=0u;i<ST_SAVE_BOSS_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_SCARAB_VERSION){
        src=ram+ST_SAVE_SCARAB_OFFSET+index*ST_SAVE_SCARAB_BYTES;
        for(i=0u;i<ST_SAVE_SCARAB_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_EXPERIMENT_VERSION){
        src=ram+ST_SAVE_EXPERIMENT_OFFSET+index*ST_SAVE_EXPERIMENT_BYTES;
        for(i=0u;i<ST_SAVE_EXPERIMENT_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_TONIC_VERSION)crc=crc_byte(crc,ram[ST_SAVE_RARE_OFFSET+index]);
    if(version>=ST_SAVE_RARE_VERSION){
        src=ram+ST_SAVE_RARE_EXTRA_OFFSET+index*ST_SAVE_RARE_EXTRA_BYTES;
        for(i=0u;i<ST_SAVE_RARE_EXTRA_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    if(version>=ST_SAVE_VERSION){
        src=ram+ST_SAVE_VISITED_OFFSET+index*ST_SAVE_VISITED_BYTES;
        for(i=0u;i<ST_SAVE_VISITED_BYTES;i++)crc=crc_byte(crc,src[i]);
    }
    return crc;
}
static uint8_t profile_slot_valid(const volatile uint8_t *ram,uint8_t index,uint32_t *seq){
    const volatile uint8_t *slot=ram+index*ST_SAVE_SLOT_BYTES;
    uint16_t version;
    if(!st_save_slot_valid(slot,seq))return 0;
    version=read16(slot,4u);
    return version==ST_SAVE_LEGACY_VERSION ||
           profile_checksum(ram,index,version)==read16(slot,14u);
}
static uint8_t newest_slot(const volatile uint8_t *ram,uint32_t *seq){
    uint32_t n0=0,n1=0;
    uint8_t valid0=profile_slot_valid(ram,0u,&n0);
    uint8_t valid1=profile_slot_valid(ram,1u,&n1);
    if(!valid0 && !valid1)return ST_SAVE_NO_SLOT;
    if(valid1 && (!valid0 || (int32_t)(n1-n0)>0)){
        if(seq)*seq=n1;
        return 1u;
    }
    if(seq)*seq=n0;
    return 0u;
}
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED {
    return newest_slot(ram,0)!=ST_SAVE_NO_SLOT;
}
uint8_t st_save_status_slots(const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0);
    uint16_t offset;
    if(index==ST_SAVE_NO_SLOT)return ST_SAVE_EMPTY;
    offset=(uint16_t)(index*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+offsetof(STGame,game_over));
    return ram[offset] ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
}
static void load_services(STShipServices *services,const volatile uint8_t *src){
    services->fees_paid=read32(src,ST_SERVICE_FEES_OFFSET);
    services->no_claim=read16(src,ST_SERVICE_CLAIMS_OFFSET);
    services->crew_roles=src[ST_SERVICE_CREW_OFFSET];
    services->escape_pod=src[ST_SERVICE_POD_OFFSET];
    services->insurance=src[ST_SERVICE_INSURANCE_OFFSET];
}
static void store_services(volatile uint8_t *dst,const STShipServices *services){
    write32(dst,ST_SERVICE_FEES_OFFSET,services->fees_paid);
    write16(dst,ST_SERVICE_CLAIMS_OFFSET,services->no_claim);
    dst[ST_SERVICE_CREW_OFFSET]=services->crew_roles;
    dst[ST_SERVICE_POD_OFFSET]=services->escape_pod;
    dst[ST_SERVICE_INSURANCE_OFFSET]=services->insurance;
}
uint8_t st_save_load_slots(STGame *g,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),tanks;
    uint16_t i,version;
    const volatile uint8_t *slot;
    uint8_t *dst=(uint8_t*)g;
    if(index==ST_SAVE_NO_SLOT)return 0;
    slot=ram+index*ST_SAVE_SLOT_BYTES;
    version=read16(slot,4u);
    memset(g,0,sizeof(*g));
    for(i=0;i<ST_SAVE_CORE_BYTES;i++)
        dst[i]=slot[(uint16_t)(ST_SAVE_HEADER_BYTES+i)];
    if(version>=ST_SAVE_SERVICES_VERSION)
        load_services(&g->services,ram+service_offset(index));
    if(version>=ST_SAVE_CAMPAIGN_VERSION){
        const volatile uint8_t *campaign=ram+campaign_offset(index);
        for(i=0;i<ST_SAVE_CAMPAIGN_BYTES;i++)((uint8_t*)&g->campaign)[i]=campaign[i];
    }else st_campaign_init(g);
    if(version>=ST_SAVE_NEWS_VERSION)g->news_paid=ram[ST_SAVE_NEWS_OFFSET+index];
    if(version>=ST_SAVE_QUEST_EXTRA_VERSION){
        const volatile uint8_t *extra=ram+ST_SAVE_QUEST_EXTRA_OFFSET+index*ST_SAVE_QUEST_EXTRA_BYTES;
        for(i=0;i<ST_SAVE_QUEST_EXTRA_BYTES;i++)((uint8_t*)&g->campaign_extra)[i]=extra[i];
    }else if(version>=ST_SAVE_CAMPAIGN_VERSION)st_campaign_expand(g);
    if(version>=ST_SAVE_MERC_VERSION){
        const volatile uint8_t *merc=ram+ST_SAVE_MERC_OFFSET+index*ST_SAVE_MERC_BYTES;
        for(i=0;i<ST_SAVE_MERC_BYTES;i++)((uint8_t*)&g->mercenaries)[i]=merc[i];
    }else st_mercenary_init(g);
    if(version>=ST_SAVE_WILD_VERSION){
        const volatile uint8_t *wild=ram+ST_SAVE_WILD_OFFSET+index*ST_SAVE_WILD_BYTES;
        for(i=0;i<ST_SAVE_WILD_BYTES;i++)((uint8_t*)&g->wild)[i]=wild[i];
    }else st_campaign_wild_init(g);
    if(version>=ST_SAVE_CARGO_QUEST_VERSION){
        const volatile uint8_t *quests=ram+ST_SAVE_CARGO_QUEST_OFFSET+index*ST_SAVE_CARGO_QUEST_BYTES;
        for(i=0u;i<ST_SAVE_CARGO_QUEST_BYTES;i++)((uint8_t*)&g->cargo_quests)[i]=quests[i];
    }else st_cargo_quests_init(g);
    /* Older saves lack the ambiguity bits. Zero chooses the lower
     * compatible clean quote; keep their cached quotes until repricing. */
    if(version>=ST_SAVE_QUOTE_BITS_VERSION)
        g->criminal_quote_bits=read16(ram,ST_SAVE_QUOTE_BITS_OFFSET+index*ST_SAVE_QUOTE_BITS_BYTES);
    /* An imported career is not a new commander. Never create a second prize. */
    g->lottery_location=version>=ST_SAVE_LOTTERY_VERSION ? ram[ST_SAVE_LOTTERY_OFFSET+index] : ST_EVENT_NO_LOCATION;
    if(version>=ST_SAVE_BOSS_VERSION){
        const volatile uint8_t *boss=ram+ST_SAVE_BOSS_OFFSET+index*ST_SAVE_BOSS_BYTES;
        g->monster_offer=boss[0];g->dragonfly_offer=boss[1];
        g->monster_status=boss[2];g->dragonfly_status=boss[3];
        g->monster_hull_bytes[0]=boss[4];g->monster_hull_bytes[1]=boss[5];
    }else st_boss_init(g);
    if(version>=ST_SAVE_SCARAB_VERSION){
        const volatile uint8_t *scarab=ram+ST_SAVE_SCARAB_OFFSET+index*ST_SAVE_SCARAB_BYTES;
        g->scarab_offer=scarab[0];g->scarab_exit=scarab[1];g->scarab_status=scarab[2];
    }else st_scarab_init(g);
    if(version>=ST_SAVE_EXPERIMENT_VERSION){
        const volatile uint8_t *experiment=ram+ST_SAVE_EXPERIMENT_OFFSET+index*ST_SAVE_EXPERIMENT_BYTES;
        g->experiment_offer=experiment[0];g->experiment_status=experiment[1];
        g->rip_probability=experiment[2];g->experiment_news=experiment[3];
    }else st_experiment_init(g);
    if(version>=ST_SAVE_TONIC_VERSION)g->rare_seen=ram[ST_SAVE_RARE_OFFSET+index];
    if(version==ST_SAVE_TONIC_VERSION){
        /* v19 assigned kinds 8 and 9 to bottles. v20 restores the
         * original six-way ordering; translate both saved kind fields. */
        if(g->encounter.kind==8u || g->encounter.kind==9u)
            g->encounter.kind=(uint8_t)(ST_ENC_BOTTLE_OLD+g->encounter.kind-8u);
        if(g->encounter.session.opponent.kind==8u || g->encounter.session.opponent.kind==9u)
            g->encounter.session.opponent.kind=(uint8_t)(ST_ENC_BOTTLE_OLD+g->encounter.session.opponent.kind-8u);
    }
    if(version>=ST_SAVE_RARE_VERSION){
        const volatile uint8_t *rare=ram+ST_SAVE_RARE_EXTRA_OFFSET+index*ST_SAVE_RARE_EXTRA_BYTES;
        g->marie_pending=rare[0];g->rare_news=rare[1];
    }
    if(version>=ST_SAVE_VERSION){
        const volatile uint8_t *v=ram+ST_SAVE_VISITED_OFFSET+index*ST_SAVE_VISITED_BYTES;
        uint8_t i;
        for(i=0u;i<ST_SAVE_VISITED_BYTES;i++)g->visited[i]=v[i];
    }else{
        /* v20 and earlier did not retain full visit history. Recover
         * the current port and recent departures from stock countdowns. */
        uint8_t i;
        st_game_mark_visited(g,g->current);
        for(i=0u;i<ST_SYSTEMS;i++)if(g->galaxy.systems[i].countdown)st_game_mark_visited(g,i);
    }
    if(g->criminal_quote_bits>>ST_GOODS)return 0;
    if(g->current>=ST_SYSTEMS || g->difficulty>=ST_DIFFICULTIES ||
       g->ship_type>=ST_BUYABLE_SHIPS ||
       g->trader_skill<1u || g->trader_skill>12u ||
       g->commander_pilot<1u || g->commander_pilot>10u ||
       g->commander_fighter<1u || g->commander_fighter>10u ||
       g->commander_trader<1u || g->commander_trader>10u ||
       g->commander_engineer<1u || g->commander_engineer>10u ||
       ((version<ST_SAVE_CAMPAIGN_VERSION && (uint16_t)g->commander_pilot+g->commander_fighter+
           g->commander_trader+g->commander_engineer!=20u) ||
        (version>=ST_SAVE_CAMPAIGN_VERSION && (uint16_t)g->commander_pilot+g->commander_fighter+
           g->commander_trader+g->commander_engineer<(int)((g->difficulty>=3u && (g->rare_seen&ST_RARE_OLD_SEEN))?19u:20u))) ||
       !st_boss_valid(g) || !st_scarab_valid(g) || !st_experiment_valid(g) || !st_rare_valid(g) || !st_campaign_valid(g) || !st_campaign_wild_valid(g) || !st_cargo_quests_valid(g) || g->news_paid>1u ||
       !st_crew_valid(g) ||
       g->trader_skill!=st_game_effective_skill(g,ST_SKILL_TRADER) ||
       g->services.escape_pod>1u || g->services.insurance>g->services.escape_pod ||
       (!g->services.insurance && g->services.no_claim) ||
       g->hull>st_game_hull_max(g) ||
       g->game_over>ST_CAREER_CHARTERED ||
       (version==ST_SAVE_LEGACY_VERSION && g->game_over>ST_CAREER_PENDING_DEFEAT) ||
       (version==ST_SAVE_RANKINGS_VERSION && g->game_over>ST_CAREER_DEFEAT) ||
       g->encounter.active>1u || (g->game_over && g->encounter.active) ||
       g->encounter.ticks_left>ST_ROUTE_ROLLS ||
       (g->encounter.active && g->encounter.session.phase>ST_ENC_BOARDING) ||
       (g->encounter.active && g->encounter.session.phase==ST_ENC_BOARDING &&
        g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER) ||
       (g->encounter.active && (g->encounter.kind<ST_ENC_PIRATE ||
                                g->encounter.kind>ST_ENC_CUSTOMS ||
                                (g->encounter.kind==ST_ENC_MANTIS &&
                                 (g->encounter.session.opponent.kind!=ST_ENC_MANTIS ||
                                  g->encounter.session.opponent.ship.ship_type!=ST_SHIP_MANTIS)) ||
                                g->encounter.session.opponent.ship.ship_type>=ST_SHIPS)) ||
       g->credits>ST_MAX_CREDITS || g->debt>ST_MAX_CREDITS ||
       st_game_hold(g)>st_game_cargo_bays(g))return 0;
    {uint8_t i;
     for(i=0;i<ST_SLOTS;i++){
         if(g->weapon[i]<-1 || g->weapon[i]>=(int)ST_WEAPONS ||
            g->shield[i]<-1 || g->shield[i]>=(int)ST_SHIELDS ||
            g->gadget[i]<-1 || g->gadget[i]>=(int)ST_GADGETS)return 0;
     }
    }
    /* Older ROMs could leave over-capacity fuel after a compactor sale. */
    tanks=st_game_fuel_tanks(g);
    if(g->fuel>tanks)g->fuel=tanks;
    return 1;
}
uint8_t st_save_load_scores_slots(STHighScores *scores,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i,j;
    const volatile uint8_t *src;
    memset(scores,0,sizeof(*scores));
    if(index==ST_SAVE_NO_SLOT || read16(ram+index*ST_SAVE_SLOT_BYTES,4u)==ST_SAVE_LEGACY_VERSION)
        return 0;
    src=ram+score_offset(index);
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        STHighScore *entry=&scores->entries[i];
        uint8_t ending=src[ST_SCORE_ENDING_OFFSET],difficulty=src[ST_SCORE_DIFFICULTY_OFFSET];
        if(src[0] && ending<=ST_SCORE_MOON && difficulty<ST_DIFFICULTIES){
            for(j=0;j<ST_SCORE_MAX_NAME;j++)entry->name[j]=(char)src[j];
            entry->ending=ending;
            entry->difficulty=difficulty;
            entry->days=read16(src,ST_SCORE_DAYS_OFFSET);
            entry->worth=(int32_t)read32(src,ST_SCORE_WORTH_OFFSET);
        }
        src+=ST_SAVE_SCORE_ENTRY_BYTES;
    }
    return 1;
}
static void write_scores(volatile uint8_t *dst,const STHighScores *scores){
    uint8_t i,j;
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores->entries[i];
        for(j=0;j<ST_SCORE_MAX_NAME;j++)dst[j]=(uint8_t)entry->name[j];
        dst[ST_SCORE_MAX_NAME]=0;
        dst[ST_SCORE_ENDING_OFFSET]=entry->ending;
        dst[ST_SCORE_DIFFICULTY_OFFSET]=entry->difficulty;
        write16(dst,ST_SCORE_DAYS_OFFSET,entry->days);
        write32(dst,ST_SCORE_WORTH_OFFSET,(uint32_t)entry->worth);
        dst+=ST_SAVE_SCORE_ENTRY_BYTES;
    }
}
void st_save_store_profile_slots(volatile uint8_t *ram,const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED {
    uint32_t last=0;
    uint8_t previous=newest_slot(ram,&last);
    uint8_t next=previous==0u?1u:0u;
    const uint8_t *src=(const uint8_t*)g;
    volatile uint8_t *slot=ram+next*ST_SAVE_SLOT_BYTES;
    volatile uint8_t *trailer=ram+score_offset(next);
    uint16_t i;
    /* Publish the core, rankings and services with one commit marker. */
    for(i=0;i<4u;i++)slot[i]=0;
    for(i=0;i<ST_SAVE_CORE_BYTES;i++)slot[ST_SAVE_HEADER_BYTES+i]=src[i];
    if(scores)write_scores(trailer,scores);
    else if(previous!=ST_SAVE_NO_SLOT && read16(ram+previous*ST_SAVE_SLOT_BYTES,4u)>=ST_SAVE_RANKINGS_VERSION){
        const volatile uint8_t *prev_trailer=ram+score_offset(previous);
        for(i=0;i<ST_SAVE_SCORE_BYTES;i++)trailer[i]=prev_trailer[i];
    }else{
        for(i=0;i<ST_SAVE_SCORE_BYTES;i++)trailer[i]=0;
    }
    store_services(ram+service_offset(next),&g->services);
    for(i=0;i<ST_SAVE_CAMPAIGN_BYTES;i++)
        ram[campaign_offset(next)+i]=((const uint8_t*)&g->campaign)[i];
    ram[ST_SAVE_NEWS_OFFSET+next]=g->news_paid;
    for(i=0;i<ST_SAVE_QUEST_EXTRA_BYTES;i++)
        ram[ST_SAVE_QUEST_EXTRA_OFFSET+next*ST_SAVE_QUEST_EXTRA_BYTES+i]=((const uint8_t*)&g->campaign_extra)[i];
    for(i=0;i<ST_SAVE_MERC_BYTES;i++)
        ram[ST_SAVE_MERC_OFFSET+next*ST_SAVE_MERC_BYTES+i]=((const uint8_t*)&g->mercenaries)[i];
    for(i=0;i<ST_SAVE_WILD_BYTES;i++)
        ram[ST_SAVE_WILD_OFFSET+next*ST_SAVE_WILD_BYTES+i]=((const uint8_t*)&g->wild)[i];
    for(i=0u;i<ST_SAVE_CARGO_QUEST_BYTES;i++)
        ram[ST_SAVE_CARGO_QUEST_OFFSET+next*ST_SAVE_CARGO_QUEST_BYTES+i]=((const uint8_t*)&g->cargo_quests)[i];
    write16(ram,ST_SAVE_QUOTE_BITS_OFFSET+next*ST_SAVE_QUOTE_BITS_BYTES,g->criminal_quote_bits);
    ram[ST_SAVE_LOTTERY_OFFSET+next]=g->lottery_location;
    {volatile uint8_t *boss=ram+ST_SAVE_BOSS_OFFSET+next*ST_SAVE_BOSS_BYTES;
     boss[0]=g->monster_offer;boss[1]=g->dragonfly_offer;
     boss[2]=g->monster_status;boss[3]=g->dragonfly_status;
     boss[4]=g->monster_hull_bytes[0];boss[5]=g->monster_hull_bytes[1];}
    {volatile uint8_t *scarab=ram+ST_SAVE_SCARAB_OFFSET+next*ST_SAVE_SCARAB_BYTES;
     scarab[0]=g->scarab_offer;scarab[1]=g->scarab_exit;scarab[2]=g->scarab_status;}
    {volatile uint8_t *experiment=ram+ST_SAVE_EXPERIMENT_OFFSET+next*ST_SAVE_EXPERIMENT_BYTES;
     experiment[0]=g->experiment_offer;experiment[1]=g->experiment_status;
     experiment[2]=g->rip_probability;experiment[3]=g->experiment_news;}
    /* Never overwrite the other slot's v19 occurrence byte during migration. */
    ram[ST_SAVE_RARE_OFFSET+next]=g->rare_seen;
    {volatile uint8_t *rare=ram+ST_SAVE_RARE_EXTRA_OFFSET+next*ST_SAVE_RARE_EXTRA_BYTES;
     rare[0]=g->marie_pending;rare[1]=g->rare_news;}
    {volatile uint8_t *v=ram+ST_SAVE_VISITED_OFFSET+next*ST_SAVE_VISITED_BYTES;
     uint8_t i;for(i=0u;i<ST_SAVE_VISITED_BYTES;i++)v[i]=g->visited[i];}
    write16(slot,4u,ST_SAVE_VERSION);
    write16(slot,6u,(uint16_t)ST_SAVE_CORE_BYTES);
    write32(slot,8u,last+1u);
    write16(slot,12u,slot_checksum(slot));
    write16(slot,14u,profile_checksum(ram,next,ST_SAVE_VERSION));
    slot[0]='S';slot[1]='T';slot[2]='G';slot[3]='B';
}
void st_save_store_slots(volatile uint8_t *ram,const STGame *g) ST_SAVE_BANKED {
    st_save_store_profile_slots(ram,g,0);
}
