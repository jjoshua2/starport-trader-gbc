#include "save_codec.h"
#include "career.h"
#include "campaign.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,restored;
static volatile uint8_t save_ram[ST_SAVE_RAM_BANK_BYTES];
static volatile uint8_t cartridge[ST_SAVE_RAM_BYTES];
/* Independent bitwise CRC reference: supports deliberate sequence edits
 * without relying on the implementation's optimized checksum. */
static void resequence(volatile uint8_t *slot,uint32_t seq){
    uint16_t crc=0xffffu,i;
    uint8_t j;
    for(j=0u;j<4u;j++)slot[8u+j]=(uint8_t)(seq>>(8u*j));
    for(i=4u;i<ST_SAVE_SLOT_BYTES;i++){
        if(i==12u || i==13u)continue;
        crc^=(uint16_t)slot[i]<<8;
        for(j=0u;j<8u;j++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    slot[12]=(uint8_t)crc;slot[13]=(uint8_t)(crc>>8);
}

/* Codec-only boundary fixtures: deliberately exercise every overflow
 * row and all 16-bit values, not just naturally generated small markets. */
static void test_compact_stock(void){
    uint8_t i,j;
    uint16_t offset=ST_SAVE_HEADER_BYTES+ST_SAVE_WORLD_BLOCK_BYTES;
    memset((void *)save_ram,0,sizeof(save_ram));
    assert(st_game_new(&g,123123UL,2u));
    for(i=0u;i<ST_SYSTEMS;i++)for(j=0u;j<ST_GOODS;j++)
        g.galaxy.systems[i].stock[j]=(uint8_t)(i*17u+j*29u);
    for(i=0u;i<ST_SAVE_STOCK_OVERFLOW_ROWS;i++)
        for(j=0u;j<ST_GOODS;j++)
            g.galaxy.systems[i*17u].stock[j]=(uint16_t)(256u+i*512u+j*257u);
    g.galaxy.systems[0].stock[0]=UINT16_MAX;
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,0));
    for(i=0u;i<ST_SAVE_STOCK_OVERFLOW_ROWS;i++){
        assert(save_ram[offset+i*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES]==i*17u);
        for(j=0u;j<ST_GOODS;j++)
            assert(save_ram[offset+i*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES+1u+j]==
                (uint8_t)(g.galaxy.systems[i*17u].stock[j]>>8));
    }
    assert(st_save_load_slots(&restored,save_ram) && !memcmp(&g,&restored,sizeof(g)));
    g.galaxy.systems[0].stock[0]=256u;
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram) && !memcmp(&g,&restored,sizeof(g)));
    /* A bad high byte is covered by the same CRC and restores the prior
     * complete snapshot rather than silently substituting a low byte. */
    save_ram[ST_SAVE_SLOT_BYTES+offset+1u]^=1u;
    assert(st_save_load_slots(&restored,save_ram) && restored.galaxy.systems[0].stock[0]==UINT16_MAX);
    /* An eighth overflowing world is outside the proven gameplay bound.
     * Never publish a truncated save or destroy the newest valid record. */
    g.galaxy.systems[1].stock[0]=256u;
    assert(!st_save_store_slots(save_ram,&g));
    assert(!st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,0));
    assert(st_save_load_slots(&restored,save_ram) && restored.galaxy.systems[0].stock[0]==UINT16_MAX);
    g.galaxy.systems[1].stock[0]=0u;
    assert(st_save_store_slots(save_ram,&g));
    assert(st_save_load_slots(&restored,save_ram) && !memcmp(&g,&restored,sizeof(g)));
    save_ram[ST_SAVE_SLOT_BYTES]=0u;
    /* Even a structurally malformed row with a recalculated CRC must not
     * index beyond the galaxy array. */
    save_ram[offset]=ST_SYSTEMS+1u;
    resequence(save_ram,1u);
    assert(st_save_slot_valid(save_ram,0) && !st_save_load_slots(&restored,save_ram));
    memset((void *)save_ram,0,sizeof(save_ram));
    printf("PASS: compact stock, seven overflow worlds, exact 16-bit round trip, invalid-row rejection, rollback; record %u bytes, saved %u bytes\n",
           (unsigned)ST_SAVE_SLOT_BYTES,(unsigned)ST_SAVE_STOCK_SAVINGS);
}

