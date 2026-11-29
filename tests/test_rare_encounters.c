/* Original rare encounters: eligibility, exact gear exchanges, skill
 * limits, customs after actual looting, and persistent encounter state. */
#include "rare_encounters.h"
#include "campaign.h"
#include "crew.h"
#include "save_codec.h"
#include "news.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint16_t roll(void *ctx,uint16_t n){return st_random(&((STGame*)ctx)->galaxy,n);}
static uint8_t sum(const STGame *x){return (uint8_t)(x->commander_pilot+x->commander_fighter+x->commander_trader+x->commander_engineer);}
static void fresh(uint8_t d){
    assert(st_game_new(&g,9876543UL,d));
    g.days=11u;g.credits=1000000UL;
    g.ship_type=9u;g.hull=200u;g.fuel=14u;
}
static void encounter(uint8_t kind){
    STEncounterShip player={0};
    STOpponentParams params={0};
    params.difficulty=g.difficulty;params.politics=g.galaxy.systems[g.current].market.politics;
    params.player_worth=10000u;params.police_record=g.police_score;
    player.ship_type=g.ship_type;player.ship_size=st_shiptypes[g.ship_type].size;
    player.hull=g.hull;player.max_hull=st_game_hull_max(&g);
    player.pilot=player.fighter=player.engineer=5u;
    memcpy(player.weapon,g.weapon,sizeof(g.weapon));memcpy(player.shield,g.shield,sizeof(g.shield));
    memcpy(player.shield_strength,g.shield_strength,sizeof(g.shield_strength));
    memset(&g.encounter,0,sizeof(g.encounter));
    assert(st_rare_start(&g,&player,&params,kind,roll) && st_rare_valid(&g));
}
static uint16_t crc(uint16_t c,const uint8_t *data,size_t n){
    while(n--){
        uint8_t i;c^=(uint16_t)*data++<<8;
        for(i=0;i<8u;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0u));
    }
    return c;
}
static void downgrade_slot(uint8_t index,uint8_t version){
    uint8_t *slot=ram+index*ST_SAVE_SLOT_BYTES;
    uint16_t check;
    slot[4]=version;
    check=crc(0xffffu,slot+4u,8u);
    check=crc(check,slot+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    slot[12]=(uint8_t)check;slot[13]=(uint8_t)(check>>8);
    check=crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES+index*ST_SAVE_SCORE_BYTES,ST_SAVE_SCORE_BYTES);
    check=crc(check,ram+ST_SAVE_SERVICES_OFFSET+index*ST_SAVE_SERVICE_BYTES,ST_SAVE_SERVICE_BYTES);
    check=crc(check,ram+ST_SAVE_CAMPAIGN_OFFSET+index*ST_SAVE_CAMPAIGN_BYTES,ST_SAVE_CAMPAIGN_BYTES);
    check=crc(check,ram+ST_SAVE_NEWS_OFFSET+index,1u);
    check=crc(check,ram+ST_SAVE_QUEST_EXTRA_OFFSET+index*ST_SAVE_QUEST_EXTRA_BYTES,ST_SAVE_QUEST_EXTRA_BYTES);
    check=crc(check,ram+ST_SAVE_MERC_OFFSET+index*ST_SAVE_MERC_BYTES,ST_SAVE_MERC_BYTES);
    if(version>=ST_SAVE_WILD_VERSION)check=crc(check,ram+ST_SAVE_WILD_OFFSET+index*ST_SAVE_WILD_BYTES,ST_SAVE_WILD_BYTES);
    if(version>=ST_SAVE_CARGO_QUEST_VERSION)check=crc(check,ram+ST_SAVE_CARGO_QUEST_OFFSET+index*ST_SAVE_CARGO_QUEST_BYTES,ST_SAVE_CARGO_QUEST_BYTES);
    if(version>=ST_SAVE_QUOTE_BITS_VERSION)check=crc(check,ram+ST_SAVE_QUOTE_BITS_OFFSET+index*ST_SAVE_QUOTE_BITS_BYTES,ST_SAVE_QUOTE_BITS_BYTES);
    if(version>=ST_SAVE_LOTTERY_VERSION)check=crc(check,ram+ST_SAVE_LOTTERY_OFFSET+index,1u);
    if(version>=ST_SAVE_BOSS_VERSION)check=crc(check,ram+ST_SAVE_BOSS_OFFSET+index*ST_SAVE_BOSS_BYTES,ST_SAVE_BOSS_BYTES);
    if(version>=ST_SAVE_SCARAB_VERSION)check=crc(check,ram+ST_SAVE_SCARAB_OFFSET+index*ST_SAVE_SCARAB_BYTES,ST_SAVE_SCARAB_BYTES);
    if(version>=ST_SAVE_EXPERIMENT_VERSION)check=crc(check,ram+ST_SAVE_EXPERIMENT_OFFSET+index*ST_SAVE_EXPERIMENT_BYTES,ST_SAVE_EXPERIMENT_BYTES);
    if(version>=ST_SAVE_TONIC_VERSION)check=crc(check,ram+ST_SAVE_RARE_OFFSET+index,1u);
    if(version>=ST_SAVE_RARE_VERSION)check=crc(check,ram+ST_SAVE_RARE_EXTRA_OFFSET+index*ST_SAVE_RARE_EXTRA_BYTES,ST_SAVE_RARE_EXTRA_BYTES);
    slot[14]=(uint8_t)check;slot[15]=(uint8_t)(check>>8);
}


