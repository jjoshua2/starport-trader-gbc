/* CPU-only chart preparation in foreground idle slices. Bank 5 is
 * private scratch; bank 4's ordinary cache is sealed only after all
 * rows are complete. Input before completion uses the existing path.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 20
#include <stddef.h>
#include <string.h>
#include <gb/gb.h>
#include <gb/cgb.h>
#include "local_chart_prepare.h"
#include "local_chart_raster.h"
#include "local_chart_markers.h"
#ifdef ST_LOCAL_PACKED_CACHE
#include "local_chart_pack.h"
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
#define ST_WRAM_COPY_BANK 5
/* Independently native-tested optional four-byte ferry (#339). */
#define ST_WRAM_COPY_BATCH4
#define ST_WRAM_COPY_CHUNK prep_chunk
#include "wram_copy.h"
typedef struct {
    uint8_t key[ST_LOCAL_CACHE_KEY_BYTES],radius,n,arrows,count,world,pass,index,side,row,scan;
#ifdef ST_LOCAL_PACKED_CACHE
    uint8_t next_tile;
#endif
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    uint8_t marker_count;
#endif
} Meta;
typedef struct {
    Meta meta;
    STLocalPoint points[ST_SYSTEMS],arrow[ST_RASTER_ARROW_MAX];
    STLocalLabel labels[ST_RASTER_LABEL_MAX];
    uint8_t ring[ST_RASTER_RING_MAX];
    STLocalStrip strip;
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
    uint8_t marker_lines[ST_LOCAL_HEIGHT];
#endif
} Plan;
typedef char plan_fits[(sizeof(Plan)<=4096u)?1:-1];
enum {PREP_INIT,PREP_RANGE,PREP_ARROW,PREP_RING,PREP_PROJECT,PREP_LABEL,
      PREP_BASE,PREP_ARROWS,PREP_POINTS,PREP_TEXT,PREP_PUBLISH
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
      ,PREP_MARKERS_INIT,PREP_MARKERS
#endif
};
uint8_t st_local_precache_phase;
#define phase st_local_precache_phase
static void prep_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore){
    while(size){
        uint16_t n=size>128u?128u:size,addr=(uint16_t)live;
        if(addr<0xd000u && 0xd000u-addr<n)n=0xd000u-addr;
        prep_chunk(live,(uint8_t *)(0xd000u+offset),n,restore);
        size-=n;offset+=n;live+=n;
    }
}
#define LOAD(field,buf,size) prep_copy((uint8_t *)(buf),offsetof(Plan,field),(size),1u)
#define STORE(field,buf,size) prep_copy((uint8_t *)(buf),offsetof(Plan,field),(size),0u)
#define LOAD_RANGE(field,buf,start,n) prep_copy((uint8_t *)(buf),offsetof(Plan,field)+(uint16_t)(start)*sizeof(*(buf)),(uint16_t)(n)*sizeof(*(buf)),1u)
/* Transfer only complete affected tile spans. Original tile offsets
 * are retained so the shared renderer can address the strip normally. */
static void prep_span(STLocalStrip *strip,uint8_t first,uint8_t end,uint8_t restore){
    uint8_t n=end-first;
    if(!n)return;
    prep_copy(strip->pixels+(uint16_t)first*16u,
        offsetof(Plan,strip)+(uint16_t)first*16u,(uint16_t)n*16u,restore);
    prep_copy(strip->used+first,offsetof(Plan,strip)+offsetof(STLocalStrip,used)+first,n,restore);
}
void st_local_precache_reset(void) ST_GAME_BANKED {phase=PREP_INIT;}
/* Only the current planet, fuel/raster scale, disclosed quest list and
 * normalized tracked destination can change while landed. Coordinates,
 * tech hues and directed wormholes change only at lifecycle/flight
 * boundaries. The full reachable bitset is still compared on render. */
