/* Independent directed travel-graph and timed quest feasibility audit.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Geometry only: do not assume that a route is affordable, or that the
 * player survives its encounters. A missed deadline is not an invariant
 * violation: the Palm placement algorithm did not optimize hop counts.
 */
#include "game.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "experiment.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UNREACHABLE UINT8_MAX
#define TIMED 3u
static STGame g;
static uint8_t edge[ST_SYSTEMS][ST_SYSTEMS],distance[ST_SYSTEMS];
static uint32_t seed;
static unsigned difficulty;
/* Count undirected physical links once; wormholes are tracked separately. */
static uint32_t bands[4],hop_sum[4],market_pairs[ST_POLITICS][ST_TECH_LEVELS];
static uint32_t start_direct_sum,start_route_sum;
static unsigned min_start_direct=ST_SYSTEMS,isolated_worlds,short_range_isolated;
static const uint8_t tanks[]={14u,17u,18u,20u};
typedef struct {
    unsigned placed,absent,within_gnat,within_upgrade,within_compactor;
    unsigned late_even_upgrade,longest_gnat,longest_upgrade,example_set;
    uint32_t example_seed;
    unsigned example_difficulty,example_gnat,example_upgrade;
} Audit;
static Audit results[TIMED];
static const char *const names[TIMED]={"Gemulon invasion","Daled experiment","Nix reactor"};

static void require(int ok,const char *what,unsigned a,unsigned b){
    if(ok)return;
    fprintf(stderr,"FAIL seed=%" PRIu32 " difficulty=%u: %s (%u,%u)\n",seed,difficulty,what,a,b);
    exit(1);
}
static uint8_t wormhole(unsigned from,unsigned to){
    unsigned i;
    for(i=0;i<ST_WORMHOLES;i++)
        if(g.galaxy.wormholes[i]==from)
            return (uint8_t)(g.galaxy.wormholes[(i+1u)%ST_WORMHOLES]==to);
    return 0;
}
static void build_graph(void){
    unsigned a,b;
    for(a=0;a<ST_SYSTEMS;a++){
        unsigned direct=0,physical=0;
        const STSystem *world=&g.galaxy.systems[a];
        require(world->market.politics<ST_POLITICS && world->market.tech<ST_TECH_LEVELS,"market bounds",a,0);
        require(world->market.tech>=st_politics[world->market.politics].min_tech &&
                world->market.tech<=st_politics[world->market.politics].max_tech,"incompatible market pair",a,world->market.politics);
        ++market_pairs[world->market.politics][world->market.tech];
        for(b=0;b<ST_SYSTEMS;b++){
            int dx=(int)g.galaxy.systems[a].x-g.galaxy.systems[b].x;
            int dy=(int)g.galaxy.systems[a].y-g.galaxy.systems[b].y;
            unsigned sq=(unsigned)(dx*dx+dy*dy);
            unsigned n=st_travel_distance(&g.galaxy.systems[a],&g.galaxy.systems[b]);
            unsigned wh=wormhole(a,b);
            require(n*n<=sq && (n+1u)*(n+1u)>sq,"distance not floor(sqrt)",a,b);
            require(wh==st_is_wormhole_route(&g.galaxy,(uint8_t)a,(uint8_t)b),"wormhole direction",a,b);
            require((sq<(ST_GNAT_FUEL_TANK+1u)*(ST_GNAT_FUEL_TANK+1u))==
                !!st_within_travel_range(&g.galaxy.systems[a],&g.galaxy.systems[b],ST_GNAT_FUEL_TANK),
                "starting tank reachability",a,b);
            edge[a][b]=a==b?UNREACHABLE:wh?0u:(uint8_t)n;
            if(edge[a][b]<=ST_GNAT_FUEL_TANK)++direct;
            if(a!=b && n<=ST_GNAT_FUEL_TANK)++physical;
            if(b<a){
                require(sq>49u,"planets too close",a,b);
                if(n<=12u)++bands[0];
                else if(n<=14u)++bands[1];
                else if(n<=17u)++bands[2];
                else if(n<=20u)++bands[3];
            }
        }
        require(direct==st_reachable_count(&g.galaxy,(uint8_t)a,ST_GNAT_FUEL_TANK),
            "direct neighbor count",a,direct);
        if(!physical)++isolated_worlds;
        if(physical<=1u)++short_range_isolated;
        if(a==g.current){
            require(direct>=3u && physical>=2u,"starting port lacks trading choices",physical,direct);
            start_direct_sum+=physical;start_route_sum+=direct;
            if(physical<min_start_direct)min_start_direct=physical;
        }
    }
}
/* Every warp takes one normal game day, including wormholes. Breadth-first
 * search minimizes hops, not parsecs. Reverse traversal checks return paths. */
