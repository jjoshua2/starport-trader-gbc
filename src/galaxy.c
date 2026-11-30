/* Original layout, world generation, and commodity production are adapted
 * from Pieter Spronck, Space Trader 1.2.2 Src/Traveler.c / Src/Global.c.
 * (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later.
 *
 * Intended numerical fidelity: coordinates, placement, tech/government
 * constraints, resources, events, item stock and one-way wormhole ring.
 * Intentional divergence: a seeded, byte-oriented game PRNG instead of Palm SysRandom(0),
 * generation attempt cap for robustness, and quest placements not yet ported.
 */
#include "galaxy.h"
#include <string.h>
#ifndef __SDCC
#include <assert.h>
#endif
#ifdef __SDCC
#include <gbdk/console.h>
#include <stdio.h>
static void galaxy_progress(uint8_t done,uint32_t attempts){
    (void)attempts;
    gotoxy(0,7);printf("Systems: %u/120",(unsigned)done);
}
#else
static void galaxy_progress(uint8_t done,uint32_t attempts){(void)done;(void)attempts;}
#endif

const char *const st_system_names[ST_SYSTEMS] = {
    "Acamar",
    "Adahn",
    "Aldea",
    "Andevian",
    "Antedi",
    "Balosnee",
    "Baratas",
    "Brax",
    "Bretel",
    "Calondia",
    "Campor",
    "Capelle",
    "Carzon",
    "Castor",
    "Cestus",
    "Cheron",
    "Courteney",
    "Daled",
    "Damast",
    "Davlos",
    "Deneb",
    "Deneva",
    "Devidia",
    "Draylon",
    "Drema",
    "Endor",
    "Esmee",
    "Exo",
    "Ferris",
    "Festen",
    "Fourmi",
    "Frolix",
    "Gemulon",
    "Guinifer",
    "Hades",
    "Hamlet",
    "Helena",
    "Hulst",
    "Iodine",
    "Iralius",
    "Janus",
    "Japori",
    "Jarada",
    "Jason",
    "Kaylon",
    "Khefka",
    "Kira",
    "Klaatu",
    "Klaestron",
    "Korma",
    "Kravat",
    "Krios",
    "Laertes",
    "Largo",
    "Lave",
    "Ligon",
    "Lowry",
    "Magrat",
    "Malcoria",
    "Melina",
    "Mentar",
    "Merik",
    "Mintaka",
    "Montor",
    "Mordan",
    "Myrthe",
    "Nelvana",
    "Nix",
    "Nyle",
    "Odet",
    "Og",
    "Omega",
    "Omphalos",
    "Orias",
    "Othello",
    "Parade",
    "Penthara",
    "Picard",
    "Pollux",
    "Quator",
    "Rakhar",
    "Ran",
    "Regulas",
    "Relva",
    "Rhymus",
    "Rochani",
    "Rubicum",
    "Rutia",
    "Sarpeidon",
    "Sefalla",
    "Seltrice",
    "Sigma",
    "Sol",
    "Somari",
    "Stakoron",
    "Styris",
    "Talani",
    "Tamus",
    "Tantalos",
    "Tanuga",
    "Tarchannen",
    "Terosa",
    "Thera",
    "Titan",
    "Torin",
    "Triacus",
    "Turkana",
    "Tyrus",
    "Umberlee",
    "Utopia",
    "Vadera",
    "Vagra",
    "Vandor",
    "Ventax",
    "Xenon",
    "Xerxes",
    "Yew",
    "Yojimbo",
    "Zalkon",
    "Zuul"
};

#ifdef ST_RNG_LEGACY
/* Benchmark control: previous generator and range reduction. */
uint16_t st_random(STGalaxy *g, uint16_t max_exclusive) ST_GALAXY_HOME {
    uint32_t x;
    if(!max_exclusive) return 0;
    x = g->rng_state;
    if(!x) x = 0x6d2b79f5UL;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng_state = x;
    return (uint16_t)((uint16_t)x % max_exclusive);
}
#else
/* Four 8-bit lanes, with a primitive linear state transition and additive
 * output mixing. The host test proves its period is 2^32-1 for every
 * nonzero seed (all-zero state maps to the existing default seed).
 * This is a game PRNG, not a cryptographic generator.
 */
