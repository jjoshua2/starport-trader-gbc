#include "galaxy.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static STGalaxy g, g2;
#ifndef ST_RNG_LEGACY
/* A proof on the actual production transition, rather than an empirical
 * claim based on a single seed. Matrix columns are images of basis bits
 * over GF(2). T^N=I and T^(N/p)-I invertible for every prime divisor p
 * of N=2^32-1 implies every nonzero state has exactly N steps per cycle. */
static uint32_t apply_matrix(const uint32_t m[32],uint32_t x){
    uint32_t r=0;
    unsigned i;
    for(i=0;i<32u;i++)if(x&((uint32_t)1u<<i))r^=m[i];
    return r;
}
static void transition_power(uint32_t n,uint32_t out[32]){
    uint32_t m[32],tmp[32];
    unsigned i;
    for(i=0;i<32u;i++){
        g.rng_state=(uint32_t)1u<<i;
        (void)st_random(&g,256u); /* exactly one byte step */
        m[i]=g.rng_state;
        out[i]=(uint32_t)1u<<i;
    }
    while(n){
        if(n&1u)for(i=0;i<32u;i++)out[i]=apply_matrix(m,out[i]);
        for(i=0;i<32u;i++)tmp[i]=apply_matrix(m,m[i]);
        memcpy(m,tmp,sizeof(m));
        n>>=1;
    }
}
static unsigned matrix_rank(uint32_t m[32]){
    unsigned i,j,rank=0;
    for(i=0;i<32u;i++){
        uint32_t bit=(uint32_t)1u<<i;
        for(j=rank;j<32u;j++)if(m[j]&bit)break;
        if(j==32u)continue;
        {uint32_t t=m[rank];m[rank]=m[j];m[j]=t;}
        for(j=rank+1u;j<32u;j++)if(m[j]&bit)m[j]^=m[rank];
        rank++;
    }
    return rank;
}
static void test_byte_rng(void){
    static const uint32_t primes[]={3u,5u,17u,257u,65537UL};
    static const uint8_t vector[]={0x32,0x74,0x4c,0xec,0x84,0x26,0xa8,0xe7};
    static const uint16_t bounds[]={2,3,5,7,8,10,13,17,100,108,120,148,255,256,257,1000,65535};
    uint32_t m[32],n,k;
    unsigned i,j;
    g.rng_state=0;
    assert(st_random(&g,0)==0 && g.rng_state==0);
    g2.rng_state=0x6d2b79f5UL;
    assert(st_random(&g,256u)==st_random(&g2,256u));
    assert(g.rng_state==g2.rng_state && g.rng_state);
    g.rng_state=0x12345678UL;
    for(i=0;i<sizeof(vector);i++)assert(st_random(&g,256u)==vector[i]);
    assert(g.rng_state==0xa398ec44UL);
    transition_power(UINT32_MAX,m);
    for(i=0;i<32u;i++)assert(m[i]==((uint32_t)1u<<i));
    for(j=0;j<sizeof(primes)/sizeof(primes[0]);j++){
        transition_power(UINT32_MAX/primes[j],m);
        for(i=0;i<32u;i++)m[i]^=(uint32_t)1u<<i;
        assert(matrix_rank(m)==32u);
    }
    g.rng_state=g2.rng_state=0x12345678UL;
    for(n=1;n<=65535UL;n++){
        for(i=0;i<4u;i++){
            uint16_t a=st_random(&g,(uint16_t)n),b=st_random(&g2,(uint16_t)n);
            assert(a<n && a==b && g.rng_state==g2.rng_state && g.rng_state);
        }
    }
    /* Smoke-test range frequencies for common gameplay bounds. Aggregate
     * into at most 16 bins; broad tolerances avoid brittle statistical tests. */
    for(j=0;j<sizeof(bounds)/sizeof(bounds[0]);j++){
        uint32_t hist[16]={0},bins=bounds[j]<16u?bounds[j]:16u;
        for(k=0;k<65536UL;k++){
            uint16_t r=st_random(&g,bounds[j]);
            assert(r<bounds[j]);
            hist[((uint32_t)r*bins)/bounds[j]]++;
        }
        for(i=0;i<bins;i++){
            uint32_t lo=((uint32_t)i*bounds[j]+bins-1u)/bins;
            uint32_t hi=((uint32_t)(i+1u)*bounds[j]+bins-1u)/bins;
            uint32_t expected=(65536UL*(hi-lo))/bounds[j];
            assert(hist[i]>expected*85u/100u && hist[i]<expected*115u/100u);
        }
    }
    /* Broader seed/difficulty sweep, including zero seed, independently
     * of the original detailed 24-world-layout regressions. */
    for(n=0;n<256UL;n++){
        assert(st_generate_galaxy(&g,n*123457UL,(uint8_t)(n%ST_DIFFICULTIES)));
        assert(g.rng_state);
    }
    puts("PASS: byte RNG vectors, maximal nonzero period, all 65535 bounds, frequency smoke tests, 256 galaxies");
}
#endif
/* Independent Palm direct-neighbor rule and reserved world list. */
static uint8_t reserved(uint8_t w){
    switch(w){case 0:case 6:case 17:case 22:case 32:case 41:case 50:case 59:case 67:case 82:case 109:case 118:return 1u;default:return 0u;}
}
static unsigned direct_neighbors(const STGalaxy *g,uint8_t from){
    unsigned count=0u,i;
    for(i=0u;i<ST_SYSTEMS;i++){
        int dx=(int)g->systems[from].x-g->systems[i].x,dy=(int)g->systems[from].y-g->systems[i].y;
        if(i!=from && dx*dx+dy*dy<=ST_GNAT_FUEL_TANK*ST_GNAT_FUEL_TANK)++count;
    }
    return count;
}
/* Independent old selection path: compare both chosen planet and RNG
 * state, not just connectivity. */
