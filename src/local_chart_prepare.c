/* CPU-only chart preparation in foreground idle slices. Bank 5 is
 * private scratch; bank 4's ordinary cache is sealed only after all
 * rows are complete. Input before completion uses the existing path.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 20
#include <stddef.h>
#include <string.h>
#include "local_chart_prepare.h"
#include "local_chart_raster.h"
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
#define ST_WRAM_COPY_BANK 5
#define ST_WRAM_COPY_CHUNK prep_chunk
#include "wram_copy.h"
typedef struct {
    uint8_t key[ST_LOCAL_CACHE_KEY_BYTES],radius,n,arrows,count,world,pass,index,row;
} Meta;
typedef struct {
    Meta meta;
    STLocalPoint points[ST_SYSTEMS],arrow[ST_RASTER_ARROW_MAX];
    STLocalLabel labels[ST_RASTER_LABEL_MAX];
    uint8_t ring[ST_RASTER_RING_MAX];
} Plan;
typedef char plan_fits[(sizeof(Plan)<=4096u)?1:-1];
static uint8_t phase;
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
void st_local_precache_reset(void) ST_GAME_BANKED {phase=0u;}
/* Separate entry and end symbols for emulator-only cycle measurements. */
void st_local_precache_slice_end(void){__asm nop __endasm;}
void st_local_precache_work(const STGame *g,uint8_t tracked){
    Meta m;
    STLocalPoint points[ST_SYSTEMS],arrow[ST_RASTER_ARROW_MAX];
    STLocalLabel labels[ST_RASTER_LABEL_MAX];
    uint8_t ring[ST_RASTER_RING_MAX],i,old_count,stop,added;
    STLocalStrip strip;
    const STSystem *home=&g->galaxy.systems[g->current];
    if(!phase){
        memset(&m,0,sizeof(m));
        m.key[0]=g->current;m.key[1]=g->fuel;
        m.key[2]=st_game_fuel_tanks(g)<=14u?3u:2u;
        m.key[3]=ST_SYSTEMS;
        m.key[4]=st_map_quest_targets(g,m.key+5u+ST_MAP_REACHABLE_BYTES);
        for(i=0u;i<m.key[4];i++)
            if(m.key[5u+ST_MAP_REACHABLE_BYTES+i]==tracked)m.key[3]=tracked;
        st_map_reachable_set(g,m.key+5u);
        m.radius=g->fuel>20u?40u:(uint8_t)(m.key[2]*g->fuel);
        if(m.radius>42u)m.radius=42u;
        memset(arrow,0,sizeof(arrow));
        if(m.key[3]!=ST_SYSTEMS)
            m.arrows=st_local_raster_arrow(home,&g->galaxy.systems[tracked],arrow,m.key[2],m.radius);
        STORE(arrow,arrow,(uint16_t)m.arrows*sizeof(STLocalPoint));
        st_local_raster_ring(ring,m.radius);
        STORE(ring,ring,m.radius+1u);
        phase=1u;
    }else{
        LOAD(meta,&m,sizeof(m));
        if(phase==1u){
            stop=m.world+12u;
            if(stop>ST_SYSTEMS)stop=ST_SYSTEMS;
            added=st_local_raster_project(g,points,m.world,stop,m.key+5u,
                m.key+5u+ST_MAP_REACHABLE_BYTES,m.key[4],m.key[2],m.key[3]);
            prep_copy((uint8_t *)points,offsetof(Plan,points)+(uint16_t)m.n*sizeof(STLocalPoint),
                (uint16_t)added*sizeof(STLocalPoint),0u);
            m.n+=added;m.world=stop;
            if(stop==ST_SYSTEMS)phase=2u;
        }else{
            LOAD(points,points,(uint16_t)m.n*sizeof(STLocalPoint));
            LOAD(arrow,arrow,(uint16_t)m.arrows*sizeof(STLocalPoint));
            LOAD(labels,labels,(uint16_t)m.count*sizeof(STLocalLabel));
            if(phase==2u){
                old_count=m.count;
                if(st_local_raster_label_next(points,m.n,arrow,m.arrows,labels,&m.count,&m.pass,&m.index))
                    phase=3u;
                if(m.count!=old_count)
                    prep_copy((uint8_t *)&labels[old_count],offsetof(Plan,labels)+(uint16_t)old_count*sizeof(STLocalLabel),
                        sizeof(STLocalLabel),0u);
            }else{
                uint8_t base=(uint8_t)(m.row*ST_RASTER_COLS);
                LOAD(ring,ring,m.radius+1u);
                st_local_raster_strip(&strip,m.row,m.radius,ring,points,m.n,arrow,m.arrows,labels,m.count);
                for(i=0u;i<ST_RASTER_COLS;i++)strip.used[i]=strip.used[i]?(uint8_t)(base+i):
                    ST_RASTER_COLS*ST_RASTER_ROWS;
                st_local_cache_copy(strip.pixels,(uint16_t)base<<4u,sizeof(strip.pixels),0u);
                st_local_cache_copy(strip.used,ST_LOCAL_CACHE_TILE_BYTES+base,ST_RASTER_COLS,0u);
                ++m.row;
                if(m.row==ST_RASTER_ROWS){
                    st_local_cache_seal(m.key);
                    phase=0u;
                    return;
                }
            }
        }
    }
    STORE(meta,&m,sizeof(m));
}
void st_local_precache_tick(const STGame *g,uint8_t tracked) ST_GAME_BANKED {
    if(st_local_cache_ready())return;
    st_local_precache_work(g,tracked);
    st_local_precache_slice_end();
}
#endif