static inline uint8_t rng_byte(uint8_t *s){
    uint8_t a=s[0],d=s[3];
    uint8_t t=(uint8_t)(a^(uint8_t)(a<<1));
    uint8_t e=(uint8_t)(d^(d>>3)^t^(t>>1));
    s[0]=s[1];s[1]=s[2];s[2]=d;s[3]=e;
    return (uint8_t)(e+s[0]);
}
static inline uint8_t range_mask(uint8_t limit){
    limit|=(uint8_t)(limit>>1);
    limit|=(uint8_t)(limit>>2);
    return (uint8_t)(limit|(limit>>4));
}
#if defined(__SDCC) && !defined(ST_RNG_C_REFERENCE)
/* Same byte-state transition and rejection sampling as the C generator.
 * Oldcall stack arguments: state pointer at SP+2, 8-bit limit at SP+4;
 * return in DE. BC holds limit and mask, HL walks the four state lanes.
 * Keep the entire rejection loop in registers with no nested calls. */
uint16_t st_rng_bounded8_fast(uint8_t *s,uint8_t limit) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        ld b,a
        ld c,a
        srl a
        or c
        ld c,a
        srl a
        srl a
        or c
        ld c,a
        swap a
        and #0x0f
        or c
        ld c,a
        ld h,d
        ld l,e
001$:
        ; D = t XOR (t >> 1), t = old lane0 XOR (lane0 << 1).
        ld a,(hl+)
        ld d,a
        add a,a
        xor d
        ld d,a
        srl a
        xor d
        ld d,a
        ; Shift the remaining state lanes left; retain old lane1 in E.
        ld a,(hl+)
        ld e,a
        dec hl
        dec hl
        ld (hl+),a
        inc hl
        ld a,(hl-)
        ld (hl+),a
        inc hl
        ld a,(hl-)
        ld (hl+),a
        ; New lane3 = old lane3 XOR (old lane3 >> 3) XOR D.
        xor d
        ld d,a
        ld a,(hl)
        srl a
        srl a
        srl a
        xor d
        ld (hl),a
        add a,e
        and c
        cp b
        jr c,002$
        jr z,002$
        dec hl
        dec hl
        dec hl
        jr 001$
