/* Host regression tests for st_advance_worlds (original 1.2.2 Arrival:
 * ShuffleStatus + ChangeQuantities): status shuffle, countdown expiry
 * restock, stock drift bounds, and the 3+difficulty countdown clamp.
 *
 * The shadow RNG now checks the exact order of stock draws, including
 * the previously unspecified function argument evaluation order. */
#include "galaxy.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGalaxy g, g2, rng;
static uint8_t expected_status[ST_SYSTEMS];

/* Mirror of the file-local allowed() in galaxy.c, from the public tables. */
static uint8_t allowed_good(uint8_t index, uint8_t good){
    const STWorldMarket *w=&g.systems[index].market;
    if(w->tech < st_goods[good].tech_production) return 0;
    if(good==ST_GOOD_CRYSTALS && !st_politics[w->politics].crystals_ok) return 0;
    if(good==ST_GOOD_BLASTERS && !st_politics[w->politics].blasters_ok) return 0;
    return 1;
}

/* Synthetic galaxy: every system tech 7 / Anarchy (crystals+blasters ok),
 * resource 0, size 2, status 0, countdown 0, empty stock. The shadow RNG
 * starts from the same seed so the status shuffle can be replayed exactly
 * (its draws are sequential statements, so their order is defined). */
static void synthetic(STGalaxy *gal, uint32_t seed){
    uint8_t i,j;
    memset(gal,0,sizeof(*gal));
    gal->rng_state=seed;
    for(i=0;i<ST_SYSTEMS;i++){
        gal->systems[i].x=(uint8_t)(i%15u);
        gal->systems[i].y=(uint8_t)(i/15u);
        gal->systems[i].market.tech=7u;
        gal->systems[i].market.politics=0u;
        gal->systems[i].market.resource=0u;
        gal->systems[i].market.size=2u;
        gal->systems[i].market.status=0u;
        gal->systems[i].countdown=0u;
        for(j=0;j<ST_GOODS;j++)gal->systems[i].stock[j]=0u;
    }
}

/* Replay the status-shuffle draws on the shadow RNG and record the exact
 * status every system must end with. All statuses start at 0, so each
 * system draws rand(100) and, on <15, one rand(7). */
static void shadow_status(uint32_t seed){
    uint8_t i;
    memset(&rng,0,sizeof(rng));
    rng.rng_state=seed;
    for(i=0;i<ST_SYSTEMS;i++){
        if(st_random(&rng,100)<15u)
            expected_status[i]=(uint8_t)(1u+st_random(&rng,7));
        else
            expected_status[i]=0u;
    }
}

/* st_initial_stock() tops out at (9+4)*(1+4)=65, x4/3 for a cheap
 * resource, +9 from the two +/-9 rolls: 100 is a safe upper bound. */
#define MAX_RESTOCK 100u