static void context(const STGame *g,uint8_t tracked,uint8_t *key){
    uint8_t i;
    memset(key,0,ST_LOCAL_CACHE_KEY_BYTES);
    key[0]=g->current;key[1]=g->fuel;
    key[2]=st_game_fuel_tanks(g)<=14u?3u:2u;
    key[3]=ST_SYSTEMS;
    key[4]=st_map_quest_targets(g,key+5u+ST_MAP_REACHABLE_BYTES);
    for(i=0u;i<key[4];i++)
        if(key[5u+ST_MAP_REACHABLE_BYTES+i]==tracked)key[3]=tracked;
}
void st_local_precache_validate(const STGame *g,uint8_t tracked) ST_GAME_BANKED {
    uint8_t key[ST_LOCAL_CACHE_KEY_BYTES],stored[ST_LOCAL_CACHE_KEY_BYTES];
    uint8_t ready=st_local_cache_ready();
    if(!ready && phase==PREP_INIT)return;
    context(g,tracked,key);
    if(ready)st_local_cache_copy(stored,ST_LOCAL_CACHE_KEY_OFFSET,sizeof(stored),1u);
    else prep_copy(stored,offsetof(Plan,meta),sizeof(stored),1u);
    if(memcmp(key,stored,5u) ||
       memcmp(key+5u+ST_MAP_REACHABLE_BYTES,stored+5u+ST_MAP_REACHABLE_BYTES,ST_MAP_QUEST_MAX))
        st_local_cache_reset();
}
#ifdef ST_LOCAL_PARTIAL_ENABLED
/* No new idle checkpoints: Meta already records the completed row
 * prefix, and the geometry remains in bank 5 until the plan seals.
 * Consume only a fully prepared geometry plan, with the same exact
 * context comparison as the ordinary cache. Never authorize the
 * incomplete current strip or a partially admitted OAM prefix. */