002$:
        ld e,a
        ld d,#0
        ret
    __endasm;
}
#endif
static uint16_t rng_bounded(uint8_t *s,uint16_t max){
    uint16_t limit=(uint16_t)(max-1u);
    uint8_t r,mask;
    /* Nearly all galaxy draws fit in one byte. Mask to the smallest
     * enclosing power of two and retry out-of-range values, rather than
     * using a software 16-bit remainder or introducing modulo bias. */
    if(limit<=255u){
#if defined(__SDCC) && !defined(ST_RNG_C_REFERENCE)
        return st_rng_bounded8_fast(s,(uint8_t)limit);
#else
        mask=range_mask((uint8_t)limit);
        do {r=(uint8_t)(rng_byte(s)&mask);} while(r>(uint8_t)limit);
        return r;
#endif
    }
    mask=range_mask((uint8_t)(limit>>8));
    do {
        uint8_t hi=(uint8_t)(rng_byte(s)&mask);
        r=rng_byte(s);
        if(hi<(uint8_t)(limit>>8) || (hi==(uint8_t)(limit>>8) && r<=(uint8_t)limit))
            return (uint16_t)(((uint16_t)hi<<8)|r);
    } while(1);
}
uint16_t st_random(STGalaxy *g,uint16_t max) ST_GALAXY_HOME {
    if(!max)return 0;
    if(!g->rng_state)g->rng_state=0x6d2b79f5UL;
#ifdef __SDCC
    /* SM83 stores uint32_t least-significant byte first. Access the
     * existing state directly; there is no extra WRAM or save field. */
    return rng_bounded((uint8_t *)&g->rng_state,max);
#else
    uint32_t x=g->rng_state;
    uint8_t s[4]={(uint8_t)x,(uint8_t)(x>>8),(uint8_t)(x>>16),(uint8_t)(x>>24)};
    uint16_t result=rng_bounded(s,max);
    g->rng_state=(uint32_t)s[0]|((uint32_t)s[1]<<8)|((uint32_t)s[2]<<16)|((uint32_t)s[3]<<24);
    return result;
#endif
}
#endif
uint16_t st_squared_distance(const STSystem *a, const STSystem *b) ST_GALAXY_HOME {
    int16_t dx=(int16_t)a->x-(int16_t)b->x;
    int16_t dy=(int16_t)a->y-(int16_t)b->y;
    uint16_t x=(uint16_t)(dx<0?-dx:dx),y=(uint16_t)(dy<0?-dy:dy);
    /* 150^2 + 110^2 = 34600: an unsigned 16-bit square/sum is sufficient.
     * Avoid painfully slow 32-bit multiplies on LR35902.
     */
    return (uint16_t)(x*x+y*y);
}
static uint8_t distance_from_square(uint16_t sq){
    uint16_t lo=0,hi=187u,mid,square;
    /* 8 iterations vs up to 186 linear sqrt iterations on Game Boy. */
    while(lo<=hi) {
        mid=(uint16_t)((lo+hi)>>1);
        square=(uint16_t)(mid*mid);
        if(square==sq)return (uint8_t)mid;
        if(square<sq)lo=(uint16_t)(mid+1u);
        else hi=(uint16_t)(mid-1u);
    }
    return (uint8_t)hi;
}
uint8_t st_travel_distance(const STSystem *a,const STSystem *b){
    return distance_from_square(st_squared_distance(a,b));
}
/* Find the first nearest quest port at least 70 parsecs away, using the
 * same truncated distance and strict comparison as the original search.
 * A squared upper bound excludes ties even if their actual squared
 * distances differ. Only a newly improving candidate needs a square root.
 * Zero is the sentinel for no candidate yet. */
uint8_t st_quest_distance_improves(uint16_t squared,uint16_t *upper){
    uint16_t distance;
#ifdef ST_QUEST_DISTANCE_LEGACY
    distance=distance_from_square(squared);
    if(distance<70u || (*upper && distance*distance>=*upper))return 0u;
#else
    if(squared<4900u || (*upper && squared>=*upper))return 0u;
    distance=distance_from_square(squared);
#endif
    *upper=distance*distance;
    return 1u;
}
uint8_t st_within_travel_range(const STSystem *a,const STSystem *b,uint8_t fuel){
    uint16_t next=(uint16_t)fuel+1u;
    /* floor(sqrt(squared)) <= fuel exactly when the next square is larger. */
    return fuel==UINT8_MAX || st_squared_distance(a,b)<next*next;
}
static uint8_t allowed(const STGalaxy *g, uint8_t index, uint8_t good){
    const STWorldMarket *w=&g->systems[index].market;
    if(w->tech < st_goods[good].tech_production) return 0;
    if(good==ST_GOOD_CRYSTALS && !st_politics[w->politics].crystals_ok) return 0;
    if(good==ST_GOOD_BLASTERS && !st_politics[w->politics].blasters_ok) return 0;
    return 1;
}
static void init_stock(STGalaxy *g, uint8_t index, uint8_t difficulty) {
    uint8_t good;
    STSystem *s=&g->systems[index];
    for(good=0;good<ST_GOODS;good++){
        if(!allowed(g,index,good)){
            s->stock[good]=0;
        }else{
            /* Fix Palm's commodity-index/system-index mix-up: restock
             * using this world's size, not an unrelated planet's size. */
            /* Preserve the existing GCC/GBDK draw order explicitly.
             * C does not specify function argument evaluation order. */
            uint8_t drift_minus=(uint8_t)st_random(g,10);
            uint8_t drift_plus=(uint8_t)st_random(g,10);
            uint8_t quantity=(uint8_t)st_random(g,5);
            s->stock[good]=(uint16_t)st_initial_stock(
              good,s->market,difficulty,s->market.size,
              quantity,drift_plus,drift_minus);
        }
    }
}
uint8_t st_is_wormhole_route(const STGalaxy *g, uint8_t from, uint8_t to) ST_GALAXY_HOME {
    uint8_t i;
    if(from>=ST_SYSTEMS || to>=ST_SYSTEMS) return 0;
    for(i=0;i<ST_WORMHOLES;i++){
        if(g->wormholes[i]==from)
            return g->wormholes[(uint8_t)((i+1u)%ST_WORMHOLES)]==to;
    }
    return 0;
}
/* Cheap axis prefilter; keep unsigned differences exact on the 8-bit CPU. */
static inline uint8_t coord_delta(uint8_t a,uint8_t b){
    return a>=b ? (uint8_t)(a-b) : (uint8_t)(b-a);
}
static uint8_t reachable_count_limit(const STGalaxy *g,uint8_t index,uint8_t tank,uint8_t limit){
    uint8_t i,count=0,dest=ST_SYSTEMS;
    const STSystem *a,*b=g->systems;
    uint16_t next=(uint16_t)tank+1u,limit_sq=(uint16_t)(next*next);
    if(index>=ST_SYSTEMS)return 0;
    a=&g->systems[index];
    for(i=0;i<ST_WORMHOLES;i++){
        if(g->wormholes[i]==index){
            dest=g->wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
            break;
        }
    }
    for(i=0;i<ST_SYSTEMS;i++,b++){
        if(i==index)continue;
        if(i==dest || tank==UINT8_MAX ||
           (coord_delta(a->x,b->x)<=tank && coord_delta(a->y,b->y)<=tank &&
            st_squared_distance(a,b)<limit_sq)){
            if(++count>=limit)break;
        }
    }
    return count;
}
uint8_t st_reachable_count(const STGalaxy *g,uint8_t index,uint8_t tank){
    return reachable_count_limit(g,index,tank,ST_SYSTEMS);
}
/* For integer dx, these are the maximum dy satisfying the original
 * squared-distance comparisons. Far-away worlds cost only an X check.
 * Tables replace two software multiplications per attempted pair. */