static void test_semantic_recovery(void){
    STProfileProgress progress;
    STLegacyEntry entry;
    STHighScores scores;
    uint32_t seq;
    uint16_t overflow=ST_SAVE_HEADER_BYTES+ST_SAVE_WORLD_BLOCK_BYTES;
    volatile uint8_t *second=save_ram+ST_SAVE_SLOT_BYTES;
    memset((void *)save_ram,0,sizeof(save_ram));
    assert(st_game_new(&g,123123UL,2u));
    strcpy(g.commander_name,"PIONEER");
    st_scores_clear(&scores);
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_save_store_profile_slots(save_ram,&g,&scores);
    assert(st_game_new(&g,17UL,2u));
    st_save_store_slots(save_ram,&g);
    /* A valid newest active career never falls back to an old victory. */
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_OK && !restored.game_over);
    assert(st_save_slot_valid(save_ram,0) && st_save_slot_valid(second,0));
    /* Wraparound ordering; corrupt the newest payload and its trailer but
     * recompute a matching CRC so the ordinary CRC check accepts it. */
    resequence(save_ram,UINT32_MAX);
    second[ST_SAVE_FIELD_OFFSET(0,current)]=ST_SYSTEMS;
    save_ram[ST_SAVE_PROGRESS_OFFSET(1)]=99u;
    save_ram[ST_SAVE_SCORE_OFFSET(1)]='X';
    resequence(second,0u);
    assert(st_save_slot_valid(second,0) && !st_save_load_slots(&restored,save_ram));
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_RECOVERED);
    assert(restored.game_over==ST_CAREER_CHARTERED && !strcmp(restored.commander_name,"PIONEER"));
    assert(st_save_status_slots(save_ram)==ST_SAVE_RESULT);
    assert(!st_save_slot_valid(second,0) && st_save_slot_valid(save_ram,&seq) && seq==UINT32_MAX);
    assert(st_save_load_scores_slots(&scores,save_ram) && !strcmp(scores.entries[0].name,"PIONEER"));
    assert(st_save_load_progress_slots(&progress,save_ram) && progress.completed==1u &&
           progress.moon_victories==1u && progress.legacy_count==1u);
    assert(st_save_load_legacy_entry(&entry,save_ram,0u) && !strcmp(entry.name,"PIONEER"));
    /* Re-committing the recovered result must not count its ending twice. */
    st_save_store_profile_slots(save_ram,&restored,&scores);
    assert(st_save_slot_valid(second,&seq) && seq==0u);
    assert(st_save_load_progress_slots(&progress,save_ram) && progress.completed==1u && progress.moon_victories==1u);
    /* Decode failure (not just post-decode invariant failure), equal
     * sequences choose zero. A valid terminal record stays terminal. */
    save_ram[overflow]=ST_SYSTEMS+1u;
    resequence(save_ram,0u);
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_RECOVERED);
    assert(restored.game_over==ST_CAREER_CHARTERED && !st_save_slot_valid(save_ram,0));
    /* Replacement preserves permanent history; interrupted next write
     * still leaves the recovered record, rather than the rejected copy. */
    assert(st_game_new(&g,22UL,2u));
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,&seq) && seq==1u);
    save_ram[0]=0u;
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_OK && restored.game_over==ST_CAREER_CHARTERED);
    st_save_store_slots(save_ram,&g);
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_OK && !restored.game_over);
    assert(st_save_load_progress_slots(&progress,save_ram) && progress.completed==1u && progress.moon_victories==1u);
    /* Both CRC-valid candidates rejected: no destructive repair. */
    save_ram[ST_SAVE_FIELD_OFFSET(0,current)]=ST_SYSTEMS;
    save_ram[ST_SAVE_FIELD_OFFSET(1,current)]=ST_SYSTEMS;
    resequence(save_ram,1u);resequence(second,0u);
    assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_FAILED);
    assert(st_save_slot_valid(save_ram,0) && st_save_slot_valid(second,0));
    memset((void *)save_ram,0,sizeof(save_ram));
    puts("PASS: semantic recovery, coherent history, sequence wrap/tie, safe next write, no invalidation without valid backup");
}

/* Even a record with a valid recomputed CRC must not put untrusted
 * indices into market/restock/display tables or the Navigator. Exercise
 * distant world metadata as well as wormhole endpoints. */
