#include "galaxy.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static STGalaxy g, g2;
int main(void) {
    uint32_t seed;
    uint8_t start,i,j,reachable;
    uint32_t checks=0;
    assert(st_test_placement_limits());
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
        assert(start<ST_SYSTEMS);
        reachable=st_reachable_count(&g,start,ST_GNAT_FUEL_TANK);
        assert(reachable>=3);
        ++checks;
    }
    assert(st_generate_galaxy(&g,12345UL,2));
    assert(st_random(&g,0)==0);
    assert(st_travel_distance(&g.systems[5],&g.systems[5])==0);
    /* A connected port outside the normal starting tech band is usable. */
    for(i=0;i<ST_SYSTEMS;i++)g.systems[i].market.tech=7u;
    start=st_find_start(&g);
    assert(start<ST_SYSTEMS && st_reachable_count(&g,start,ST_GNAT_FUEL_TANK)>=3u);
    /* Synthetic isolated systems still give a valid deterministic start. */
    memset(&g,0,sizeof(g));
    for(i=0;i<ST_SYSTEMS;i++){
        g.systems[i].x=(uint8_t)((i%15u)*16u);
        g.systems[i].y=(uint8_t)((i/15u)*16u);
        g.systems[i].market.tech=7u;
    }
    g2=g;
    start=st_find_start(&g);
    assert(start<ST_SYSTEMS && st_reachable_count(&g,start,ST_GNAT_FUEL_TANK)==0u);
    assert(st_find_start(&g2)==start);
    assert(!st_generate_galaxy(&g,1234UL,ST_DIFFICULTIES));
    printf("PASS: %lu galaxy world/start invariants, 24 seeds, 120 worlds, wormhole ring\n",(unsigned long)checks);
    return 0;
}