#if ST_CLOSE_DIST != 13 || ST_MIN_DIST != 6
#error Regenerate exact placement radius tables when changing distances
#endif
static const uint8_t close_y[ST_CLOSE_DIST]={12,12,12,12,12,11,11,10,10,9,8,6,4};
static const uint8_t reject_y[ST_MIN_DIST+2]={7,6,6,6,5,4,3,0};
#ifndef __SDCC
/* Exhaustive reference verification of the tables, excluded from the ROM. */
uint8_t st_test_placement_limits(void){
    uint16_t dx,dy;
    for(dx=0;dx<ST_GALAXY_WIDTH;dx++){
        for(dy=0;dy<ST_GALAXY_HEIGHT;dy++){
            uint16_t sq=(uint16_t)(dx*dx+dy*dy);
            if((dx<ST_CLOSE_DIST && dy<=close_y[dx])!=(sq<ST_CLOSE_DIST*ST_CLOSE_DIST))return 0;
            if((dx<=ST_MIN_DIST+1 && dy<=reject_y[dx])!=(sq<=(ST_MIN_DIST+1)*(ST_MIN_DIST+1)))return 0;
        }
    }
    return 1;
}
#endif
/* Placement-only spatial index, not part of STGalaxy or the save schema.
 * A cell is 16x16; all worlds closer than 13 lie in the candidate's
 * intersecting cells. Use 8-bit indices and a sentinel, not pointers.
 * 70 heads + 120 links = 190 bytes of temporary stack, no persistent WRAM.
 * Accepted planets are inserted once; failed tech/placement rolls never are.
 */
#define ST_CELL_COLS ((ST_GALAXY_WIDTH+15u)/16u)
#define ST_CELL_ROWS ((ST_GALAXY_HEIGHT+15u)/16u)
#define ST_CELL_COUNT (ST_CELL_COLS*ST_CELL_ROWS)
#define ST_PLACEMENT_CLOSE 1u
#define ST_PLACEMENT_REJECT 2u
typedef struct {
    uint8_t head[ST_CELL_COUNT],next[ST_SYSTEMS];
} STPlacementGrid;
static uint8_t placement_cell(const STSystem *w){
    return (uint8_t)((w->y>>4)*ST_CELL_COLS+(w->x>>4));
}
/* The same 16x16 spatial index also accelerates the initial port search.
 * Rebuild after the location shuffle. Only cells intersecting a 14-unit
 * bounding square can contain direct routes. A wormhole destination is
 * counted separately, exactly once, even if outside the local cells.
 * The old scan is retained for synthetic/out-of-bounds coordinates. */
