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
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#elif defined(ST_ACHIEVEMENT_REVIEW)
#include "scenario_rules.h"
#endif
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
/* Independent small-range streams for quest and crew initialization.
 * They deliberately do not consume the serialized main-game RNG. */
uint8_t st_seed_roll(uint32_t *seed,uint8_t bound) ST_GALAXY_HOME {
    if(!bound)return 0u;
    if(!*seed)*seed=0x6d2b79f5UL;
#if defined(__SDCC) && !defined(ST_RNG_C_REFERENCE)
    return (uint8_t)st_rng_bounded8_fast((uint8_t *)seed,(uint8_t)(bound-1u));
#elif defined(__SDCC)
    return (uint8_t)rng_bounded((uint8_t *)seed,bound);
#else
    uint32_t x=*seed;
    uint8_t s[4]={(uint8_t)x,(uint8_t)(x>>8),(uint8_t)(x>>16),(uint8_t)(x>>24)};
    uint8_t result=(uint8_t)rng_bounded(s,bound);
    *seed=(uint32_t)s[0]|((uint32_t)s[1]<<8)|((uint32_t)s[2]<<16)|((uint32_t)s[3]<<24);
    return result;
#endif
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
    /* Palm Math.c rounds to the nearer square. For integer sq, round
     * up iff sq > n*(n+1). Clamp synthetic out-of-geometry inputs at 187. */
    return (uint8_t)(hi+(hi<187u && sq>hi*(hi+1u)));
}
uint8_t st_travel_distance(const STSystem *a,const STSystem *b){
    return distance_from_square(st_squared_distance(a,b));
}
/* Find the first nearest quest port at least 70 parsecs away, using the
 * same rounded distance and strict comparison as the original search.
 * A squared upper bound excludes ties even if their actual squared
 * distances differ. Only a newly improving candidate needs a square root.
 * Zero is the sentinel for no candidate yet. */
uint8_t st_quest_distance_improves(uint16_t squared,uint16_t *upper){
    uint16_t distance;
#ifdef ST_QUEST_DISTANCE_LEGACY
    distance=distance_from_square(squared);
    if(distance<70u || (*upper && distance*(distance-1u)+1u>=*upper))return 0u;
#else
    if(squared<ST_QUEST_MIN_SQUARED || (*upper && squared>=*upper))return 0u;
    distance=distance_from_square(squared);
#endif
    *upper=(uint16_t)(distance*(distance-1u)+1u);
    return 1u;
}
uint8_t st_within_travel_range(const STSystem *a,const STSystem *b,uint8_t fuel){
    /* Nearest integer sqrt <= fuel iff squared <= fuel*(fuel+1).
     * Fuel=255 retains the existing saturated synthetic-map behavior. */
    return fuel==UINT8_MAX || st_squared_distance(a,b)<=(uint16_t)fuel*(fuel+1u);
}
/* All generation draws have nonzero state and a bound in 1..256.
 * Bypass the public 16-bit dispatch and repeated zero-state validation.
 * The initial seed and public advance-worlds draw establish that invariant. */
#if defined(__SDCC) && !defined(ST_RNG_LEGACY) && !defined(ST_RNG_C_REFERENCE) && !defined(ST_STARTUP_REFERENCE)
#define GENERATION_ROLL(state,galaxy,bound) st_rng_bounded8_fast((state),(uint8_t)((bound)-1u))
#else
#define GENERATION_ROLL(state,galaxy,bound) st_random((galaxy),(bound))
#endif
static uint8_t allowed(const STWorldMarket *w,uint8_t good){
    if(w->tech < st_goods[good].tech_production) return 0;
    if(good==ST_GOOD_CRYSTALS && !st_politics[w->politics].crystals_ok) return 0;
    if(good==ST_GOOD_BLASTERS && !st_politics[w->politics].blasters_ok) return 0;
    return 1;
}
/* One uniform 0..99 draw selects the two independent uniform 0..9
 * values used by initial stock. The packed table replaces division and
 * preserves every ordered pair with exactly the same probability. */