static uint8_t start_reference(STGalaxy *g){
    uint8_t i,chosen=ST_SYSTEMS;
    uint16_t possibilities=0u;
    for(i=0u;i<ST_SYSTEMS;i++){
        uint8_t tech=g->systems[i].market.tech;
        if(tech<1u || tech>=6u || reserved(i) || direct_neighbors(g,i)<3u)continue;
        if(st_random(g,++possibilities)==0u)chosen=i;
    }
    if(chosen==ST_SYSTEMS){
        uint8_t candidate=(uint8_t)st_random(g,ST_SYSTEMS);
        for(i=0u;i<ST_SYSTEMS;i++){
            if(!reserved(candidate)){
                if(chosen==ST_SYSTEMS)chosen=candidate;
                if(direct_neighbors(g,candidate)>=3u)return candidate;
            }
            candidate=(uint8_t)((candidate+1u)%ST_SYSTEMS);
        }
    }
    return chosen;
}
/* Exhaustive reference over every squared uint16 distance and possible
 * previous rounded best (including the initial no-candidate sentinel).
 * Incrementally compare distance to the two surrounding squares, as Palm did. */
static void test_quest_distance_filter(void){
    unsigned best;
    for(best=70u;best<=188u;best++){
        uint32_t squared;
        unsigned distance=0u;
        for(squared=0u;squared<=65535UL;squared++){
            uint16_t upper=best==188u?0u:(uint16_t)(best*(best-1u)+1u);
            uint16_t before=upper;
            uint8_t expected;
            while(distance<187u && squared>(uint32_t)distance*distance &&
                  2u*squared>(uint32_t)distance*distance+(uint32_t)(distance+1u)*(distance+1u))++distance;
            expected=(uint8_t)(distance>=70u && distance<best);
            assert(st_quest_distance_improves((uint16_t)squared,&upper)==expected);
            assert(upper==(expected?(uint16_t)(distance*(distance-1u)+1u):before));
        }
    }
    puts("PASS: exhaustive nearest-quest distance and tie parity");
}
/* Compare production hash against the original 32-bit fold for every
 * start offset and diverse byte patterns, not only valid galaxies. */