#if ST_GNAT_FUEL_TANK != 14
#error Regenerate exact starting radius table when changing Gnat range
#endif
static const uint8_t start_y[15]={14u,14u,14u,14u,14u,14u,13u,13u,12u,11u,11u,10u,8u,7u,5u};
static uint8_t build_start_grid(const STGalaxy *g,STPlacementGrid *grid){
    uint8_t i;
    const STSystem *w=g->systems;
    memset(grid->head,ST_SYSTEMS,sizeof(grid->head));
    for(i=0u;i<ST_SYSTEMS;i++,w++){
        uint8_t cell;
        if(w->x>=ST_GALAXY_WIDTH || w->y>=ST_GALAXY_HEIGHT)return 0u;
        cell=placement_cell(w);
        grid->next[i]=grid->head[cell];
        grid->head[cell]=i;
    }
    return 1u;
}
static uint8_t start_connected(const STGalaxy *g,const STPlacementGrid *grid,uint8_t index,uint8_t indexed){
    const STSystem *w=&g->systems[index];
    uint8_t x,y,row,count=0u,dest=ST_SYSTEMS,i,found;
    uint8_t minx,miny,maxx,maxy;
    if(!indexed)return reachable_count_limit(g,index,ST_GNAT_FUEL_TANK,3u)>=3u;
    for(i=0u;i<ST_WORMHOLES;i++){
        if(g->wormholes[i]==index){
            dest=g->wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
            if(dest<ST_SYSTEMS && dest!=index)count=1u;
            break;
        }
    }
    minx=w->x>=14u?(uint8_t)((w->x-14u)>>4):0u;
    miny=w->y>=14u?(uint8_t)((w->y-14u)>>4):0u;
    maxx=(uint8_t)((w->x+14u)>>4);
    maxy=(uint8_t)((w->y+14u)>>4);
    if(maxx>=ST_CELL_COLS)maxx=ST_CELL_COLS-1u;
    if(maxy>=ST_CELL_ROWS)maxy=ST_CELL_ROWS-1u;
    row=(uint8_t)(miny*ST_CELL_COLS);
    for(y=miny;y<=maxy;y++,row+=ST_CELL_COLS){
        for(x=minx;x<=maxx;x++){
            uint8_t j=grid->head[row+x];
            while(j<ST_SYSTEMS){
                if(j!=index && j!=dest){
                    const STSystem *other=&g->systems[j];
                    uint8_t dx=coord_delta(other->x,w->x);
                    if(dx<=14u && coord_delta(other->y,w->y)<=start_y[dx]){
                        if(++count>=3u)goto complete;
                    }
                }
                j=grid->next[j];
            }
        }
    }
complete:
    found=count>=3u;
#ifndef __SDCC
    assert(found==(reachable_count_limit(g,index,ST_GNAT_FUEL_TANK,3u)>=3u));
#endif
    return found;
}
uint8_t st_find_start(STGalaxy *g){
    uint8_t i,chosen=ST_SYSTEMS;
    STPlacementGrid grid;
    uint8_t indexed=build_start_grid(g,&grid);
    uint16_t possibilities=0;
#ifdef ST_START_GRID_LEGACY
    indexed=0u; /* Diagnostic control: use original candidate scan. */
#endif
    for(i=0;i<ST_SYSTEMS;i++){
        const STWorldMarket *w=&g->systems[i].market;
        if(w->tech<1 || w->tech>=6)continue;
        /* Exact original starting ship range is Gnat fuel tank size 14. */
        if(!start_connected(g,&grid,i,indexed))continue;
        ++possibilities;
        if(st_random(g,possibilities)==0)chosen=i;
    }
    if(chosen==ST_SYSTEMS){
        /* Prefer a connected port of any tech level before accepting an
         * isolated world. Only consume a fallback draw when needed. */
        uint8_t candidate=(uint8_t)st_random(g,ST_SYSTEMS);
        chosen=candidate;
        for(i=0;i<ST_SYSTEMS;i++){
            if(start_connected(g,&grid,candidate,indexed))return candidate;
            candidate=(uint8_t)((candidate+1u)%ST_SYSTEMS);
        }
    }
    return chosen;
}
static uint8_t placement_check(const STGalaxy *g,const STPlacementGrid *grid,const STSystem *w){
    uint8_t x,y,row,close=0u;
    uint8_t minx=w->x>=12u?(uint8_t)((w->x-12u)>>4):0u;
    uint8_t miny=w->y>=12u?(uint8_t)((w->y-12u)>>4):0u;
    uint8_t maxx=(uint8_t)((w->x+12u)>>4);
    uint8_t maxy=(uint8_t)((w->y+12u)>>4);
    if(maxx>=ST_CELL_COLS)maxx=ST_CELL_COLS-1u;
    if(maxy>=ST_CELL_ROWS)maxy=ST_CELL_ROWS-1u;
    row=(uint8_t)(miny*ST_CELL_COLS);
    for(y=miny;y<=maxy;y++,row+=ST_CELL_COLS){
        for(x=minx;x<=maxx;x++){
            uint8_t j=grid->head[row+x];
            while(j<ST_SYSTEMS){
                const STSystem *previous=&g->systems[j];
                uint8_t dx=coord_delta(previous->x,w->x),dy;
                if(dx<ST_CLOSE_DIST){
                    dy=coord_delta(previous->y,w->y);
                    if(dx<=ST_MIN_DIST+1 && dy<=reject_y[dx])return ST_PLACEMENT_REJECT;
                    if(dy<=close_y[dx])close=ST_PLACEMENT_CLOSE;
                }
                j=grid->next[j];
            }
        }
    }
    return close;
}
#ifndef __SDCC
/* Independent old all-planets scan, checked on every generated candidate
 * in host tests, including rejected candidates, all difficulties and seeds.
 * Iteration order cannot change the verdict: a collision dominates close.
 */