static unsigned bfs(unsigned start,unsigned tank,int reverse){
    uint8_t queue[ST_SYSTEMS];
    unsigned head=0,tail=0,a,b;
    memset(distance,UNREACHABLE,sizeof(distance));
    distance[start]=0;queue[tail++]=(uint8_t)start;
    while(head<tail){
        a=queue[head++];
        for(b=0;b<ST_SYSTEMS;b++)if(distance[b]==UNREACHABLE &&
            (reverse?edge[b][a]:edge[a][b])<=tank){
            distance[b]=(uint8_t)(distance[a]+1u);
            queue[tail++]=(uint8_t)b;
        }
    }
    return tail;
}
/* Calculate the largest *catalog* range compatible with the cargo
 * prerequisite. Extra cargo bays may occupy unused gadget slots; a fuel
 * compactor occupies one slot and sets the range to 18, not a bonus +18.
 * No assumption about when or whether the compactor can be earned. */
static unsigned max_tank(unsigned cargo,int with_compactor){
    unsigned i,best=0;
    for(i=0;i<ST_BUYABLE_SHIPS;i++){
        const STShipType *s=&st_shiptypes[i];
        unsigned slots=s->gadget_slots;
        unsigned tank=s->fuel_tanks;
        if(with_compactor){
            if(!slots)continue;
            --slots;tank=18u;
        }
        if(s->cargo_bays+5u*slots>=cargo && tank>best)best=tank;
    }
    return best;
}
static void timed(unsigned index,unsigned offer,unsigned target,unsigned deadline,unsigned cargo){
    Audit *a=&results[index];
    unsigned gnat,upgrade,compactor,tank=max_tank(cargo,0),comp=max_tank(cargo,1);
    if(offer==ST_EVENT_NO_LOCATION){++a->absent;return;}
    require(offer<ST_SYSTEMS && target<ST_SYSTEMS,"invalid timed quest placement",offer,target);
    ++a->placed;
    bfs(offer,ST_GNAT_FUEL_TANK,0);gnat=distance[target];
    bfs(offer,tank,0);upgrade=distance[target];
    bfs(offer,comp,0);compactor=distance[target];
    require(gnat!=UNREACHABLE && upgrade!=UNREACHABLE && compactor!=UNREACHABLE,
        "quest disconnected despite sufficient catalog range",offer,target);
    if(gnat<=deadline)++a->within_gnat;
    if(upgrade<=deadline)++a->within_upgrade;
    if(compactor<=deadline)++a->within_compactor;
    if(gnat>a->longest_gnat)a->longest_gnat=gnat;
    if(upgrade>a->longest_upgrade)a->longest_upgrade=upgrade;
    if(upgrade>deadline && compactor>deadline){
        ++a->late_even_upgrade;
        if(!a->example_set){
            a->example_set=1;a->example_seed=seed;a->example_difficulty=difficulty;
            a->example_gnat=gnat;a->example_upgrade=upgrade;
        }
    }
}
static uint32_t number(const char *s){
    char *end;unsigned long n;
    errno=0;n=strtoul(s,&end,10);
    if(errno || !*s || *end || *s=='-' || n>UINT32_MAX){fprintf(stderr,"Invalid number: %s\n",s);exit(2);}
    return (uint32_t)n;
}
int main(int argc,char **argv){
    uint32_t first=90000u,count=40u,n;
    unsigned i,graphs=0,short_range_disconnected=0;
    if(argc>3){fprintf(stderr,"usage: %s [first-seed [seed-count]]\n",argv[0]);return 2;}
    if(argc>=2)first=number(argv[1]);
    if(argc>=3)count=number(argv[2]);
    if(!count || count>100000u)return 2;
    for(n=0;n<count;n++){
        seed=first+n;
        for(difficulty=0;difficulty<ST_DIFFICULTIES;difficulty++){
            require(st_game_new(&g,seed,(uint8_t)difficulty),"new career failed",0,0);
            build_graph();
            require(bfs(g.current,ST_GNAT_FUEL_TANK,0)==ST_SYSTEMS,
                "world unreachable in starting Gnat",g.current,ST_GNAT_FUEL_TANK);
            require(bfs(g.current,ST_GNAT_FUEL_TANK,1)==ST_SYSTEMS,
                "no return route in starting Gnat",g.current,ST_GNAT_FUEL_TANK);
            /* Every new ordinary world touches an earlier world within
             * 12 parsecs; the six initial anchors form a directed ring.
             * Preserve this stronger existing connectivity guarantee. */
            require(bfs(g.current,12u,0)==ST_SYSTEMS && bfs(g.current,12u,1)==ST_SYSTEMS,
                "12-parsec connected backbone missing",g.current,12);
            if(bfs(g.current,13u,0)<ST_SYSTEMS)++short_range_disconnected;
            for(i=0;i<sizeof(tanks);i++){
                unsigned w;
                require(bfs(g.current,tanks[i],0)==ST_SYSTEMS,"upgrade graph disconnected",tanks[i],0);
                for(w=0;w<ST_SYSTEMS;w++)hop_sum[i]+=distance[w];
            }
            /* Initial status is 1. Arriving on the failure status is already
             * too late. This excludes random rips, imprisonment and rescue. */
            timed(0,g.campaign_extra.invasion_location,ST_EVENT_GEMULON,ST_INVASION_FAILED-2u,0);
            timed(1,g.experiment_offer,ST_EX_DALED,ST_EX_FAILED-2u,0);
            timed(2,g.cargo_quests.locations[ST_REACTOR_OFFER],ST_REACTOR_NIX,ST_REACTOR_MELTDOWN-2u,15);
            ++graphs;
        }
    }
    printf("PASS: %u fresh galaxies, every world reachable and returnable with starting Gnat; %u graphs not fully reachable at tank 13\n",
        graphs,short_range_disconnected);
    for(i=0;i<TIMED;i++){
        Audit *a=&results[i];
        printf("%s: placed=%u absent=%u within_gnat=%u within_catalog=%u within_compactor=%u late_even_upgrade=%u longest_gnat=%u longest_catalog=%u\n",
            names[i],a->placed,a->absent,a->within_gnat,a->within_upgrade,a->within_compactor,
            a->late_even_upgrade,a->longest_gnat,a->longest_upgrade);
        if(a->example_set)printf("  example geometry-only missed deadline: seed=%" PRIu32 " difficulty=%u gnat_hops=%u catalog_hops=%u\n",
            a->example_seed,a->example_difficulty,a->example_gnat,a->example_upgrade);
    }
    /* Machine-readable aggregate for A/B balance review, not seed identity. */
    printf("GALAXY_STATS {\"graphs\":%u,\"worlds\":%lu,\"bands\":[",graphs,(unsigned long)graphs*ST_SYSTEMS);
    for(i=0;i<4u;i++)printf("%s%" PRIu32,i?",":"",bands[i]);
    printf("],\"hop_sum\":[");
    for(i=0;i<4u;i++)printf("%s%" PRIu32,i?",":"",hop_sum[i]);
    printf("],\"start_direct_sum\":%" PRIu32 ",\"start_route_sum\":%" PRIu32
           ",\"min_start_direct\":%u,\"isolated_worlds\":%u,\"degree_one_or_less\":%u,\"market_pairs\":[",
           start_direct_sum,start_route_sum,min_start_direct,isolated_worlds,short_range_isolated);
    for(i=0;i<ST_POLITICS*ST_TECH_LEVELS;i++)
        printf("%s%" PRIu32,i?",":"",market_pairs[i/ST_TECH_LEVELS][i%ST_TECH_LEVELS]);
    printf("],\"timed\":[");
    for(i=0;i<TIMED;i++)
        printf("%s{\"placed\":%u,\"within_gnat\":%u,\"within_catalog\":%u,\"within_compactor\":%u,\"late_even_upgrade\":%u}",i?",":"",
            results[i].placed,results[i].within_gnat,results[i].within_upgrade,results[i].within_compactor,results[i].late_even_upgrade);
    puts("]}");
    return 0;
}