static void test_synthetic(uint8_t difficulty){
    uint8_t j;
    uint8_t restocked=0, drifted1=0, drifted4=0;
    uint32_t seed=0x12345678UL+(uint32_t)difficulty;
    synthetic(&g,seed);
    /* System 0: countdown expires -> full restock. */
    g.systems[0].countdown=1u;
    /* System 1: countdown 2 -> drift from a 20-unit stock. */
    g.systems[1].countdown=2u;
    for(j=0;j<ST_GOODS;j++)g.systems[1].stock[j]=20u;
    /* System 2: huge countdown -> clamped to 3+difficulty, stock untouched. */
    g.systems[2].countdown=200u;
    for(j=0;j<ST_GOODS;j++)g.systems[2].stock[j]=77u;
    /* System 3: countdown 0 -> completely untouched. */
    for(j=0;j<ST_GOODS;j++)g.systems[3].stock[j]=33u;
    /* System 4: tech 0, countdown 2 -> drift; only Water/Furs are allowed. */
    g.systems[4].market.tech=0u;
    g.systems[4].countdown=2u;
    for(j=0;j<ST_GOODS;j++)g.systems[4].stock[j]=50u;
    /* Determinism twin: identical galaxy must advance identically. */
    synthetic(&g2,seed);
    g2.systems[0].countdown=1u;
    g2.systems[1].countdown=2u;
    for(j=0;j<ST_GOODS;j++)g2.systems[1].stock[j]=20u;
    g2.systems[2].countdown=200u;
    for(j=0;j<ST_GOODS;j++)g2.systems[2].stock[j]=77u;
    for(j=0;j<ST_GOODS;j++)g2.systems[3].stock[j]=33u;
    g2.systems[4].market.tech=0u;
    g2.systems[4].countdown=2u;
    for(j=0;j<ST_GOODS;j++)g2.systems[4].stock[j]=50u;

    shadow_status(seed);
    st_advance_worlds(&g,difficulty);
    st_advance_worlds(&g2,difficulty);
    assert(memcmp(&g,&g2,sizeof(g))==0);
    for(j=0;j<ST_SYSTEMS;j++)
        assert(g.systems[j].market.status==expected_status[j]);
    /* Expiry restocks: countdown 0, disallowed goods 0, allowed goods in
     * range, and something actually stocked (else the test is vacuous). */
    assert(g.systems[0].countdown==0u);
    for(j=0;j<ST_GOODS;j++){
        if(!allowed_good(0,j))assert(g.systems[0].stock[j]==0u);
        else{
            assert(g.systems[0].stock[j]<=MAX_RESTOCK);
            if(g.systems[0].stock[j])restocked=1;
        }
    }
    assert(restocked);
    /* Replay the explicit restock and drift draws against the shadow RNG. */
    for(j=0;j<ST_GOODS;j++)if(allowed_good(0,j)){
        uint8_t minus=(uint8_t)st_random(&rng,10u);
        uint8_t plus=(uint8_t)st_random(&rng,10u);
        uint8_t qty=(uint8_t)st_random(&rng,5u);
        assert(g.systems[0].stock[j]==(uint16_t)st_initial_stock(
            j,g.systems[0].market,difficulty,g.systems[0].market.size,qty,plus,minus));
    }
    for(j=0;j<ST_GOODS;j++)if(allowed_good(1,j)){
        int16_t plus=(int16_t)st_random(&rng,5u),minus;
        minus=(int16_t)st_random(&rng,5u);
        assert(g.systems[1].stock[j]==20+plus-minus);
    }
    for(j=0;j<ST_GOODS;j++)if(allowed_good(4,j)){
        int16_t plus=(int16_t)st_random(&rng,5u),minus;
        minus=(int16_t)st_random(&rng,5u);
        assert(g.systems[4].stock[j]==50+plus-minus);
    }
    assert(g.rng_state==rng.rng_state);
    /* Drift: countdown drops by exactly 1, each allowed stock moves at
     * most rand(5)-rand(5) = +/-4, disallowed goods are zeroed. */
    assert(g.systems[1].countdown==1u);
    for(j=0;j<ST_GOODS;j++){
        if(!allowed_good(1,j))assert(g.systems[1].stock[j]==0u);
        else{
            assert(g.systems[1].stock[j]>=16u && g.systems[1].stock[j]<=24u);
            if(g.systems[1].stock[j]!=20u)drifted1=1;
        }
    }
    assert(drifted1);
    assert(g.systems[2].countdown==(uint8_t)(3u+difficulty));
    for(j=0;j<ST_GOODS;j++)assert(g.systems[2].stock[j]==77u);
    assert(g.systems[3].countdown==0u);
    for(j=0;j<ST_GOODS;j++)assert(g.systems[3].stock[j]==33u);
    assert(g.systems[4].countdown==1u);
    for(j=0;j<ST_GOODS;j++){
        if(!allowed_good(4,j))assert(g.systems[4].stock[j]==0u);
        else{
            assert(g.systems[4].stock[j]>=46u && g.systems[4].stock[j]<=54u);
            if(g.systems[4].stock[j]!=50u)drifted4=1;
        }
    }
    assert(drifted4);
    assert(g.systems[4].stock[ST_GOOD_FOOD]==0u);
    assert(g.systems[4].stock[ST_GOOD_ROBOTS]==0u);
    assert(g.systems[4].stock[ST_GOOD_CRYSTALS]==0u);
}

static void test_clamp_all_difficulties(void){
    uint8_t difficulty;
    for(difficulty=0u;difficulty<ST_DIFFICULTIES;difficulty++){
        uint8_t j;
        synthetic(&g,0xBEEF1234UL+(uint32_t)difficulty);
        g.systems[2].countdown=200u;
        for(j=0;j<ST_GOODS;j++)g.systems[2].stock[j]=77u;
        st_advance_worlds(&g,difficulty);
        assert(g.systems[2].countdown==(uint8_t)(3u+difficulty));
        for(j=0;j<ST_GOODS;j++)assert(g.systems[2].stock[j]==77u);
    }
}

static void test_generated_sweep(void){
    uint32_t seed;
    uint8_t i,j;
    unsigned clears=0,appearances=0,checks=0;
    for(seed=1;seed<=24;seed++){
        uint8_t before_status[ST_SYSTEMS];
        uint16_t before_stock[ST_SYSTEMS][ST_GOODS];
        assert(st_generate_galaxy(&g,seed*123457UL,2));
        /* Fresh galaxies have no countdowns: advance must only shuffle
         * status and leave every stock exactly alone. */
        for(i=0;i<ST_SYSTEMS;i++){
            before_status[i]=g.systems[i].market.status;
            assert(g.systems[i].countdown==0u);
            for(j=0;j<ST_GOODS;j++)before_stock[i][j]=g.systems[i].stock[j];
        }
        st_advance_worlds(&g,2u);
        for(i=0;i<ST_SYSTEMS;i++){
            assert(g.systems[i].market.status<8u);
            assert(g.systems[i].countdown==0u);
            for(j=0;j<ST_GOODS;j++)
                assert(g.systems[i].stock[j]==before_stock[i][j]);
            if(before_status[i] && !g.systems[i].market.status)++clears;
            if(!before_status[i] && g.systems[i].market.status)++appearances;
            ++checks;
        }
    }
    /* Both directions of the 15% shuffle must actually occur. */
    assert(clears>0 && appearances>0);
    printf("PASS: advance-worlds restock/drift/clamp + status shuffle (%u clears, %u appearances over %u systems)\n",
           clears,appearances,checks);
}