static uint8_t placement_reference(const STGalaxy *g,const STSystem *w,uint8_t index){
    uint8_t j,close=0u;
    for(j=0u;j<index;j++){
        uint16_t sq=st_squared_distance(&g->systems[j],w);
        if(sq<=(ST_MIN_DIST+1)*(ST_MIN_DIST+1))return ST_PLACEMENT_REJECT;
        if(sq<ST_CLOSE_DIST*ST_CLOSE_DIST)close=ST_PLACEMENT_CLOSE;
    }
    return close;
}
#endif
uint8_t st_generate_galaxy(STGalaxy *g, uint32_t seed, uint8_t difficulty){
    uint8_t index=0,i,j;
    uint32_t tries=0;
    STPlacementGrid grid;
    if(difficulty>=ST_DIFFICULTIES)return 0;
    memset(g,0,sizeof(*g));
    memset(grid.head,ST_SYSTEMS,sizeof(grid.head));
    g->rng_state=seed ? seed : 0x6d2b79f5UL;
    while(index<ST_SYSTEMS) {
        STSystem *w=&g->systems[index];
        uint8_t cell;
        ++tries;
        if(tries>250000UL)return 0;
        if((tries & 0x1fffUL)==0u)galaxy_progress(index,tries);
        if(index<ST_WORMHOLES) {
            int16_t x=((ST_CLOSE_DIST>>1)-(int16_t)st_random(g,ST_CLOSE_DIST)) +
                ((ST_GALAXY_WIDTH*(1+2*(index%3)))/6);
            int16_t y=((ST_CLOSE_DIST>>1)-(int16_t)st_random(g,ST_CLOSE_DIST)) +
                ((ST_GALAXY_HEIGHT*(index<3?1:3))/4);
            w->x=(uint8_t)x;w->y=(uint8_t)y;
            g->wormholes[index]=index;
        }else{
            w->x=(uint8_t)(1+st_random(g,ST_GALAXY_WIDTH-2));
            w->y=(uint8_t)(1+st_random(g,ST_GALAXY_HEIGHT-2));
            {
                uint8_t verdict=placement_check(g,&grid,w);
#ifndef __SDCC
                assert(verdict==placement_reference(g,w,index));
#endif
                if(verdict!=ST_PLACEMENT_CLOSE)continue;
            }
        }
        w->market.tech=(uint8_t)st_random(g,ST_TECH_LEVELS);
        w->market.politics=(uint8_t)st_random(g,ST_POLITICS);
        if(w->market.tech<st_politics[w->market.politics].min_tech ||
           w->market.tech>st_politics[w->market.politics].max_tech)
            continue;
        w->market.resource=(st_random(g,5)>=3u)
             ? (uint8_t)(1+st_random(g,12)) : 0;
        w->market.size=(uint8_t)st_random(g,5);
        w->market.status=(st_random(g,100)<15u)
             ? (uint8_t)(1+st_random(g,7)) : 0;
        init_stock(g,index,difficulty);
        cell=placement_cell(w);
        grid.next[index]=grid.head[cell];
        grid.head[cell]=index;
        ++index;
        if((index % 10u)==0u)galaxy_progress(index,tries);
    }
    /* Shuffle only locations (not the fixed names/data), avoiding wormhole
     * endpoints as partner worlds, just like StartNewGame in 1.2.2. */
    for(i=0;i<ST_SYSTEMS;i++){
        uint8_t wormhole_i=0;
        uint8_t wx,wy;
        for(j=0;j<ST_WORMHOLES;j++) if(g->wormholes[j]==i)wormhole_i=1;
        j=(uint8_t)st_random(g,ST_SYSTEMS);
        {
            uint8_t k,skip=0;
            for(k=0;k<ST_WORMHOLES;k++) if(g->wormholes[k]==j)skip=1;
            if(skip)continue;
        }
        wx=g->systems[i].x;wy=g->systems[i].y;
        g->systems[i].x=g->systems[j].x;
        g->systems[i].y=g->systems[j].y;
        g->systems[j].x=wx;g->systems[j].y=wy;
        if(wormhole_i){
            uint8_t k;
            for(k=0;k<ST_WORMHOLES;k++)
                if(g->wormholes[k]==i){g->wormholes[k]=j;break;}
        }
    }
    for(i=0;i<ST_WORMHOLES;i++){
        uint8_t other=(uint8_t)st_random(g,ST_WORMHOLES);
        j=g->wormholes[i];g->wormholes[i]=g->wormholes[other];
        g->wormholes[other]=j;
    }
    return 1;
}

