#ifdef __SDCC
#pragma bank 7
#endif
/* Two-slot SRAM save encoding and CRC-16/CCITT.
 * The unmodified second slot survives interrupted writes to the first.
 * Space Trader adaptation under GPL-2.0-or-later.
 */
#include "save_codec.h"
#include "career.h"
#include "campaign_rules.h"
#include "crew.h"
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
#define ST_CAMPAIGN_HOME_OFFSET 0u
#define ST_CAMPAIGN_SITES_OFFSET 1u
#define ST_CAMPAIGN_PHASES_OFFSET (ST_CAMPAIGN_SITES_OFFSET+ST_CAMPAIGN_BASE_CONTRACTS)
#define ST_CAMPAIGN_CREW_OFFSET (ST_CAMPAIGN_PHASES_OFFSET+ST_CAMPAIGN_BASE_CONTRACTS)
#define ST_CAMPAIGN_TRACKED_OFFSET (ST_CAMPAIGN_CREW_OFFSET+1u)
#define ST_CAMPAIGN_ARRIVAL_OFFSET (ST_CAMPAIGN_TRACKED_OFFSET+1u)
#define ST_PREF_MARKER 0xA7u
#define ST_PREF_SUPPORTED (ST_PREF_MUTE|ST_PREF_NO_MUSIC|ST_PREF_REDUCED_MOTION)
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
static uint16_t campaign_offset(uint8_t slot_index){
    return (uint16_t)(ST_SAVE_CAMPAIGNS_OFFSET+slot_index*ST_SAVE_CAMPAIGN_BYTES);
}
static uint16_t expansion_offset(uint8_t slot_index){
    return (uint16_t)(ST_SAVE_EXPANSIONS_OFFSET+slot_index*ST_SAVE_EXPANSION_BYTES);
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
    if(version>=ST_SAVE_VERSION){
        src=ram+expansion_offset(index);
        for(i=0;i<ST_SAVE_EXPANSION_BYTES;i++)crc=crc_byte(crc,src[i]);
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
static void load_campaign(STGame *g,const volatile uint8_t *src){
    uint8_t i;
    g->campaign.home=src[ST_CAMPAIGN_HOME_OFFSET];
    for(i=0;i<ST_CAMPAIGN_BASE_CONTRACTS;i++){
        g->campaign.sites[i]=src[ST_CAMPAIGN_SITES_OFFSET+i];
        g->campaign.phases[i]=src[ST_CAMPAIGN_PHASES_OFFSET+i];
    }
    g->services.crew_specialists=src[ST_CAMPAIGN_CREW_OFFSET];
    g->tracked_system=src[ST_CAMPAIGN_TRACKED_OFFSET];
    g->beacon_arrival=src[ST_CAMPAIGN_ARRIVAL_OFFSET];
}
static void store_campaign(volatile uint8_t *dst,const STGame *g){
    uint8_t i;
    dst[ST_CAMPAIGN_HOME_OFFSET]=g->campaign.home;
    for(i=0;i<ST_CAMPAIGN_BASE_CONTRACTS;i++){
        dst[ST_CAMPAIGN_SITES_OFFSET+i]=g->campaign.sites[i];
        dst[ST_CAMPAIGN_PHASES_OFFSET+i]=g->campaign.phases[i];
    }
    dst[ST_CAMPAIGN_CREW_OFFSET]=g->services.crew_specialists;
    dst[ST_CAMPAIGN_TRACKED_OFFSET]=g->tracked_system;
    dst[ST_CAMPAIGN_ARRIVAL_OFFSET]=g->beacon_arrival;
}
static void load_expansion(STCampaign *campaign,const volatile uint8_t *src){
    uint8_t i;
    for(i=ST_CAMPAIGN_BASE_CONTRACTS;i<ST_CAMPAIGN_CONTRACTS;i++){
        campaign->sites[i]=*src++;
        campaign->phases[i]=*src++;
    }
    for(i=0u;i<ST_CAMPAIGN_ROUTE_SITES;i++)campaign->route_sites[i]=*src++;
    for(i=0u;i<ST_CAMPAIGN_CHAINS;i++)campaign->steps[i]=*src++;
    campaign->dispatch_days=*src;
}
static void store_expansion(volatile uint8_t *dst,const STCampaign *campaign){
    uint8_t i;
    for(i=ST_CAMPAIGN_BASE_CONTRACTS;i<ST_CAMPAIGN_CONTRACTS;i++){
        *dst++=campaign->sites[i];
        *dst++=campaign->phases[i];
    }
    for(i=0u;i<ST_CAMPAIGN_ROUTE_SITES;i++)*dst++=campaign->route_sites[i];
    for(i=0u;i<ST_CAMPAIGN_CHAINS;i++)*dst++=campaign->steps[i];
    *dst=campaign->dispatch_days;
}
static uint8_t valid_special_contact(const STGame *g){
    uint8_t kind=g->encounter.kind,contract;
    if(!g->encounter.active || kind<=ST_ENC_TRADER)return 1u;
    contract=kind==ST_ENC_DISTRESS ? ST_CAMPAIGN_COURIER : ST_CAMPAIGN_CORSAIR;
    return g->encounter.session.opponent.kind==kind &&
           g->campaign.phases[contract]==ST_CAMPAIGN_ACTIVE &&
           g->campaign.sites[contract]==g->current;
}
uint8_t st_save_load_slots(STGame *g,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),tanks;
    uint16_t i,version;
    const volatile uint8_t *slot;
    uint8_t *dst=(uint8_t*)g;
    if(index==ST_SAVE_NO_SLOT)return 0;
    slot=ram+index*ST_SAVE_SLOT_BYTES;
    version=read16(slot,4u);
    for(i=0;i<ST_SAVE_CORE_BYTES;i++)
        dst[i]=slot[(uint16_t)(ST_SAVE_HEADER_BYTES+i)];
    memset(dst+ST_SAVE_CORE_BYTES,0,sizeof(*g)-ST_SAVE_CORE_BYTES);
    if(version>=ST_SAVE_SERVICES_VERSION)
        load_services(&g->services,ram+service_offset(index));
    if(g->current>=ST_SYSTEMS)return 0;
    if(version>=ST_SAVE_CAMPAIGN_VERSION){
        load_campaign(g,ram+campaign_offset(index));
        if(version>=ST_SAVE_VERSION)load_expansion(&g->campaign,ram+expansion_offset(index));
        else st_campaign_init_expansion(g);
    }else{
        st_campaign_init(g);
    }
    if(!st_campaign_valid(g) || g->tracked_system>ST_SYSTEMS || g->beacon_arrival>1u ||
       g->difficulty>=ST_DIFFICULTIES ||
       g->ship_type>=ST_BUYABLE_SHIPS ||
       g->trader_skill<1u || g->trader_skill>12u ||
       g->commander_pilot<1u || g->commander_pilot>10u ||
       g->commander_fighter<1u || g->commander_fighter>10u ||
       g->commander_trader<1u || g->commander_trader>10u ||
       g->commander_engineer<1u || g->commander_engineer>10u ||
       (uint16_t)g->commander_pilot+g->commander_fighter+
           g->commander_trader+g->commander_engineer!=20u ||
       !st_crew_valid(g) ||
       g->trader_skill!=st_game_effective_skill(g,ST_SKILL_TRADER) ||
       g->services.escape_pod>1u || g->services.insurance>g->services.escape_pod ||
       (!g->services.insurance && g->services.no_claim) ||
       g->hull>st_shiptypes[g->ship_type].hull_strength ||
       g->game_over>ST_CAREER_CHARTERED ||
       (version==ST_SAVE_LEGACY_VERSION && g->game_over>ST_CAREER_PENDING_DEFEAT) ||
       (version==ST_SAVE_RANKINGS_VERSION && g->game_over>ST_CAREER_DEFEAT) ||
       g->encounter.active>1u || (g->game_over && g->encounter.active) ||
       g->encounter.ticks_left>ST_ROUTE_ROLLS ||
       (g->encounter.active && (g->encounter.kind<ST_ENC_PIRATE ||
                                g->encounter.kind>(version>=ST_SAVE_CAMPAIGN_VERSION ? ST_ENC_CORSAIR : ST_ENC_TRADER) ||
                                g->encounter.session.opponent.ship.ship_type>=ST_SHIPS)) ||
       !valid_special_contact(g) ||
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
    /* Publish the core, rankings, services and campaign with one commit marker. */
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
    store_campaign(ram+campaign_offset(next),g);
    store_expansion(ram+expansion_offset(next),&g->campaign);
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

static uint8_t preferences_valid(const volatile uint8_t *record){
    return record[0]==ST_PREF_MARKER && !(record[2]&~ST_PREF_SUPPORTED) &&
           read16(record,3u)==crc_byte(crc_byte(0xffffu,record[1]),record[2]);
}
static uint8_t newest_preferences(const volatile uint8_t *records){
    uint8_t valid_first=preferences_valid(records);
    const volatile uint8_t *second=records+ST_SAVE_PREFERENCES_BYTES;
    if(preferences_valid(second)){
        uint8_t distance=(uint8_t)(second[1]-records[1]);
        if(!valid_first || (distance && distance<128u))return 1u;
    }
    return valid_first ? 0u : ST_SAVE_NO_SLOT;
}
uint8_t st_save_load_preferences(const volatile uint8_t *ram) ST_SAVE_BANKED {
    const volatile uint8_t *records=ram+ST_SAVE_PREFERENCES_OFFSET;
    uint8_t current=newest_preferences(records);
    return current==ST_SAVE_NO_SLOT ? 0u : records[current*ST_SAVE_PREFERENCES_BYTES+2u];
}
void st_save_store_preferences(volatile uint8_t *ram,uint8_t flags) ST_SAVE_BANKED {
    volatile uint8_t *records=ram+ST_SAVE_PREFERENCES_OFFSET;
    uint8_t current=newest_preferences(records);
    volatile uint8_t *next=records+(current==0u ? ST_SAVE_PREFERENCES_BYTES : 0u);
    uint8_t sequence=0u;
    flags&=ST_PREF_SUPPORTED;
    if(current!=ST_SAVE_NO_SLOT){
        const volatile uint8_t *previous=records+current*ST_SAVE_PREFERENCES_BYTES;
        if(previous[2]==flags)return;
        sequence=(uint8_t)(previous[1]+1u);
    }
    next[0]=0u;
    next[1]=sequence;
    next[2]=flags;
    write16(next,3u,crc_byte(crc_byte(0xffffu,sequence),flags));
    next[0]=ST_PREF_MARKER;
}