#if !defined(__SDCC) || (!defined(ST_SUB2_REFERENCE) && !defined(ST_GENERATION_REFERENCE) && !defined(ST_RNG_LEGACY))
static const uint8_t stock_drift_pairs[100]={
    0x00u,0x01u,0x02u,0x03u,0x04u,0x05u,0x06u,0x07u,0x08u,0x09u,
    0x10u,0x11u,0x12u,0x13u,0x14u,0x15u,0x16u,0x17u,0x18u,0x19u,
    0x20u,0x21u,0x22u,0x23u,0x24u,0x25u,0x26u,0x27u,0x28u,0x29u,
    0x30u,0x31u,0x32u,0x33u,0x34u,0x35u,0x36u,0x37u,0x38u,0x39u,
    0x40u,0x41u,0x42u,0x43u,0x44u,0x45u,0x46u,0x47u,0x48u,0x49u,
    0x50u,0x51u,0x52u,0x53u,0x54u,0x55u,0x56u,0x57u,0x58u,0x59u,
    0x60u,0x61u,0x62u,0x63u,0x64u,0x65u,0x66u,0x67u,0x68u,0x69u,
    0x70u,0x71u,0x72u,0x73u,0x74u,0x75u,0x76u,0x77u,0x78u,0x79u,
    0x80u,0x81u,0x82u,0x83u,0x84u,0x85u,0x86u,0x87u,0x88u,0x89u,
    0x90u,0x91u,0x92u,0x93u,0x94u,0x95u,0x96u,0x97u,0x98u,0x99u,
};
#endif
#ifndef __SDCC
uint8_t st_test_stock_drift_pairs(void){
    uint8_t i;
    for(i=0u;i<100u;i++)
        if((stock_drift_pairs[i]>>4)!=i/10u || (stock_drift_pairs[i]&15u)!=i%10u)return 0u;
    return 1u;
}
#endif
static void init_stock(STGalaxy *g, STSystem *s, uint8_t difficulty,uint8_t generating) {
    uint8_t good;
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
    (void)generating;
#endif
#if defined(__SDCC) && !defined(ST_RNG_LEGACY) && !defined(ST_RNG_C_REFERENCE) && !defined(ST_STARTUP_REFERENCE)
    uint8_t *rng=(uint8_t *)&g->rng_state;
#endif
#ifndef ST_STOCK_KERNEL_REFERENCE
    const STGood *item=st_goods;
    const STPolitics *policy=&st_politics[s->market.politics];
    uint16_t *stock=s->stock;
    for(good=0;good<ST_GOODS;good++,item++,stock++){
        if(s->market.tech<item->tech_production ||
           (good==ST_GOOD_CRYSTALS && !policy->crystals_ok) ||
           (good==ST_GOOD_BLASTERS && !policy->blasters_ok)){
            *stock=0u;
#else
    for(good=0;good<ST_GOODS;good++){
        if(!allowed(&s->market,good)){
            s->stock[good]=0;
#endif
        }else{
            /* Fix Palm's commodity-index/system-index mix-up: restock
             * using this world's size, not an unrelated planet's size. */
            /* Preserve the existing GCC/GBDK draw order explicitly.
             * C does not specify function argument evaluation order. */
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
            uint8_t drift_minus=(uint8_t)GENERATION_ROLL(rng,g,10);
            uint8_t drift_plus=(uint8_t)GENERATION_ROLL(rng,g,10);
#else
            uint8_t drift_minus,drift_plus;
            if(generating){
                uint8_t pair=stock_drift_pairs[(uint8_t)GENERATION_ROLL(rng,g,100)];
                drift_minus=pair>>4;drift_plus=pair&15u;
            }else{
                /* Preserve the established live-world restock stream. */
                drift_minus=(uint8_t)GENERATION_ROLL(rng,g,10);
                drift_plus=(uint8_t)GENERATION_ROLL(rng,g,10);
            }
#endif
            uint8_t quantity=(uint8_t)GENERATION_ROLL(rng,g,5);
#ifndef ST_STOCK_KERNEL_REFERENCE
            /* The generated world is known valid. Live restocks still
             * use the checked API, preserving its defensive behavior. */
            if(generating){
                *stock=st_stock_for_allowed(item,&s->market,difficulty,s->market.size,
                    quantity,(int8_t)((int16_t)drift_minus-drift_plus),
                    good==ST_GOOD_CRYSTALS || good==ST_GOOD_ROBOTS);
            }else
                *stock=(uint16_t)st_initial_stock(good,s->market,difficulty,s->market.size,
                    quantity,drift_plus,drift_minus);
#else
            s->stock[good]=(uint16_t)st_initial_stock(
              good,s->market,difficulty,s->market.size,
              quantity,drift_plus,drift_minus);
#endif
        }
    }
}
uint8_t st_is_wormhole_route(const STGalaxy *g, uint8_t from, uint8_t to) ST_GALAXY_HOME {
    uint8_t i;
    if(from>=ST_SYSTEMS || to>=ST_SYSTEMS) return 0;
    for(i=0;i<ST_WORMHOLES;i++){
        if(g->wormholes[i]==from){
#ifdef ST_CHALLENGE_LAB
            if(st_lab_reverse_wormholes() && g->wormholes[(uint8_t)((i+ST_WORMHOLES-1u)%ST_WORMHOLES)]==to)return 1u;
#elif defined(ST_ACHIEVEMENT_REVIEW)
            if(g->scenario==ST_RULE_NETWORK && g->wormholes[i?i-1u:ST_WORMHOLES-1u]==to)return 1u;
#endif
            return g->wormholes[(uint8_t)((i+1u)%ST_WORMHOLES)]==to;
        }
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
    uint16_t limit_sq=(uint16_t)tank*(tank+1u);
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
            st_squared_distance(a,b)<=limit_sq)){
            if(++count>=limit)break;
        }
    }
    return count;
}
uint8_t st_reachable_count(const STGalaxy *g,uint8_t index,uint8_t tank){
#if defined(ST_CHALLENGE_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
    /* Count direct and both directed wormhole edges only once, using the
     * current Palm-correct rounded geometry. Keep the ROM path unchanged. */
#ifdef ST_CHALLENGE_LAB
    if(st_lab_reverse_wormholes() && index<ST_SYSTEMS){
#else
    if(g->scenario==ST_RULE_NETWORK && index<ST_SYSTEMS){
#endif
        uint8_t i,count=0u;
        for(i=0u;i<ST_SYSTEMS;i++)if(i!=index &&
           (st_is_wormhole_route(g,index,i) || st_within_travel_range(&g->systems[index],&g->systems[i],tank)))++count;
        return count;
    }
#endif
    return reachable_count_limit(g,index,tank,ST_SYSTEMS);
}
/* For integer dx, these are the maximum dy satisfying the original
 * squared-distance comparisons. Far-away worlds cost only an X check.
 * Tables replace two software multiplications per attempted pair. */
#if ST_CLOSE_DIST != 13 || ST_MIN_DIST != 6
#error Regenerate exact placement radius tables when changing distances
#endif
#if defined(__SDCC) && !defined(ST_PLACEMENT_REFERENCE) && !defined(ST_HEADROOM_REFERENCE) && !defined(ST_STARTUP_REFERENCE)
#define ST_FAST_PLACEMENT 1
#endif
#ifndef ST_FAST_PLACEMENT
static const uint8_t close_y[ST_CLOSE_DIST]={12,12,12,12,12,11,11,10,10,9,8,6,4};
static const uint8_t reject_y[ST_MIN_DIST+2]={7,6,6,6,5,4,3,0};
#endif
#if defined(ST_FAST_PLACEMENT) || !defined(__SDCC)
/* Low nibble: maximum close dy. High nibble: maximum reject dy + 1,
 * or zero when no dy can collide. Shared with the SM83 routine. */
const uint8_t st_placement_limits[ST_CLOSE_DIST]={0x8cu,0x7cu,0x7cu,0x7cu,0x6cu,0x5bu,0x4bu,0x1au,0x0au,0x09u,0x08u,0x06u,0x04u};
#endif
#ifndef __SDCC
/* Exhaustive reference verification of the tables, excluded from the ROM. */
uint8_t st_test_placement_limits(void){
    uint16_t dx,dy;
    for(dx=0;dx<ST_GALAXY_WIDTH;dx++){
        for(dy=0;dy<ST_GALAXY_HEIGHT;dy++){
            uint16_t sq=(uint16_t)(dx*dx+dy*dy);
            if((dx<ST_CLOSE_DIST && dy<=close_y[dx])!=(sq<ST_CLOSE_DIST*ST_CLOSE_DIST))return 0;
            if((dx<=ST_MIN_DIST+1 && dy<=reject_y[dx])!=(sq<=(ST_MIN_DIST+1)*(ST_MIN_DIST+1)))return 0;
            if((dx<ST_CLOSE_DIST && dy<=(st_placement_limits[dx]&15u))!=(sq<ST_CLOSE_DIST*ST_CLOSE_DIST))return 0;
            if((dx<ST_CLOSE_DIST && dy<(st_placement_limits[dx]>>4))!=(sq<=(ST_MIN_DIST+1)*(ST_MIN_DIST+1)))return 0;
        }
    }
    return 1;
}
#endif
/* Placement-only spatial index, not part of STGalaxy or the save schema.
 * A cell is 16x16; all worlds closer than 13 lie in the candidate's
 * intersecting cells. Use 8-bit indices and a sentinel, not pointers.
 * Padded rows: 112 heads + 120 links + 240 cached coordinates =
 * 472 bytes of temporary stack, no persistent WRAM.
 * Accepted planets are inserted once; failed tech/placement rolls never are.
 */
#define ST_CELL_COLS ((ST_GALAXY_WIDTH+15u)/16u)
#define ST_CELL_ROWS ((ST_GALAXY_HEIGHT+15u)/16u)
#if defined(ST_HEADROOM_REFERENCE) || defined(ST_STARTUP_REFERENCE)
#define ST_CELL_STRIDE ST_CELL_COLS
#else
#define ST_CELL_STRIDE 16u
#endif
#define ST_CELL_COUNT (ST_CELL_STRIDE*ST_CELL_ROWS)
#define ST_PLACEMENT_CLOSE 1u
#define ST_PLACEMENT_REJECT 2u
typedef struct {
#ifdef ST_FAST_PLACEMENT
    /* Two aligned pages: head/next in page P; x/y in page P+1.
     * Each 128-byte lane is addressed by setting/clearing bit 7 of L. */
    uint8_t head[128],next[128],x[128],y[128];
#else
    uint8_t head[ST_CELL_COUNT],next[ST_SYSTEMS];
#ifndef ST_STARTUP_REFERENCE
    /* Temporary compact coordinate cache avoids stride-28 multiplication
     * to inspect each candidate neighbor. Never part of a saved galaxy. */
    uint8_t x[ST_SYSTEMS],y[ST_SYSTEMS];
#endif
#endif
} STPlacementGrid;
#ifdef ST_FAST_PLACEMENT
typedef char st_placement_page_layout[(sizeof(STPlacementGrid)==512u && ST_CELL_COUNT<=128u && ST_SYSTEMS<=128u)?1:-1];

/* Scan one contiguous row of grid cells. Caller aligns the two scratch
 * pages; wx/wy are the candidate coordinates. Oldcall ABI, byte args at
 * SP+2..7, result in DE (0 far, 1 close, 2 collision). No bank changes,
 * no interrupt masking, no writes to the grid. A collision overrides
 * closeness in any row. Stack arguments count/close are private copies.
 * B/C keep candidate coordinates, H/L the current indexed lane, D/E
 * are scratch. Only one cell and one neighbor pointer need saving.
 */
uint16_t st_placement_row_fast(uint8_t page,uint8_t wx,uint8_t wy,uint8_t first,uint8_t count,uint8_t close) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld d,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld l,(hl)
        ld h,d
001$:
        push hl
        ld a,(hl)
        cp #120
        jr nc,009$
        ld l,a
        inc h
002$:
        ; X lane: reject obviously distant neighbors before Y lookup.
        ld a,(hl)
        sub b
        jr nc,003$
        cpl
        inc a
003$:
        cp #13
        jr nc,008$
        ld d,a
        set 7,l
        ld a,(hl)
        sub c
        jr nc,004$
        cpl
        inc a
004$:
        ld e,a
        push hl
        ld hl,#_st_placement_limits
        ld a,l
        add a,d
        ld l,a
        jr nc,005$
        inc h
005$:
        ld a,(hl)
        ld d,a
        and #0x0f
        cp e
        jr c,007$
        ld a,d
        swap a
        and #0x0f
        cp e
        jr c,006$
        jr z,006$
        ; Strict dy < reject limit. Discard both saved pointers.
        pop hl
        pop hl
        ld de,#2
        ret
006$:
        ; Two saved pointers (4 bytes) + original SP+7 = SP+11.
        ldhl sp,#11
        ld (hl),#1
007$:
        pop hl
008$:
        ; Next lane shares the neighbor index in the preceding page.
        set 7,l
        dec h
        ld a,(hl)
        cp #120
        jr nc,009$
        ld l,a
        inc h
        jr 002$
009$:
        pop hl
        inc l
        ld d,h
        ld e,l
        ldhl sp,#6
        dec (hl)
        jr z,010$
        ld h,d
        ld l,e
        jr 001$
010$:
        inc hl
        ld e,(hl)
        ld d,#0
        ret
    __endasm;
}
#endif
static uint8_t placement_cell(const STSystem *w){
    return (uint8_t)((w->y>>4)*ST_CELL_STRIDE+(w->x>>4));
}
/* The same 16x16 spatial index also accelerates the initial port search.
 * Rebuild after the location shuffle. Only cells intersecting a 14-unit
 * bounding square can contain direct routes. Palm Traveler.c uses the
 * stricter squared tank radius and does not count wormholes for the initial
 * port's three-neighbor rule. Retain a direct scan for synthetic maps. */