static void test_world_index_recovery(void){
    static const uint16_t offsets[]={
        ST_SAVE_HEADER_BYTES+(ST_SYSTEMS-1u)*ST_SAVE_WORLD_BYTES+offsetof(STSystem,market)+offsetof(STWorldMarket,tech),
        ST_SAVE_HEADER_BYTES+(ST_SYSTEMS-1u)*ST_SAVE_WORLD_BYTES+offsetof(STSystem,market)+offsetof(STWorldMarket,politics),
        ST_SAVE_HEADER_BYTES+(ST_SYSTEMS-1u)*ST_SAVE_WORLD_BYTES+offsetof(STSystem,market)+offsetof(STWorldMarket,status),
        ST_SAVE_HEADER_BYTES+(ST_SYSTEMS-1u)*ST_SAVE_WORLD_BYTES+offsetof(STSystem,market)+offsetof(STWorldMarket,resource),
        ST_SAVE_HEADER_BYTES+(ST_SYSTEMS-1u)*ST_SAVE_WORLD_BYTES+offsetof(STSystem,market)+offsetof(STWorldMarket,size),
        ST_SAVE_FIELD_OFFSET(0,galaxy.wormholes)+ST_WORMHOLES-1u
    };
    static const uint8_t invalid[]={ST_TECH_LEVELS,ST_POLITICS,8u,13u,5u,ST_SYSTEMS};
    volatile uint8_t *second=save_ram+ST_SAVE_SLOT_BYTES;
    uint8_t i;
    assert(st_game_new(&g,123123UL,2u));
    for(i=0u;i<sizeof(invalid);i++){
        memset((void *)save_ram,0,sizeof(save_ram));
        st_save_store_slots(save_ram,&g);
        ++g.credits;
        st_save_store_slots(save_ram,&g);
        --g.credits;
        second[offsets[i]]=invalid[i];
        resequence(second,2u);
        assert(st_save_slot_valid(second,0));
        assert(!st_save_load_slots(&restored,save_ram));
        assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_RECOVERED);
        assert(!memcmp(&restored,&g,sizeof(g)));
        assert(st_save_slot_valid(save_ram,0) && !st_save_slot_valid(second,0));
        ++restored.credits;
        st_save_store_slots(save_ram,&restored);
        assert(st_save_slot_valid(save_ram,0) && st_save_slot_valid(second,0));
        assert(st_save_load_slots(&restored,save_ram) && restored.credits==g.credits+1u);
    }
    memset((void *)save_ram,0,sizeof(save_ram));
    puts("PASS: CRC-valid invalid market and wormhole indices recover safely");
}

/* Current-ABI semantic fixtures: a valid CRC is not a license to restore
 * a wrapped cargo total or arbitrary historical spending. */
static void test_cargo_bounds_recovery(void){
    STGame good;
    volatile uint8_t *second=save_ram+ST_SAVE_SLOT_BYTES;
    uint8_t i;
    assert(st_game_new(&good,123123UL,2u));
    assert(st_game_cargo_bays(&good)==15u);
    for(i=0u;i<4u;i++){
        memset((void *)save_ram,0,sizeof(save_ram));
        st_save_store_slots(save_ram,&good);
        g=good;g.credits++;
        if(i==0u){
            g.cargo[0]=UINT16_MAX;g.cargo[1]=1u;
            assert(st_game_hold(&g)==0u); /* old aggregate test missed this */
        }else if(i==1u){
            g.cargo[0]=8u;g.cargo[1]=8u; /* individually fit, jointly do not */
        }else if(i==2u){
            g.cost_basis[0]=1u; /* no units aboard */
        }else{
            g.cargo[0]=1u;g.cost_basis[0]=65536UL; /* beyond uint16 quote */
        }
        st_save_store_slots(save_ram,&g);
        assert(st_save_slot_valid(second,0) && !st_save_load_slots(&restored,save_ram));
        assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_RECOVERED);
        assert(!memcmp(&restored,&good,sizeof(good)) && !st_save_slot_valid(second,0));
        restored.credits++;
        st_save_store_slots(save_ram,&restored);
        assert(st_save_slot_valid(second,0) && st_save_load_slots(&restored,save_ram));
        assert(restored.credits==good.credits+1u && !st_game_hold(&restored));
    }
    /* Structural upper bound, including a free unit of another commodity.
     * Deliberate codec fixture, not an assertion that normal quotes reach it. */
    memset((void *)save_ram,0,sizeof(save_ram));
    g=good;g.cargo[0]=14u;g.cost_basis[0]=14UL*UINT16_MAX;g.cargo[1]=1u;
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram) && !memcmp(&restored,&g,sizeof(g)));
    memset((void *)save_ram,0,sizeof(save_ram));
    puts("PASS: impossible cargo totals and purchase bases rejected; valid boundary/free cargo and recovery");
}