static void test_zero_state(void){
    uint8_t i;
    synthetic(&g,0u);
    for(i=0u;i<ST_SYSTEMS;i++)g.systems[i].market.status=i%8u;
    g.systems[0].countdown=2u;
    g.systems[ST_SYSTEMS-1u].countdown=1u;
    g2=g;
    g2.rng_state=0x6d2b79f5UL;
    st_advance_worlds(&g,2u);
    st_advance_worlds(&g2,2u);
    assert(g.rng_state && memcmp(&g,&g2,sizeof(g))==0);
}

static void test_local_market_size(void){
    uint8_t i;
    synthetic(&g,0x12345678UL);
    g.systems[40].countdown=1u;
    g.systems[40].market.size=0u;
    g2=g;
    /* Unrelated planets (including every commodity-index planet) do
     * not influence this market's stocks. */
    for(i=0u;i<ST_GOODS;i++)g2.systems[i].market.size=4u;
    st_advance_worlds(&g,2u);st_advance_worlds(&g2,2u);
    assert(!memcmp(g.systems[40].stock,g2.systems[40].stock,sizeof(g.systems[40].stock)));
    assert(g.rng_state==g2.rng_state);
    synthetic(&g,0x12345678UL);
    g.systems[40].countdown=1u;g.systems[40].market.size=0u;
    g2=g;g2.systems[40].market.size=4u;
    st_advance_worlds(&g,2u);st_advance_worlds(&g2,2u);
    assert(g2.systems[40].stock[ST_GOOD_WATER]>g.systems[40].stock[ST_GOOD_WATER]);
    assert(g.rng_state==g2.rng_state);
}
/* Repeated departures can postpone a full restock indefinitely, but a
 * valid voyage refreshes at most one countdown. Exercise the production
 * market simulation, not the complete combat/finance travel loop. */
static void test_stock_overflow_bound(void){
    uint8_t i,j,active,seen=0u;
    unsigned day;
    synthetic(&g,0x12345678UL);
    for(i=0u;i<ST_SYSTEMS;i++){
        STSystem *w=&g.systems[i];
        w->market.tech=2u;w->market.size=4u;w->market.resource=4u;
        for(j=0u;j<ST_GOODS;j++)
            w->stock[j]=(uint16_t)st_initial_stock(j,w->market,4u,4u,4u,0u,9u);
    }
    /* Different departure ports in succession attain the six-world bound. */
    for(i=0u;i<8u;i++){
        g.systems[i].countdown=7u;
        st_advance_worlds(&g,4u);
        active=0u;
        for(j=0u;j<ST_SYSTEMS;j++)if(g.systems[j].countdown)active++;
        assert(active==(i<6u?i+1u:6u));
    }
    for(i=0u;i<7u;i++)st_advance_worlds(&g,4u);
    /* Two legal nearby ports repeatedly visited without buying their
     * goods: no active countdown can expire while we alternate. */
    for(day=0u;day<20000u && !seen;day++){
        g.systems[day%2u].countdown=7u;
        st_advance_worlds(&g,4u);
        active=0u;
        for(i=0u;i<ST_SYSTEMS;i++){
            STSystem *w=&g.systems[i];
            if(w->countdown)active++;
            for(j=0u;j<ST_GOODS;j++){
                if(!w->countdown)assert(w->stock[j]<=95u);
                else if(w->stock[j]>255u)seen=1u;
            }
        }
        assert(active<=6u);
    }
    assert(seen);
    printf("PASS: repeated departure stock exceeds 255 after %u updates; at most six active markets\n",day);
    for(i=0u;i<7u;i++)st_advance_worlds(&g,4u);
    for(i=0u;i<ST_SYSTEMS;i++){
        assert(!g.systems[i].countdown);
        for(j=0u;j<ST_GOODS;j++)assert(g.systems[i].stock[j]<=95u);
    }
}

int main(void){
    test_zero_state();
    test_local_market_size();
    test_synthetic(2u);
    test_clamp_all_difficulties();
    test_generated_sweep();
    test_stock_overflow_bound();
    return 0;
}