static void downgrade(uint8_t version){downgrade_slot(0u,version);}

static void test_migration(void){
    fresh(2u);memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_EXPERIMENT_VERSION);
    memset(ram+ST_SAVE_RARE_OFFSET,255u,2u+2u*ST_SAVE_RARE_EXTRA_BYTES);
    assert(st_save_load_slots(&loaded,ram) && !loaded.rare_seen && st_rare_valid(&loaded));
}
static void test_visited_save(void){
    uint8_t a,b,c;
    fresh(2u);a=g.current;b=(uint8_t)((a+1u)%ST_SYSTEMS);c=(uint8_t)((a+2u)%ST_SYSTEMS);
    g.rare_seen=ST_RARE_OLD_SEEN;g.rare_news=1u;
    st_game_mark_visited(&g,b);g.galaxy.systems[b].countdown=1u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_game_visited(&loaded,a) && st_game_visited(&loaded,b) && !st_game_visited(&loaded,c));
    st_game_mark_visited(&g,c);st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_game_visited(&loaded,c));
    ram[ST_SAVE_VISITED_OFFSET+ST_SAVE_VISITED_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && !st_game_visited(&loaded,c));
    downgrade(ST_SAVE_RARE_VERSION);
    memset(ram+ST_SAVE_VISITED_OFFSET,255u,2u*ST_SAVE_VISITED_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_game_visited(&loaded,a) && st_game_visited(&loaded,b));
    assert(!st_game_visited(&loaded,c) && loaded.rare_news==1u && loaded.rare_seen==ST_RARE_OLD_SEEN);
}
static void test_v19_migration(void){
    uint8_t kind,index;
    for(index=0u;index<2u;index++)for(kind=ST_ENC_BOTTLE_OLD;kind<=ST_ENC_BOTTLE_GOOD;kind++){
        fresh(3u);encounter(kind);
        /* Reconstruct the serialized v19 enum and one-byte profile. */
        g.encounter.kind=g.encounter.session.opponent.kind=(uint8_t)(8u+kind-ST_ENC_BOTTLE_OLD);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        if(index)st_save_store_slots(ram,&g);
        downgrade_slot(index,ST_SAVE_TONIC_VERSION);
        assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==kind);
        assert(loaded.encounter.session.opponent.kind==kind && loaded.rare_seen==g.rare_seen);
        assert(!loaded.marie_pending && !loaded.rare_news && st_rare_valid(&loaded));
        assert(st_game_encounter_action(&loaded,ST_ENC_ACTION_DRINK)==
            (kind==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD));
        st_save_store_slots(ram,&loaded);
        assert(st_save_load_slots(&g,ram) && g.rare_seen==loaded.rare_seen);
        ram[ST_SAVE_RARE_EXTRA_OFFSET+(1u-index)*ST_SAVE_RARE_EXTRA_BYTES]^=1u;
        assert(st_save_load_slots(&g,ram) && g.encounter.active && g.encounter.kind==kind);
    }
}
static void test_captains(void){
    uint8_t d,kind,actions[4],selected=0u,oldskill;
    for(d=0u;d<5u;d++)for(kind=ST_ENC_AHAB;kind<=ST_ENC_HUIE;kind++){
        fresh(d);
        /* A matching item is required, and a villain cannot meet them. */
        assert(!st_rare_eligible(&g,kind));
        g.shield[0]=1;g.shield_strength[0]=150u;
        g.shield[1]=2;g.shield_strength[1]=300u;
        g.weapon[0]=2;g.weapon[1]=1;
        st_game_set_police_score(&g,-10);
        assert(!st_rare_eligible(&g,kind));st_game_set_police_score(&g,-9);
        assert(st_rare_eligible(&g,kind));st_game_set_police_score(&g,0);
        oldskill=sum(&g);encounter(kind);
        assert(g.encounter.session.opponent.ship.weapon[2]==2 && g.encounter.session.opponent.ship.shield[2]==1);
        assert(st_game_encounter_options(&g,actions,&selected)==3u && actions[1]==ST_ENC_ACTION_MEET);
        assert(!st_rare_eligible(&g,kind));
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_MEET)==ST_ENC_OUTCOME_TRAINED);
        assert(sum(&g)==oldskill+(d<3u?2u:1u));
        if(kind==ST_ENC_AHAB){
            assert(g.shield[0]==2 && g.shield_strength[0]==300u && g.shield[1]==-1 && !g.shield_strength[1]);
            assert(g.commander_pilot==5u+(d<3u?2u:1u));
        }else{
            assert(g.weapon[0]==1 && g.weapon[1]==-1);
            assert((kind==ST_ENC_CONRAD?g.commander_engineer:g.commander_trader)==5u+(d<3u?2u:1u));
        }
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && !st_rare_eligible(&loaded,kind));
    }
    fresh(2u);g.weapon[0]=2;encounter(ST_ENC_HUIE);
    g.encounter.session.opponent.ship.hull=1u;g.encounter.session.opponent.ship.engineer=1u;
    g.encounter.session.player.fighter=100u;
    memset(g.encounter.session.opponent.ship.weapon,-1,sizeof(g.encounter.session.opponent.ship.weapon));
    memset(g.encounter.session.opponent.ship.shield,-1,sizeof(g.encounter.session.opponent.ship.shield));
    memset(g.encounter.session.opponent.ship.shield_strength,0,sizeof(g.encounter.session.opponent.ship.shield_strength));
    for(d=0;d<100u && g.encounter.active;d++)(void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && g.reputation>=300u && g.police_score<=-32 && (g.rare_news&32u));
}
static void test_tonic(void){
    uint8_t d,kind;
    for(d=0u;d<5u;d++)for(kind=ST_ENC_BOTTLE_OLD;kind<=ST_ENC_BOTTLE_GOOD;kind++){
        fresh(d);old=g;encounter(kind);
        assert(g.encounter.session.opponent.ship.ship_type==14u);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==(kind==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD));
        assert(sum(&g)==(kind==ST_ENC_BOTTLE_GOOD?(d<3u?22u:21u):(d<3u?20u:19u)));
        if(kind==ST_ENC_BOTTLE_OLD && d<3u)assert(g.commander_pilot!=old.commander_pilot ||
            g.commander_fighter!=old.commander_fighter || g.commander_trader!=old.commander_trader ||
            g.commander_engineer!=old.commander_engineer);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && sum(&loaded)==sum(&g));
    }
    fresh(2u);g.commander_pilot=g.commander_fighter=g.commander_trader=g.commander_engineer=10u;
    st_crew_refresh(&g);encounter(ST_ENC_BOTTLE_OLD);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==ST_ENC_OUTCOME_TONIC_OLD && sum(&g)==40u);
}
static void test_marie(void){
    uint8_t i;
    fresh(2u);encounter(ST_ENC_MARIE);
    assert(g.encounter.session.opponent.cargo[ST_GOOD_CRYSTALS]==5u);
    for(i=0u;i<5u;i++)assert(st_game_encounter_action(&g,ST_ENC_ACTION_LOOT)==ST_ENC_OUTCOME_SALVAGED);
    assert(g.cargo[ST_GOOD_CRYSTALS]==5u && g.marie_pending);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_LOOT)==ST_ENC_OUTCOME_INVALID);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.marie_pending);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_CUSTOMS && !g.marie_pending);
    old=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID && !memcmp(&g,&old,sizeof(g)));
    g.cargo[ST_GOOD_BLASTERS]=2u;g.cost_basis[ST_GOOD_BLASTERS]=100u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_SEIZED);
    assert(!g.encounter.active && !g.cargo[ST_GOOD_CRYSTALS] && !g.cargo[ST_GOOD_BLASTERS] &&
           !g.cost_basis[ST_GOOD_BLASTERS] && g.police_score==-5);
    g=loaded;assert(st_game_encounter_can_jettison(&g));
    (void)st_game_encounter_jettison(&g,ST_GOOD_CRYSTALS,5u);
    assert(!g.marie_pending && !g.cargo[ST_GOOD_CRYSTALS]);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED && !g.encounter.active);
    assert(!st_rare_eligible(&g,ST_ENC_MARIE));
}
static void test_selection(void){
    uint16_t i,n=0u;uint32_t rng;
    fresh(2u);g.days=10u;rng=g.galaxy.rng_state;
    assert(st_rare_pick(&g)==ST_ENC_NONE && g.galaxy.rng_state==rng);
    g.days=11u;
    for(i=0u;i<10000u;i++)if(st_rare_pick(&g)!=ST_ENC_NONE)++n;
    assert(n>0u && n<100u);
    g.rare_seen=ST_RARE_ALL;
    for(i=0u;i<10000u;i++)assert(st_rare_pick(&g)==ST_ENC_NONE);
}
int main(void){
    test_migration();test_v19_migration();test_visited_save();test_captains();test_tonic();test_marie();test_selection();
    puts("PASS: six rare encounters, one-time offers, equipment exchange, skill tonic limits, Marie loot/customs and SRAM");
    return 0;
}