/* A CRC-valid but already-resolved active turn cannot advance through
 * the encounter controller. Roll back the whole career, not only the
 * phase, so the old contact, charges, rewards and RNG remain coherent. */
static void test_encounter_phase_recovery(void){
    static const uint16_t offsets[]={
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.phase),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.difficulty),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.hostile),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.opponent_fleeing),
        ST_SAVE_FIELD_OFFSET(0,encounter.session.provoked),
        ST_SAVE_FIELD_OFFSET(0,encounter.raided)
    };
    static const uint8_t invalid[]={
        ST_ENC_IGNORED,ST_ENC_ESCAPED,ST_ENC_LOST,ST_ENC_BOTH_LOST,
        ST_ENC_OPPONENT_ESCAPED,255u,ST_DIFFICULTIES,2u,2u,2u,2u
    };
    volatile uint8_t *second=save_ram+ST_SAVE_SLOT_BYTES;
    uint32_t seed;
    uint8_t i;
    for(seed=1u;seed<=128u;seed++){
        assert(st_game_new(&g,seed,2u));
        st_game_begin_encounter_route(&g);
        if(g.encounter.active && g.encounter.kind==ST_ENC_PIRATE)break;
    }
    assert(seed<=128u && g.encounter.session.phase==ST_ENC_ACTIVE);
    for(i=0u;i<sizeof(invalid);i++){
        memset((void *)save_ram,0,sizeof(save_ram));
        st_save_store_slots(save_ram,&g);
        ++g.credits;
        st_save_store_slots(save_ram,&g);
        --g.credits;
        /* The unmodified newest active record must be fully loadable. */
        assert(st_save_load_slots(&restored,save_ram) && restored.credits==g.credits+1u);
        second[offsets[i]]=invalid[i];
        resequence(second,2u);
        assert(st_save_slot_valid(second,0) && !st_save_load_slots(&restored,save_ram));
        assert(st_save_recover_slots(&restored,save_ram)==ST_RESTORE_RECOVERED);
        assert(!memcmp(&restored,&g,sizeof(g)) && !st_save_slot_valid(second,0));
        restored.credits++;
        st_save_store_slots(save_ram,&restored);
        assert(st_save_load_slots(&restored,save_ram) && restored.credits==g.credits+1u);
    }
    /* Inactive sessions legitimately retain their last resolved phase. */
    memset((void *)save_ram,0,sizeof(save_ram));
    g.encounter.active=0u;g.encounter.kind=ST_ENC_NONE;
    g.encounter.session.phase=ST_ENC_ESCAPED;
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram) && !memcmp(&restored,&g,sizeof(g)));
    memset((void *)save_ram,0,sizeof(save_ram));
    puts("PASS: CRC-valid invalid live encounter phases and flags recover safely");
}

/* Compare the combined metadata read with the two established readers.
 * Both must select the same record, including ties, sequence wrap and CRC
 * fallback. Passive title reads must never repair or publish records. */