static uint32_t hash_reference(const STGalaxy *galaxy,uint32_t seed,uint8_t first){
    unsigned i;
    for(i=first;i<ST_SYSTEMS;i++)
        seed=(seed^galaxy->systems[i].x^((uint32_t)galaxy->systems[i].y<<8))*16777619UL;
    return seed;
}
static void test_quest_hash(void){
    uint32_t n,state=0xdeadbeefUL;
    unsigned i,start;
    static const uint32_t seeds[]={0UL,1UL,0xffffffffUL,0x9e3779b9UL,0x85ebca6bUL,
        0xc2b2ae35UL,0x27d4eb2dUL,0x3c6ef372UL,0x7f4a7c15UL};
    for(n=0;n<64u;n++){
        for(i=0;i<ST_SYSTEMS;i++){
            state=state*1664525UL+1013904223UL;
            g.systems[i].x=(uint8_t)(state>>24);
            g.systems[i].y=(uint8_t)(state>>16);
        }
        for(start=0;start<=ST_SYSTEMS;start++){
            for(i=0;i<sizeof(seeds)/sizeof(seeds[0]);i++)
                assert(st_quest_coordinate_hash(&g,seeds[i],(uint8_t)start)==
                    hash_reference(&g,seeds[i],(uint8_t)start));
            assert(st_quest_coordinate_hash(&g,state,(uint8_t)start)==
                   hash_reference(&g,state,(uint8_t)start));
        }
    }
    puts("PASS: 77,440 exact coordinate hash reference comparisons");
}
#if !defined(ST_QUEST_SEED_REFERENCE) && !defined(ST_COORD_HASH_REFERENCE) && !defined(ST_GENERATION_REFERENCE) && !defined(ST_SUB2_REFERENCE) && !defined(ST_RNG_LEGACY)
static void test_quest_init_seeds(void){
    static const uint32_t salts[]={0x9e3779b9UL,0x85ebca6bUL,0xc2b2ae35UL,0x27d4eb2dUL,0xc2b2ae35UL,0x3c6ef372UL,0x7f4a7c15UL};
    static const uint8_t first[]={0u,1u,0u,0u,1u,0u,0u};
    static uint32_t outputs[256][7];
    unsigned n,i,j,k;
    for(n=0;n<256u;n++){
        assert(st_generate_galaxy(&g,(uint32_t)n,2u));
        for(i=0;i<7u;i++){
            uint32_t x=st_quest_init_seed(&g,salts[i],first[i]);
            outputs[n][i]=x;
            for(j=0;j<i;j++)assert(x!=outputs[n][j]);
            for(k=0;k<n;k++)assert(x!=outputs[k][i]);
        }
        /* Moving the live gameplay stream, stock and market state cannot
         * reseed the independent initialization streams on the same map. */
        g2=g;g2.rng_state^=UINT32_MAX;
        g2.systems[0].stock[0]^=123u;
        g2.systems[0].market.status^=1u;
        for(i=0;i<7u;i++)assert(outputs[n][i]==st_quest_init_seed(&g2,salts[i],first[i]));
    }
    puts("PASS: seven domain-separated quest seeds across 256 adjacent galaxy seeds, independent of live RNG and stock");
}
#endif
int main(void) {
    uint32_t seed;
    uint8_t start,i,j,reachable;
    uint32_t checks=0;
    assert(st_test_placement_limits());
    assert(st_test_market_pairs());
    assert(st_test_stock_drift_pairs());
#ifndef ST_RNG_LEGACY
    /* Independent stream has the same bounded transitions as st_random,
     * including zero seed, without modifying the main stream. */
    {
        uint32_t local_seed=0u;
        unsigned bound,n;
        g.rng_state=0u;
        for(bound=1u;bound<=255u;bound++){
            for(n=0u;n<32u;n++){
                uint16_t expected=st_random(&g,(uint16_t)bound);
                assert(st_seed_roll(&local_seed,(uint8_t)bound)==expected);
                assert(local_seed==g.rng_state);
            }
        }
    }
#endif
    test_quest_distance_filter();
    test_quest_hash();
#if !defined(ST_QUEST_SEED_REFERENCE) && !defined(ST_COORD_HASH_REFERENCE) && !defined(ST_GENERATION_REFERENCE) && !defined(ST_SUB2_REFERENCE) && !defined(ST_RNG_LEGACY)
    test_quest_init_seeds();
#endif
#ifndef ST_RNG_LEGACY
    test_byte_rng();
#endif
    assert(strcmp(st_system_names[0],"Acamar")==0);
    assert(strcmp(st_system_names[119],"Zuul")==0);
    assert(strcmp(st_system_names[98],"Tantalos")==0);
    for(seed=1;seed<=24;seed++){
        assert(st_generate_galaxy(&g,seed*123457UL,2));
        assert(st_generate_galaxy(&g2,seed*123457UL,2));
        assert(memcmp(&g,&g2,sizeof(g))==0);
        assert(g.systems[0].market.tech<ST_TECH_LEVELS);
        for(i=0;i<ST_SYSTEMS;i++){
            const STSystem *w=&g.systems[i];
            uint8_t nearby=0,reference_reachable=0;
            assert(w->x<ST_GALAXY_WIDTH && w->y<ST_GALAXY_HEIGHT);
            assert(w->market.tech<ST_TECH_LEVELS);
            assert(w->market.politics<ST_POLITICS);
            assert(w->market.resource<13);
            assert(w->market.size<5);
            assert(w->market.status<8);
            assert(w->market.tech>=st_politics[w->market.politics].min_tech);
            assert(w->market.tech<=st_politics[w->market.politics].max_tech);
            for(j=0;j<ST_GOODS;j++){
                if(w->market.tech<st_goods[j].tech_production)
                    assert(w->stock[j]==0);
                if(j==ST_GOOD_CRYSTALS && !st_politics[w->market.politics].crystals_ok)
                    assert(w->stock[j]==0);
                if(j==ST_GOOD_BLASTERS && !st_politics[w->market.politics].blasters_ok)
                    assert(w->stock[j]==0);
            }
            for(j=0;j<ST_SYSTEMS;j++){
                if(i==j)continue;
                if(st_is_wormhole_route(&g,i,j) || st_within_travel_range(w,&g.systems[j],ST_GNAT_FUEL_TANK))
                    ++reference_reachable;
                if(st_squared_distance(w,&g.systems[j]) < ST_CLOSE_DIST*ST_CLOSE_DIST)
                    ++nearby;
            }
            assert(nearby>0);
            assert(st_reachable_count(&g,i,ST_GNAT_FUEL_TANK)==reference_reachable);
            ++checks;
        }
        for(i=0;i<ST_WORMHOLES;i++){
            uint8_t a=g.wormholes[i],b=g.wormholes[(i+1u)%ST_WORMHOLES];
            uint8_t k;
            assert(a<ST_SYSTEMS && b<ST_SYSTEMS && a!=b);
            assert(st_is_wormhole_route(&g,a,b));
            for(k=i+1;k<ST_WORMHOLES;k++)assert(a!=g.wormholes[k]);
        }
        start=st_find_start(&g);
#ifdef ST_STARTUP_REFERENCE
        assert(start==start_reference(&g2) && g.rng_state==g2.rng_state);
#else
        assert(start==st_find_start(&g2) && g.rng_state==g2.rng_state);
#endif
        assert(start<ST_SYSTEMS && !reserved(start) && direct_neighbors(&g,start)>=3u);
        assert(g.systems[start].market.tech>=1u && g.systems[start].market.tech<6u);
        reachable=st_reachable_count(&g,start,ST_GNAT_FUEL_TANK);
        assert(reachable>=3);
        ++checks;
    }
    assert(st_generate_galaxy(&g,12345UL,2));
    assert(st_random(&g,0)==0);
    assert(st_travel_distance(&g.systems[5],&g.systems[5])==0);
    /* A connected port outside the normal starting tech band is usable. */
    for(i=0;i<ST_SYSTEMS;i++)g.systems[i].market.tech=7u;
    g2=g;
    start=st_find_start(&g);
    assert(start==st_find_start(&g2) && g.rng_state==g2.rng_state);
    assert(start<ST_SYSTEMS && !reserved(start) && direct_neighbors(&g,start)>=3u);
    assert(st_reachable_count(&g2,start_reference(&g2),ST_GNAT_FUEL_TANK)>=3u);
    /* Synthetic isolated systems still give a valid deterministic start. */
    memset(&g,0,sizeof(g));
    for(i=0;i<ST_SYSTEMS;i++){
        g.systems[i].x=(uint8_t)((i%15u)*16u);
        g.systems[i].y=(uint8_t)((i/15u)*16u);
        g.systems[i].market.tech=7u;
    }
    g2=g;
    start=st_find_start(&g);
    assert(start<ST_SYSTEMS && !reserved(start) && direct_neighbors(&g,start)==0u);
    /* Only reserved worlds have normal start tech; fallback must choose
     * a non-reserved world even when no direct neighbor exists. */
    for(i=0u;i<ST_SYSTEMS;i++){
        assert(!!st_fixed_quest_world(i)==reserved(i));
        g.systems[i].market.tech=reserved(i)?3u:7u;
    }
    g2=g;start=st_find_start(&g);
    assert(st_find_start(&g2)==start && g.rng_state==g2.rng_state);
    assert(!st_generate_galaxy(&g,1234UL,ST_DIFFICULTIES));
    printf("PASS: %lu galaxy world/start invariants, 24 seeds, 120 worlds, wormhole ring\n",(unsigned long)checks);
    return 0;
}