#if ST_GNAT_FUEL_TANK != 14
#error Regenerate exact starting radius table when changing Gnat range
#endif
static const uint8_t start_y[15]={14u,13u,13u,13u,13u,13u,12u,12u,11u,10u,9u,8u,7u,5u,0u};
/* The twelve named original quest destinations are reserved even before
 * randomized quest placement. One compact predicate is shared with campaign. */
uint8_t st_fixed_quest_world(uint8_t world){
    static const uint8_t bits[15]={65u,0u,66u,0u,1u,2u,4u,8u,8u,0u,4u,0u,0u,32u,64u};
    return world<ST_SYSTEMS && (bits[world>>3]&(1u<<(world&7u)))!=0u;
}
static uint8_t start_connected_scan(const STGalaxy *g,uint8_t index){
    const STSystem *a=&g->systems[index],*b=g->systems;
    uint8_t i,count=0u;
    for(i=0u;i<ST_SYSTEMS;i++,b++){
        uint8_t dx=coord_delta(a->x,b->x);
        if(i!=index && dx<=14u && coord_delta(a->y,b->y)<=start_y[dx] && ++count>=3u)
            return 1u;
    }
    return 0u;
}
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
#ifndef ST_STARTUP_REFERENCE
        grid->x[i]=w->x;grid->y[i]=w->y;