uint8_t st_local_precache_take_plan(uint8_t *key,STLocalPoint *points,uint8_t *n,
    STLocalPoint *arrow,uint8_t *arrows,STLocalLabel *labels,uint8_t *count,
    uint8_t *ring) ST_GAME_BANKED {
    Meta m;
    if(phase<PREP_BASE){phase=PREP_INIT;return 0u;}
    LOAD(meta,&m,sizeof(m));
    /* The synchronous renderer now owns this attempt; the idle worker
     * must never resume the old phase if its cold draw seals the cache. */
    phase=PREP_INIT;
    if(memcmp(m.key,key,5u) ||
       memcmp(m.key+5u+ST_MAP_REACHABLE_BYTES,key+5u+ST_MAP_REACHABLE_BYTES,ST_MAP_QUEST_MAX) ||
       m.n>ST_SYSTEMS || m.arrows>ST_RASTER_ARROW_MAX ||
       m.count>ST_RASTER_LABEL_MAX || m.radius>=ST_RASTER_RING_MAX ||
       m.row>ST_RASTER_ROWS)return 0u;
    LOAD(points,points,(uint16_t)m.n*sizeof(STLocalPoint));
    LOAD(arrow,arrow,(uint16_t)m.arrows*sizeof(STLocalPoint));
    LOAD(labels,labels,(uint16_t)m.count*sizeof(STLocalLabel));
    LOAD(ring,ring,m.radius+1u);
    *n=m.n;*arrows=m.arrows;*count=m.count;
    memcpy(key,m.key,sizeof(m.key));
    return m.row+1u;
}
#endif
/* Separate entry and end symbols for emulator-only cycle measurements. */
void st_local_precache_slice_end(void){__asm nop __endasm;}
static uint8_t batch(uint8_t index,uint8_t count,uint8_t limit){
    uint8_t left=count-index;
    return left<limit?left:limit;
}
void st_local_precache_work(const STGame *g,uint8_t tracked){
    Meta m;
    STLocalPoint points[ST_SYSTEMS],arrow[ST_RASTER_ARROW_MAX];
    STLocalLabel labels[ST_RASTER_LABEL_MAX];
    uint8_t ring[ST_RASTER_RING_MAX],i,old_count,stop,added,n,first,end,top;
    STLocalStrip strip;
    const STSystem *home=&g->galaxy.systems[g->current];
    if(phase==PREP_INIT){
        memset(&m,0,sizeof(m));
        context(g,tracked,m.key);
        m.radius=g->fuel>20u?40u:(uint8_t)(m.key[2]*g->fuel);
        if(m.radius>42u)m.radius=42u;
        phase=PREP_RANGE;
    }else{
        LOAD(meta,&m,sizeof(m));
        switch(phase){
        case PREP_RANGE:
            /* Same reachability rules as the synchronous bitset,
             * including directed wormholes; at most 12 worlds per tick. */
            stop=m.world+batch(m.world,ST_SYSTEMS,12u);
            for(i=m.world;i<stop;i++)
                if(st_map_is_reachable(g,i))m.key[5u+(i>>3u)]|=1u<<(i&7u);
            m.world=stop;
            if(stop==ST_SYSTEMS){m.world=0u;phase=PREP_ARROW;}
            break;
        case PREP_ARROW:
            if(m.key[3]!=ST_SYSTEMS){
                memset(arrow,0,sizeof(arrow));
                m.arrows=st_local_raster_arrow(home,&g->galaxy.systems[m.key[3]],arrow,m.key[2],m.radius);
                STORE(arrow,arrow,(uint16_t)m.arrows*sizeof(STLocalPoint));
            }
            m.index=0u;m.side=m.radius;phase=PREP_RING;
            break;
        case PREP_RING:
            n=batch(m.index,m.radius+1u,8u);
            stop=m.index+n;
            m.side=st_local_raster_ring_slice(ring,m.radius,m.side,m.index,stop);
            prep_copy(ring,offsetof(Plan,ring)+m.index,n,0u);
            m.index=stop;
            if(stop==m.radius+1u){m.index=m.side=0u;phase=PREP_PROJECT;}
            break;
        case PREP_PROJECT:
            stop=m.world+batch(m.world,ST_SYSTEMS,12u);
            added=st_local_raster_project(g,points,m.world,stop,m.key+5u,
                m.key+5u+ST_MAP_REACHABLE_BYTES,m.key[4],m.key[2],m.key[3]);
            prep_copy((uint8_t *)points,offsetof(Plan,points)+(uint16_t)m.n*sizeof(STLocalPoint),
                (uint16_t)added*sizeof(STLocalPoint),0u);
            m.n+=added;m.world=stop;
            if(stop==ST_SYSTEMS)phase=PREP_LABEL;
            break;
        case PREP_LABEL:
            LOAD(points,points,(uint16_t)m.n*sizeof(STLocalPoint));
            LOAD(arrow,arrow,(uint16_t)m.arrows*sizeof(STLocalPoint));
            LOAD(labels,labels,(uint16_t)m.count*sizeof(STLocalLabel));
            old_count=m.count;
            if(st_local_raster_label_next(points,m.n,arrow,m.arrows,labels,&m.count,&m.pass,&m.index,&m.side)){
                m.index=0u;phase=PREP_BASE;
            }
            if(m.count!=old_count)
                prep_copy((uint8_t *)&labels[old_count],offsetof(Plan,labels)+(uint16_t)old_count*sizeof(STLocalLabel),
                    sizeof(STLocalLabel),0u);
            break;
        case PREP_BASE:
            /* Regenerate the deterministic base, storing only six
             * tiles per controller interval to reserve loop time. */
            LOAD(ring,ring,m.radius+1u);
            st_local_raster_base(&strip,m.row,m.radius,ring);
            stop=m.index+6u;
            prep_span(&strip,m.index,stop,0u);
            m.index=stop;
            if(stop==ST_RASTER_COLS){m.index=0u;phase=m.arrows?PREP_ARROWS:PREP_POINTS;}
            break;
        case PREP_ARROWS:
            n=batch(m.index,m.arrows,8u);
            LOAD_RANGE(arrow,arrow,m.index,n);
            first=ST_RASTER_COLS;end=0u;
            for(i=0u;i<n;i++)
                if((uint8_t)(arrow[i].y-(m.row<<3u))<8u && arrow[i].x<ST_LOCAL_WIDTH){
                    uint8_t tile=arrow[i].x>>3u;
                    if(tile<first)first=tile;
                    if(tile>=end)end=tile+1u;
                }
            if(first<end){
                prep_span(&strip,first,end,1u);
                st_local_raster_arrows(&strip,m.row,arrow,n);
                prep_span(&strip,first,end,0u);
            }
            m.index+=n;
            if(m.index==m.arrows){m.index=0u;phase=PREP_POINTS;}
            break;
        case PREP_POINTS:
            n=batch(m.index,m.n,12u);
            LOAD_RANGE(points,points,m.index,n);
            top=m.row<<3u;
            /* At most one intersecting primitive (three tiles).
             * Skip off-strip entries, preserving world draw order. */
            for(i=0u;i<n;i++){
                const STLocalPoint *p=&points[i];
                uint8_t reach=(p->kind&4u)?((p->kind&8u)?5u:4u):
                    ((p->kind&3u)>1u?1u:0u);
                if((uint8_t)(p->y+reach)<top || p->y>=top+8u+reach)continue;
                first=p->x>=reach?(p->x-reach)>>3u:0u;
                end=(p->x+reach)>>3u;
                if(end>=ST_RASTER_COLS)end=ST_RASTER_COLS-1u;
                ++end;
                prep_span(&strip,first,end,1u);
                st_local_raster_points(&strip,m.row,p,1u);
                prep_span(&strip,first,end,0u);
                ++i;
                break;
            }
            m.index+=i;
            if(m.index==m.n){m.index=m.scan=0u;phase=m.count?PREP_TEXT:PREP_PUBLISH;}
            break;
        case PREP_TEXT:
            n=batch(m.index,m.count,4u);
            LOAD_RANGE(labels,labels,m.index,n);
            top=m.row<<3u;
            for(i=0u;i<n;i++){
                const STLocalLabel *l=&labels[i];
                uint8_t lo,hi;
                if(l->y+7u<=top || l->y>=top+8u)continue;
                /* Packed font padding is zero; the exact width bounds
                 * all changed tiles. Wide names use one scanline per
                 * slice to bound transfer + shift/merge work. */
                lo=l->y>top?l->y-top:0u;
                if(m.scan>lo)lo=m.scan;
                hi=l->y+7u-top;
                if(hi>8u)hi=8u;
                first=l->x>>3u;
                end=((l->x+l->width-1u)>>3u)+1u;
                stop=lo+(end-first>=4u?1u:2u);
                if(stop>hi)stop=hi;
                prep_span(&strip,first,end,1u);
                st_local_raster_label_rows(&strip,m.row,l,lo,stop);
                prep_span(&strip,first,end,0u);
                if(stop==hi){m.scan=0u;++i;}
                else m.scan=stop;
                break;
            }
            m.index+=i;
            if(m.index==m.count){m.index=0u;phase=PREP_PUBLISH;}
            break;
        case PREP_PUBLISH:
            /* Publish at most six tiles of the completed CPU strip to
             * cache RAM, not VRAM. No partial cache is ever valid. */
            n=batch(m.index,ST_RASTER_COLS,6u);
            prep_copy(strip.pixels,offsetof(Plan,strip)+(uint16_t)m.index*16u,(uint16_t)n*16u,1u);
            prep_copy(strip.used,offsetof(Plan,strip)+offsetof(STLocalStrip,used)+m.index,n,1u);
            stop=(uint8_t)(m.row*ST_RASTER_COLS+m.index);
#ifdef ST_LOCAL_PACKED_CACHE
            {
                uint8_t packed=st_local_pack_tiles(strip.pixels,strip.used,n,m.row,m.next_tile);
                if(packed)st_local_cache_copy(strip.pixels,(uint16_t)m.next_tile<<4u,(uint16_t)packed<<4u,0u);
                m.next_tile+=packed;
            }
#else
            for(i=0u;i<n;i++)strip.used[i]=strip.used[i]?(uint8_t)(stop+i):ST_RASTER_COLS*ST_RASTER_ROWS;
            st_local_cache_copy(strip.pixels,(uint16_t)stop<<4u,(uint16_t)n*16u,0u);
#endif
            st_local_cache_copy(strip.used,ST_LOCAL_CACHE_TILE_BYTES+stop,n,0u);
            m.index+=n;
            if(m.index==ST_RASTER_COLS){
                m.index=0u;++m.row;
                if(m.row==ST_RASTER_ROWS){
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
                    phase=PREP_MARKERS_INIT;
#else
                    ST_LOCAL_SEAL(m.key,m.next_tile);
                    phase=PREP_INIT;
                    return;
#endif
                }else phase=PREP_BASE;
            }
            break;
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
        case PREP_MARKERS_INIT:
            memset(strip.pixels,0,ST_LOCAL_HEIGHT);
            STORE(marker_lines,strip.pixels,ST_LOCAL_HEIGHT);
            m.marker_count=m.pass=m.index=0u;
            phase=PREP_MARKERS;
            break;
        case PREP_MARKERS:
            /* Scan at most 12 entries, admit at most one. Only the
             * intersecting eight scanline counters cross bank 5. */
            n=batch(m.index,m.n,12u);
            LOAD_RANGE(points,points,m.index,n);
            for(i=0u;i<n;i++){
                const STLocalPoint *p=&points[i];
                uint8_t home=(uint8_t)(p->world==g->current);
                uint8_t near=(uint8_t)((p->kind&3u)==2u),y;
                uint8_t record[4],lines[8];
                if((home?0u:near?1u:2u)!=m.pass ||
                   p->x<4u || p->x>=ST_LOCAL_WIDTH-4u ||
                   p->y<4u || p->y>=ST_LOCAL_HEIGHT-4u)continue;
                y=p->y-4u;
                prep_copy(lines,offsetof(Plan,marker_lines)+y,8u,1u);
                if(st_local_marker_record(g,p,m.pass,lines,record)){
                    prep_copy(lines,offsetof(Plan,marker_lines)+y,8u,0u);
                    st_local_marker_copy(record,1u+(uint16_t)m.marker_count*4u,4u,0u);
                    ++m.marker_count;
                }
                ++i;
                break;
            }
            m.index+=i;
            if(m.index==m.n){m.index=0u;++m.pass;}
            if(m.marker_count==39u || m.pass==3u){
                st_local_marker_copy(&m.marker_count,0u,1u,0u);
                /* A key is never valid while only the raster is ready. */
                ST_LOCAL_SEAL(m.key,m.next_tile);
                phase=PREP_INIT;
                return;
            }
            break;
#endif
        default:phase=PREP_INIT;return;
        }
    }
    STORE(meta,&m,sizeof(m));
}
void st_local_precache_tick(const STGame *g,uint8_t tracked,uint8_t arriving) ST_GAME_BANKED {
    uint8_t line;
    if(st_local_cache_ready())return;
    /* Only init/range steps run during arrival. Input, audio and
     * visible scene work have already been serviced. VBlank or
     * visible lines 0..8 leave >=135 scanlines (~61,560 cycles)
     * until the next VBlank. Skip busy frames; do not wait.
     * Native acceptance also requires <60,000 worker cycles and
     * no missed main-loop audio/controller ticks. */
    if(arriving && phase>PREP_RANGE)return;
    if(!(LCDC_REG&0x80u))return;
    line=LY_REG;
    if(line>=9u && line<144u)return;
    st_local_precache_work(g,tracked);
    st_local_precache_slice_end();
#if defined(ST_LOCAL_PRECACHE_MULTISLICE) && defined(ST_ALWAYS_DOUBLE_SPEED)
    /* Experimental same-clock A/B: native CGB double speed supplies
     * 912 CPU clocks per visible scanline instead of 456. Keep the
     * original first-slice gate, original work units and publication
     * order. At most two additional units may start before line 64:
     * 80 lines leave 72,960 CPU clocks, above the existing measured
     * 60,000-clock single-unit ceiling, with margin for loop/IRQ
     * overhead. Never start a new unit in a later VBlank, and never
     * expand the committed-arrival workload. The native benchmark
     * must independently verify the complete audio/input tick gap.
     * No extra WRAM, speculative gameplay writes, or busy waiting. */
    if(!arriving){
        uint8_t extra=2u;
        while(extra-- && !st_local_cache_ready()){
            uint8_t next=LY_REG;
            if(next>=64u && (next<144u || line<144u || next<line))break;
            line=next;
            st_local_precache_work(g,tracked);
            st_local_precache_slice_end();
        }
    }
#endif
}
#endif
