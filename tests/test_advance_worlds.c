/* Host regression tests for st_advance_worlds (original 1.2.2 Arrival:
 * ShuffleStatus + ChangeQuantities): status shuffle, countdown expiry
 * restock, stock drift bounds, and the 3+difficulty countdown clamp.
 *
 * NOTE on exactness: restock/drift values are NOT asserted exactly.
 * init_stock() and the drift both pass st_random() results as function
 * arguments, and C leaves argument evaluation order unspecified, so the
 * exact draw assignment varies by compiler (gcc evaluates the restock
 * arguments right-to-left here). The test therefore pins everything
 * that is order-independent: countdowns, clamps, disallowed goods,
 * drift/restock bounds, status values, and determinism. */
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

/* A commodity index must not select an unrelated world's size. Two
 * otherwise identical markets get the same random draws when restocking. */
static void test_restock_local_size(void){
    uint8_t good;
    synthetic(&g,0x15a4c812UL);
    g2=g;
    g.systems[23].countdown=g2.systems[23].countdown=1u;
    g.systems[23].market.size=0u;
    g2.systems[23].market.size=4u;
    st_advance_worlds(&g,2u);
    st_advance_worlds(&g2,2u);
    assert(g.rng_state==g2.rng_state);
    for(good=0u;good<ST_GOODS;good++)
        assert(g2.systems[23].stock[good]>=g.systems[23].stock[good]);
    assert(g2.systems[23].stock[ST_GOOD_WATER]>g.systems[23].stock[ST_GOOD_WATER]);
    /* Keep the target world fixed, vary unrelated commodity-index worlds. */
    synthetic(&g,0x15a4c812UL);g2=g;
    g.systems[23].countdown=g2.systems[23].countdown=1u;
    for(good=0u;good<ST_GOODS;good++){
        g.systems[good].market.size=0u;g2.systems[good].market.size=4u;
    }
    st_advance_worlds(&g,2u);st_advance_worlds(&g2,2u);
    assert(!memcmp(g.systems[23].stock,g2.systems[23].stock,sizeof(g.systems[23].stock)));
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

int main(void){
    test_synthetic(2u);
    test_restock_local_size();
    test_clamp_all_difficulties();
    test_generated_sweep();
    return 0;
}