static void check_title_metadata(uint8_t expected,const char *name){
    STHighScores combined,separate;
    static uint8_t before[ST_SAVE_RAM_BANK_BYTES];
    memcpy(before,(const void *)save_ram,sizeof(before));
    memset(&combined,0xa5,sizeof(combined));
    memset(&separate,0x5a,sizeof(separate));
    assert(st_save_load_status_scores_slots(&combined,save_ram)==expected);
    assert(st_save_status_slots(save_ram)==expected);
    assert(st_save_load_scores_slots(&separate,save_ram)==(expected!=ST_SAVE_EMPTY));
    assert(!memcmp(&combined,&separate,sizeof(combined)));
    assert(!strcmp(combined.entries[0].name,name));
    assert(!memcmp(before,(const void *)save_ram,sizeof(before)));
}
static void test_title_metadata(void){
    STHighScores scores;
    volatile uint8_t *second=save_ram+ST_SAVE_SLOT_BYTES;
    memset((void *)save_ram,0,sizeof(save_ram));
    check_title_metadata(ST_SAVE_EMPTY,"");
    assert(st_game_new(&g,123123UL,2u));
    st_scores_clear(&scores);
    strcpy(scores.entries[0].name,"EARLIER");
    scores.entries[0].ending=ST_SCORE_RETIRED;
    scores.entries[0].difficulty=2u;
    scores.entries[0].days=12u;
    scores.entries[0].worth=4200;
    st_save_store_profile_slots(save_ram,&g,&scores);
    check_title_metadata(ST_SAVE_ACTIVE,"EARLIER");
    g.game_over=ST_CAREER_RETIRED;
    strcpy(scores.entries[0].name,"LATER");
    scores.entries[0].worth=9900;
    st_save_store_profile_slots(save_ram,&g,&scores);
    check_title_metadata(ST_SAVE_RESULT,"LATER");
    resequence(save_ram,UINT32_MAX);
    resequence(second,0u);
    check_title_metadata(ST_SAVE_RESULT,"LATER");
    /* CRC-valid semantic failure is still passive until explicit resume. */
    save_ram[ST_SAVE_FIELD_OFFSET(1,current)]=ST_SYSTEMS;
    resequence(second,0u);
    check_title_metadata(ST_SAVE_RESULT,"LATER");
    resequence(save_ram,0u);
    check_title_metadata(ST_SAVE_ACTIVE,"EARLIER");
    save_ram[ST_SAVE_HEADER_BYTES+100u]^=1u;
    check_title_metadata(ST_SAVE_RESULT,"LATER");
    second[ST_SAVE_HEADER_BYTES+100u]^=1u;
    check_title_metadata(ST_SAVE_EMPTY,"");
    memset((void *)save_ram,0,sizeof(save_ram));
    assert(st_game_new(&g,19UL,2u));
    st_save_store_profile_slots(save_ram,&g,&scores);
    save_ram[4]^=1u;
    resequence(save_ram,1u);
    check_title_metadata(ST_SAVE_EMPTY,"");
    memset((void *)save_ram,0,sizeof(save_ram));
    puts("PASS: combined title metadata, CRC/tie/wrap fallback, passive and byte-identical scores");
}
int main(void){
    uint16_t i;
    uint32_t seq0=0,seq1=0;
    assert(2u*ST_SAVE_SLOT_BYTES <= ST_SAVE_RAM_BANK_BYTES);
    test_compact_stock();
    test_semantic_recovery();
    test_world_index_recovery();
    test_cargo_bounds_recovery();
    test_encounter_phase_recovery();
    test_title_metadata();
    assert(st_game_new(&g,123123UL,2));
    assert(st_save_status_slots(save_ram)==ST_SAVE_EMPTY);
    assert(!st_save_load_slots(&restored,save_ram));
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,&seq0));
    assert(seq0==1);
    assert(st_save_status_slots(save_ram)==ST_SAVE_ACTIVE);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.current==g.current);
    assert(restored.credits==1000UL);
    assert(restored.galaxy.systems[98].market.politics==g.galaxy.systems[98].market.politics);
    g.credits=4200UL;
    g.leave_empty=7u;
    g.career_extension[ST_SERVICE_TIP_BYTE]=3u|(4u<<3);
    g.combat_options=ST_COMBAT_HULL_15|ST_COMBAT_NO_SHIELD_STOP;
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,&seq1));
    assert(seq1==2);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==4200UL && restored.leave_empty==7u &&
           restored.career_extension[ST_SERVICE_TIP_BYTE]==(3u|(4u<<3)) &&
           restored.combat_options==(ST_COMBAT_HULL_15|ST_COMBAT_NO_SHIELD_STOP));
    /* Simulate torn second-slot write: first copy must still restore. */
    save_ram[ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+100] ^= 0x80u;
    assert(!st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,0));
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==1000UL && !restored.leave_empty && !restored.career_extension[ST_SERVICE_TIP_BYTE]);
    /* Saving repairs damaged slot while preserving first valid copy. */
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.credits==4200UL);
    /* New ship state must survive a save and restore. */
    g.galaxy.systems[g.current].market.tech=7;
    g.credits=50000UL;
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_OK);
    assert(g.ship_type==2 && g.fuel==17 && g.hull==100);
    assert(st_game_cargo_bays(&g)==20);
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram));
    assert(restored.ship_type==2 && restored.fuel==17);
    assert(st_game_cargo_bays(&restored)==20);
    assert(restored.credits==g.credits);
    /* Corrupt both copies; game must refuse rather than return bogus state. */
    for(i=0;i<2;i++)
        save_ram[(uint16_t)(i*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+1)] ^= 0x7fu;
    assert(!st_save_load_slots(&restored,save_ram));
    assert(st_save_status_slots(save_ram)==ST_SAVE_EMPTY);
    assert(st_game_new(&g,17UL,2u));
    g.fuel=18u; /* Defensive normalization of an overfull tank. */
    st_save_store_slots(save_ram,&g);
    assert(st_save_status_slots(save_ram)==ST_SAVE_ACTIVE);
    assert(st_save_load_slots(&restored,save_ram) && restored.fuel==14u);
    g.game_over=ST_CAREER_DEFEAT;
    g.hull=0u;
    st_save_store_slots(save_ram,&g);
    assert(st_save_status_slots(save_ram)==ST_SAVE_RESULT);
    assert(st_save_load_slots(&restored,save_ram) && restored.game_over==ST_CAREER_DEFEAT);
    /* Even a correctly checksummed unsupported format must be rejected. */
    memset((void *)save_ram,0,sizeof(save_ram));
    st_save_store_slots(save_ram,&g);
    {
        uint16_t version;
        for(version=1u;version<=21u;version++){
            if(version==ST_SAVE_VERSION)continue;
            uint16_t crc=0xffffu,j;
            uint8_t bit;
            save_ram[4]=(uint8_t)version;
            for(j=4u;j<ST_SAVE_SLOT_BYTES;j++){
                if(j==12u || j==13u)continue;
                crc^=(uint16_t)save_ram[j]<<8;
                for(bit=0;bit<8u;bit++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
            }
            save_ram[12]=(uint8_t)crc;save_ram[13]=(uint8_t)(crc>>8);
            assert(!st_save_has_slots(save_ram) && !st_save_load_slots(&restored,save_ram));
        }
    }
    /* Historical magic is rejected even if the rest is a valid new slot. */
    memset((void *)save_ram,0,sizeof(save_ram));
    st_save_store_slots(save_ram,&g);
    save_ram[3]='B';
    assert(st_save_status_slots(save_ram)==ST_SAVE_EMPTY);
    st_save_store_slots(save_ram,&g);
    assert(st_save_load_slots(&restored,save_ram));
    /* Newest-first validation must retain fallback, ties and wraparound. */
    memset((void *)save_ram,0,sizeof(save_ram));
    assert(st_game_new(&g,123123UL,2u));
    st_save_store_slots(save_ram,&g);
    g.credits=4200UL;
    st_save_store_slots(save_ram,&g);
    resequence(save_ram,UINT32_MAX);
    resequence(save_ram+ST_SAVE_SLOT_BYTES,0u);
    assert(st_save_slot_valid(save_ram,&seq0) && seq0==UINT32_MAX);
    assert(st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,&seq1) && seq1==0u);
    assert(st_save_load_slots(&restored,save_ram) && restored.credits==4200UL);
    /* Equal sequences choose record zero, unless its CRC is bad. */
    resequence(save_ram,0u);
    assert(st_save_load_slots(&restored,save_ram) && restored.credits==1000UL);
    save_ram[ST_SAVE_HEADER_BYTES+100u]^=1u;
    assert(st_save_load_slots(&restored,save_ram) && restored.credits==4200UL);
    /* A plausible but damaged sequence cannot displace the valid record. */
    save_ram[8]=5u;
    assert(st_save_load_slots(&restored,save_ram) && restored.credits==4200UL);
    g.credits=5000UL;
    st_save_store_slots(save_ram,&g);
    assert(st_save_slot_valid(save_ram,&seq0) && seq0==1u);
    assert(st_save_slot_valid(save_ram+ST_SAVE_SLOT_BYTES,&seq1) && seq1==0u);
    assert(st_save_load_slots(&restored,save_ram) && restored.credits==5000UL);
    /* Each logical bank has an independent sequence, name, result and CRC. */
    {
        STProfileProgress progress;
        STLegacyEntry entry;
        char name[ST_SCORE_MAX_NAME+1u];
        uint16_t days;
        uint8_t bank;
        /* A previously reserved, nonzero bank must be treated as empty unless
         * it has valid current-version CRC records. */
        memset((void *)(cartridge+3u*ST_SAVE_RAM_BANK_BYTES),0xa5,ST_SAVE_RAM_BANK_BYTES);
        for(bank=0u;bank<ST_SAVE_CAREERS;bank++){
            volatile uint8_t *base=cartridge+(size_t)bank*ST_SAVE_RAM_BANK_BYTES;
            assert(st_save_summary_slots(base,name,&days)==ST_SAVE_EMPTY);
            assert(st_game_new(&g,123123UL+bank,2u));
            g.commander_name[0]=(char)('A'+bank);g.commander_name[1]=0;
            g.credits=1000UL+bank;g.days=(uint16_t)(5u+bank);
            st_save_store_slots(base,&g);
            g.credits+=100UL;
            st_save_store_slots(base,&g);
            assert(st_save_summary_slots(base,name,&days)==ST_SAVE_ACTIVE);
            assert(name[0]=='A'+bank && !name[1] && days==5u+bank);
        }
        cartridge[ST_SAVE_RAM_BANK_BYTES+ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+100u]^=1u;
        for(bank=0u;bank<ST_SAVE_CAREERS;bank++){
            volatile uint8_t *base=cartridge+(size_t)bank*ST_SAVE_RAM_BANK_BYTES;
            assert(st_save_load_slots(&restored,base));
            assert(restored.credits==1000UL+bank+(bank==1u?0UL:100UL));
            assert(restored.commander_name[0]=='A'+bank);
        }
        assert(st_save_load_slots(&g,cartridge));
        g.game_over=ST_CAREER_RETIRED;
        st_save_store_slots(cartridge,&g);
        st_save_store_slots(cartridge,&g);
        assert(st_save_load_progress_slots(&progress,cartridge) && progress.completed==1u);
        assert(st_save_load_progress_slots(&progress,cartridge+ST_SAVE_RAM_BANK_BYTES) && !progress.completed);
        assert(st_save_summary_slots(cartridge,name,&days)==ST_SAVE_RESULT);
        /* A moon win in player 4 belongs only to that player, even after
         * replacing the finished career. Use real ending validation. */
        {
            STHighScores scores;
            volatile uint8_t *base=cartridge+3u*ST_SAVE_RAM_BANK_BYTES;
            assert(st_save_load_slots(&g,base));
            st_scores_clear(&scores);
            g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
            assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
            st_save_store_profile_slots(base,&g,&scores);
            assert(st_game_new(&g,1117UL,2u));
            st_save_store_slots(base,&g);
            assert(st_save_load_progress_slots(&progress,base) && progress.completed==1u &&
                   progress.moon_victories==1u && progress.legacy_count==1u);
            assert(st_save_load_legacy_entry(&entry,base,0u) && !strcmp(entry.name,"D") &&
                   entry.ending==ST_SCORE_MOON);
            assert(st_save_load_scores_slots(&scores,base) && !strcmp(scores.entries[0].name,"D"));
            assert(st_save_load_progress_slots(&progress,cartridge) && progress.completed==1u &&
                   !progress.moon_victories && !progress.legacy_count);
            for(bank=1u;bank<3u;bank++){
                assert(st_save_load_progress_slots(&progress,cartridge+(size_t)bank*ST_SAVE_RAM_BANK_BYTES) &&
                       !progress.completed && !progress.moon_victories && !progress.legacy_count);
                assert(st_save_load_slots(&restored,cartridge+(size_t)bank*ST_SAVE_RAM_BANK_BYTES));
                assert(restored.commander_name[0]=='A'+bank);
                assert(restored.credits==1000UL+bank+(bank==1u?0UL:100UL));
            }
        }
        /* Neither redundant write may touch the unused trailing bytes
         * in the fourth bank (or spill past the end of cartridge SRAM). */
        for(i=2u*ST_SAVE_SLOT_BYTES;i<ST_SAVE_RAM_BANK_BYTES;i++)
            assert(cartridge[3u*ST_SAVE_RAM_BANK_BYTES+i]==0xa5u);
    }
    puts("PASS: save CRC, rollback, overfull fuel repair, independent career banks and active/finished slot status");
    return 0;
}