/* Original 1.2.2 Arrival: ShuffleStatus; ChangeQuantities.
 * Only worlds with nonzero countdown gradually change their stock.
 */
void st_advance_worlds(STGalaxy *g, uint8_t difficulty){
    uint8_t i,j;
    for(i=0;i<ST_SYSTEMS;i++){
        STSystem *s=&g->systems[i];
        if(s->market.status){
            if(st_random(g,100)<15u)s->market.status=0;
        } else if(st_random(g,100)<15u) {
            s->market.status=(uint8_t)(1u+st_random(g,7));
        }
    }
    for(i=0;i<ST_SYSTEMS;i++){
        STSystem *s=&g->systems[i];
        if(!s->countdown)continue;
        --s->countdown;
        if(s->countdown>(uint8_t)(3u+difficulty))
            s->countdown=(uint8_t)(3u+difficulty);
        else if(!s->countdown) {
            init_stock(g,i,difficulty);
        } else {
            for(j=0;j<ST_GOODS;j++){
                int16_t newqty,plus,minus;
                if(!allowed(g,i,j)){s->stock[j]=0;continue;}
                plus=(int16_t)st_random(g,5);
                minus=(int16_t)st_random(g,5);
                newqty=(int16_t)s->stock[j]+plus-minus;
                s->stock[j]=(uint16_t)(newqty<0?0:newqty);
            }
        }
    }
}