#endif
    }
    return 1u;
}
static uint8_t start_connected(const STGalaxy *g,const STPlacementGrid *grid,uint8_t index,uint8_t indexed){
    const STSystem *w=&g->systems[index];
    uint8_t x,y,row,count=0u,found;
    uint8_t minx,miny,maxx,maxy;
    if(!indexed)return start_connected_scan(g,index);
    minx=w->x>=14u?(uint8_t)((w->x-14u)>>4):0u;
    miny=w->y>=14u?(uint8_t)((w->y-14u)>>4):0u;
    maxx=(uint8_t)((w->x+14u)>>4);
    maxy=(uint8_t)((w->y+14u)>>4);
    if(maxx>=ST_CELL_COLS)maxx=ST_CELL_COLS-1u;
    if(maxy>=ST_CELL_ROWS)maxy=ST_CELL_ROWS-1u;
    row=(uint8_t)(miny*ST_CELL_STRIDE);
    for(y=miny;y<=maxy;y++,row+=ST_CELL_STRIDE){
        for(x=minx;x<=maxx;x++){
            uint8_t j=grid->head[row+x];
            while(j<ST_SYSTEMS){
                if(j!=index){
#ifdef ST_STARTUP_REFERENCE
                    const STSystem *other=&g->systems[j];
                    uint8_t dx=coord_delta(other->x,w->x);
                    if(dx<=14u && coord_delta(other->y,w->y)<=start_y[dx]){
#else
                    uint8_t dx=coord_delta(grid->x[j],w->x);
                    if(dx<=14u && coord_delta(grid->y[j],w->y)<=start_y[dx]){
#endif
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
    assert(found==start_connected_scan(g,index));
#endif
    return found;
}
static uint8_t find_start_fallback(STGalaxy *g){
    uint8_t i,chosen=ST_SYSTEMS;
    STPlacementGrid grid;
    uint8_t indexed=build_start_grid(g,&grid);
    uint16_t possibilities=0;
#ifdef ST_START_GRID_LEGACY
    indexed=0u; /* Diagnostic control: use original candidate scan. */
#endif
    for(i=0;i<ST_SYSTEMS;i++){
        const STWorldMarket *w=&g->systems[i].market;
        if(w->tech<1 || w->tech>=6 || st_fixed_quest_world(i))continue;
        /* Exact original starting ship range is Gnat fuel tank size 14. */
        if(!start_connected(g,&grid,i,indexed))continue;
        ++possibilities;
        if(st_random(g,possibilities)==0)chosen=i;
    }
    if(chosen==ST_SYSTEMS){
        /* Prefer a connected port of any tech level before accepting an
         * isolated world. Only consume a fallback draw when needed. */
        uint8_t candidate=(uint8_t)st_random(g,ST_SYSTEMS);
        for(i=0;i<ST_SYSTEMS;i++){
            if(!st_fixed_quest_world(candidate)){
                if(chosen==ST_SYSTEMS)chosen=candidate;
                if(start_connected(g,&grid,candidate,indexed))return candidate;
            }
            candidate=(uint8_t)((candidate+1u)%ST_SYSTEMS);
        }
    }
    return chosen;
}
uint8_t st_find_start(STGalaxy *g){
#if !defined(ST_STARTUP_REFERENCE) && !defined(ST_START_GRID_LEGACY)
    uint8_t attempt;
    /* Each proposal is uniform among all 120 worlds. Conditioning on
     * the original eligibility predicate is uniform among eligible worlds,
     * just like reservoir sampling. Usually 1-3 trials; a bounded
     * fallback retains behavior even for pathological synthetic maps. */
    for(attempt=0u;attempt<12u;attempt++){
        uint8_t i=(uint8_t)st_random(g,ST_SYSTEMS);
        uint8_t tech=g->systems[i].market.tech;
        if(tech>=1u && tech<6u && !st_fixed_quest_world(i) &&
           start_connected_scan(g,i))return i;
    }
#endif
    return find_start_fallback(g);
}
static uint8_t placement_check(const STGalaxy *g,const STPlacementGrid *grid,const STSystem *w){
    uint8_t y,row,close=0u;
#ifndef ST_FAST_PLACEMENT
    uint8_t x;
#endif
#ifndef ST_STARTUP_REFERENCE
    const uint8_t wx=w->x,wy=w->y;
    (void)g;
#endif
    uint8_t minx=w->x>=12u?(uint8_t)((w->x-12u)>>4):0u;
    uint8_t miny=w->y>=12u?(uint8_t)((w->y-12u)>>4):0u;
    uint8_t maxx=(uint8_t)((w->x+12u)>>4);
    uint8_t maxy=(uint8_t)((w->y+12u)>>4);
    if(maxx>=ST_CELL_COLS)maxx=ST_CELL_COLS-1u;
    if(maxy>=ST_CELL_ROWS)maxy=ST_CELL_ROWS-1u;
    row=(uint8_t)(miny*ST_CELL_STRIDE);
#ifdef ST_FAST_PLACEMENT
    {
        uint8_t page=(uint8_t)((uint16_t)grid>>8);
        uint8_t count=(uint8_t)(maxx-minx+1u);
        for(y=miny;y<=maxy;y++,row+=ST_CELL_STRIDE){
            close=(uint8_t)st_placement_row_fast(page,wx,wy,(uint8_t)(row+minx),count,close);
            if(close==ST_PLACEMENT_REJECT)return close;
        }
    }
#else
    for(y=miny;y<=maxy;y++,row+=ST_CELL_STRIDE){
        for(x=minx;x<=maxx;x++){
            uint8_t j=grid->head[row+x];
            while(j<ST_SYSTEMS){
#ifdef ST_STARTUP_REFERENCE
                const STSystem *previous=&g->systems[j];
                uint8_t dx=coord_delta(previous->x,w->x),dy;
                if(dx<ST_CLOSE_DIST){
                    dy=coord_delta(previous->y,w->y);
#else
                uint8_t dx=coord_delta(grid->x[j],wx),dy;
                if(dx<ST_CLOSE_DIST){
                    dy=coord_delta(grid->y[j],wy);
#endif
                    if(dx<=ST_MIN_DIST+1 && dy<=reject_y[dx])return ST_PLACEMENT_REJECT;
                    if(dy<=close_y[dx])close=ST_PLACEMENT_CLOSE;
                }
                j=grid->next[j];
            }
        }
    }
#endif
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
/* The old generator drew tech and government independently, discarded
 * incompatible pairs, and retried the entire planet placement. Accepted
 * pairs were uniformly distributed among the 81 legal combinations.
 * Sample that same conditional distribution directly: a legal coordinate
 * need never be discarded because of an unrelated market draw.
 * A given seed may now yield a different map; saved maps remain complete
 * snapshots. Placement radii, wormholes, stock and price rules are unchanged.
 * High five bits = government, low three bits = tech.
 */
#if ST_POLITICS != 17 || ST_TECH_LEVELS != 8
#error Regenerate valid_market_pairs if the market table dimensions change
#endif
#if !defined(__SDCC) || !defined(ST_GENERATION_REFERENCE)
static const uint8_t valid_market_pairs[81]={
    0x00u,0x01u,0x02u,0x03u,0x04u,0x05u,0x0cu,0x0du,0x0eu,0x0fu,0x11u,0x12u,
    0x13u,0x14u,0x15u,0x19u,0x1au,0x1bu,0x1cu,0x1du,0x1eu,0x24u,0x25u,0x26u,
    0x27u,0x2eu,0x2fu,0x33u,0x34u,0x35u,0x36u,0x37u,0x38u,0x39u,0x3au,0x3bu,
    0x3cu,0x3du,0x3eu,0x3fu,0x44u,0x45u,0x46u,0x47u,0x48u,0x49u,0x4au,0x4bu,
    0x52u,0x53u,0x54u,0x55u,0x56u,0x57u,0x58u,0x59u,0x5au,0x5bu,0x5cu,0x5du,
    0x60u,0x61u,0x62u,0x63u,0x68u,0x69u,0x6au,0x6bu,0x6cu,0x6du,0x70u,0x71u,
    0x7cu,0x7du,0x7eu,0x7fu,0x80u,0x81u,0x82u,0x83u,0x84u,
};
#endif
#ifndef __SDCC
/* Compare each legal pair exactly once with the authoritative Palm table. */
uint8_t st_test_market_pairs(void){
    uint8_t p,t,i,expected,seen;
    for(p=0;p<ST_POLITICS;p++){
        for(t=0;t<ST_TECH_LEVELS;t++){
            expected=t>=st_politics[p].min_tech && t<=st_politics[p].max_tech;
            seen=0u;
            for(i=0;i<sizeof(valid_market_pairs);i++)
                if(valid_market_pairs[i]==(uint8_t)((p<<3)|t))++seen;
            if(seen!=expected)return 0u;
        }
    }
    for(i=0;i<sizeof(valid_market_pairs);i++)
        if((valid_market_pairs[i]>>3)>=ST_POLITICS)return 0u;
    return 1u;
}
#endif
uint8_t st_generate_galaxy(STGalaxy *g, uint32_t seed, uint8_t difficulty){
    uint8_t index=0,i,j;
#ifdef ST_HEADROOM_REFERENCE
    uint32_t tries=0;
#else
    uint16_t tries=0;
    uint8_t epochs=0u,next_progress=
#ifdef ST_STOCK_KERNEL_REFERENCE
        10u;
#else
        30u;
#endif
#endif
#ifdef ST_FAST_PLACEMENT
    /* Up to 255 bytes padding; lifetime is this startup call only.
     * The stack remains in normal WRAM bank 1 throughout. */
    uint8_t grid_storage[sizeof(STPlacementGrid)+255u];
    STPlacementGrid *grid=(STPlacementGrid *)(((uint16_t)grid_storage+255u)&0xff00u);
#else
    STPlacementGrid grid_storage;
    STPlacementGrid *grid=&grid_storage;
#endif
    STSystem *w=g->systems;
#if defined(__SDCC) && !defined(ST_RNG_LEGACY) && !defined(ST_RNG_C_REFERENCE) && !defined(ST_STARTUP_REFERENCE)
    uint8_t *rng=(uint8_t *)&g->rng_state;
#endif
    if(difficulty>=ST_DIFFICULTIES)return 0;
    memset(g,0,sizeof(*g));
    memset(grid->head,ST_SYSTEMS,sizeof(grid->head));
    g->rng_state=seed ? seed : 0x6d2b79f5UL;
    while(index<ST_SYSTEMS) {
        uint8_t cell;
#ifdef ST_HEADROOM_REFERENCE
        ++tries;
        if(tries>250000UL)return 0;
        if((tries & 0x1fffUL)==0u)galaxy_progress(index,tries);
#else
        /* Exactly 250,000 attempts allowed, in four 62,500-attempt
         * epochs. Ordinary candidates avoid 32-bit arithmetic. */
        if(tries==62500u){
            tries=0u;
            if(++epochs==4u)return 0;
        }
        ++tries;
        if((tries&0x1fffu)==0u)galaxy_progress(index,tries);
#endif
        if(index<ST_WORMHOLES) {
            int16_t x=((ST_CLOSE_DIST>>1)-(int16_t)GENERATION_ROLL(rng,g,ST_CLOSE_DIST)) +
                ((ST_GALAXY_WIDTH*(1+2*(index%3)))/6);
            int16_t y=((ST_CLOSE_DIST>>1)-(int16_t)GENERATION_ROLL(rng,g,ST_CLOSE_DIST)) +
                ((ST_GALAXY_HEIGHT*(index<3?1:3))/4);
            w->x=(uint8_t)x;w->y=(uint8_t)y;
            g->wormholes[index]=index;
        }else{
            w->x=(uint8_t)(1+GENERATION_ROLL(rng,g,ST_GALAXY_WIDTH-2));
            w->y=(uint8_t)(1+GENERATION_ROLL(rng,g,ST_GALAXY_HEIGHT-2));
            {
                uint8_t verdict=placement_check(g,grid,w);
#ifndef __SDCC
                assert(verdict==placement_reference(g,w,index));
#endif
                if(verdict!=ST_PLACEMENT_CLOSE)continue;
            }
        }
#ifdef ST_GENERATION_REFERENCE
        w->market.tech=(uint8_t)GENERATION_ROLL(rng,g,ST_TECH_LEVELS);
        w->market.politics=(uint8_t)GENERATION_ROLL(rng,g,ST_POLITICS);
        if(w->market.tech<st_politics[w->market.politics].min_tech ||
           w->market.tech>st_politics[w->market.politics].max_tech)
            continue;
#else
        {
            uint8_t pair=valid_market_pairs[(uint8_t)GENERATION_ROLL(rng,g,sizeof(valid_market_pairs))];
            w->market.tech=pair&7u;
            w->market.politics=pair>>3;
        }
#endif
        w->market.resource=(GENERATION_ROLL(rng,g,5)>=3u)
             ? (uint8_t)(1+GENERATION_ROLL(rng,g,12)) : 0;
        w->market.size=(uint8_t)GENERATION_ROLL(rng,g,5);
        w->market.status=(GENERATION_ROLL(rng,g,100)<15u)
             ? (uint8_t)(1+GENERATION_ROLL(rng,g,7)) : 0;
        init_stock(g,w,difficulty,1u);
        cell=placement_cell(w);
        grid->next[index]=grid->head[cell];
        grid->head[cell]=index;
#ifndef ST_STARTUP_REFERENCE
        grid->x[index]=w->x;grid->y[index]=w->y;
#endif
        ++index;++w;
#ifdef ST_HEADROOM_REFERENCE
#ifdef ST_STOCK_KERNEL_REFERENCE
        if((index % 10u)==0u)galaxy_progress(index,tries);
#else
        if(index==30u || index==60u || index==90u || index==120u)
            galaxy_progress(index,tries);
#endif
#else
        if(index==next_progress){
            galaxy_progress(index,tries);
#ifdef ST_STOCK_KERNEL_REFERENCE
            next_progress+=10u;
#else
            next_progress+=30u;
#endif
        }
#endif
    }
    /* Shuffle only locations, avoiding wormhole endpoints as partners.
     * The placement links are dead; reuse next[] as an inverse wormhole
     * index. Swap compact cached coordinates, then copy back sequentially.
     * This preserves every draw, accepted swap and final wormhole index. */
#if defined(ST_STARTUP_REFERENCE) || defined(ST_HEADROOM_REFERENCE)
    for(i=0;i<ST_SYSTEMS;i++){
        uint8_t wormhole_i=0;
        uint8_t wx,wy;
        for(j=0;j<ST_WORMHOLES;j++) if(g->wormholes[j]==i)wormhole_i=1;
        j=(uint8_t)GENERATION_ROLL(rng,g,ST_SYSTEMS);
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
#else
    memset(grid->next,ST_WORMHOLES,sizeof(grid->next));
    for(i=0;i<ST_WORMHOLES;i++)grid->next[g->wormholes[i]]=i;
    for(i=0;i<ST_SYSTEMS;i++){
        uint8_t x,y,wh;
        j=(uint8_t)GENERATION_ROLL(rng,g,ST_SYSTEMS);
        if(grid->next[j]<ST_WORMHOLES)continue;
        x=grid->x[i];y=grid->y[i];
        grid->x[i]=grid->x[j];grid->y[i]=grid->y[j];
        grid->x[j]=x;grid->y[j]=y;
        wh=grid->next[i];
        if(wh<ST_WORMHOLES){
            grid->next[i]=ST_WORMHOLES;grid->next[j]=wh;
            g->wormholes[wh]=j;
        }
    }
    w=g->systems;
    for(i=0;i<ST_SYSTEMS;i++,w++){
        w->x=grid->x[i];w->y=grid->y[i];
    }
#endif
    for(i=0;i<ST_WORMHOLES;i++){
        uint8_t other=(uint8_t)GENERATION_ROLL(rng,g,ST_WORMHOLES);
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
            init_stock(g,s,difficulty,0u);
        } else {
            for(j=0;j<ST_GOODS;j++){
                int16_t newqty,plus,minus;
                if(!allowed(&s->market,j)){s->stock[j]=0;continue;}
                plus=(int16_t)st_random(g,5);
                minus=(int16_t)st_random(g,5);
                newqty=(int16_t)s->stock[j]+plus-minus;
                s->stock[j]=(uint16_t)(newqty<0?0:newqty);
            }
        }
    }
}
