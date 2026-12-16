/* Native, nonblocking art accents. No updates to the game, save or RNG.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef ST_TRADE_DIALOG_BANK63
#pragma bank 63
#else
#pragma bank 20
#endif
#include <gb/gb.h>
#include <string.h>
#include <gb/cgb.h>
#include "menu_motion.h"
#include "main_screen.h"
#include "cinematic.h"
#include "campaign.h"
#include "save_codec.h"
#include "map_projection.h"
#include "ui_colors.h"

enum { IDLE, RECEIPT, RECORD, PRINT, FINISHED };
enum { DOT, STAR, FLARE, LAMP, DROP, COG_A, COG_B, ARC_A, ARC_B, ROLL, CLOCK, CLOCK_NEXT, TICK, CHECK, DUST };
/* OBJ bank 1 below 128 is disjoint from signed BG patterns. */
static const uint8_t marks[][16]={
    {0,0,0,0,0,0x18,0x10,0x18},
    {0,0,0,0,0,0x10,0x10,0x38,0,0x10},
    {0,0,0,0x10,0x10,0x10,0x38,0x7c,0x10,0x10,0,0x10},
    {0,0,0,0,0,0x3c,0x18,0x3c},
    {0,0,0,0,0,0x18,0x10,0x24,0,0x18},
    {0,0,0,0x10,0x10,0x38,0x28,0x6c,0x10,0x38,0,0x10},
    {0,0,0,0,0x44,0x7c,0x28,0x6c,0x44,0x7c},
    {0,0,0,0x18,0,0x24,0,0x42,0,0x42},
    {0,0x3c,0,0x42,0,0x81,0,0x81,0,0x81,0,0x42},
    {0,0,0,0,0,0x49,0x92,0xdb},
    {0,0,0x3c,0x3c,0x42,0x42,0x52,0x52,0x5a,0x5a,0x42,0x42,0x3c,0x3c},
    {0,0,0x3c,0x3c,0x42,0x42,0x52,0x52,0x52,0x52,0x4a,0x4a,0x3c,0x3c},
    {0,0,0,0,0,0,0,0,0x40,0x40,0x20,0x20,0x10,0x10},
    {0,0,0,0,0x01,0x01,0x02,0x02,0x44,0x44,0x28,0x28,0x10,0x10},
    {0,0,0,0,0,0,0x10,0x10}
};
static const palette_color_t ice[]={0,RGB(6,12,19),RGB(12,24,29),RGB(30,31,25)};
static const palette_color_t gold[]={0,RGB(8,5,4),RGB(26,16,4),RGB(31,26,10)};
static const palette_color_t mint[]={0,RGB(4,12,9),RGB(10,23,16),RGB(17,31,21)};
static uint8_t clock_frame,motion,live;
uint8_t st_fresh_result;

static void begin(uint8_t kind){
    clock_frame=live=0u;
    motion=kind;
    st_cinematic_detail(ST_DETAIL_PANEL);
}
void st_menu_motion_begin(void) ST_GAME_BANKED {
    if(st_main_arrival_frames)return;
    switch(st_main_page){
    case PAGE_TITLE:st_fresh_result=0u;break;
    case PAGE_MAP:case PAGE_QUEST_LOG:case PAGE_PORT_REPORT:
    case PAGE_MARKET:case PAGE_GEAR_LIST:case PAGE_GEAR_SELL:
    case PAGE_RANKINGS:begin(IDLE);break;
    /* Orbital quantity shares VRAM with the suspended encounter. */
    case PAGE_TRADE:if(st_main_dumping<2u)begin(IDLE);break;
    case PAGE_NEWS:if(st_main_game.news_paid)begin(PRINT);break;
    }
}
/* The event id after acceptance may already refer to the next offer.
 * Only a successful, named delivery or resolution calls this hook. */
void st_delivery_mark(uint8_t event) ST_GAME_BANKED {
    switch(event){
    case ST_EVENT_MEDICINE_DELIVERY:case ST_EVENT_ARTIFACT_DELIVERY:
    case ST_EVENT_JAREK_DELIVERY:case ST_EVENT_INVASION_RESCUED:
    case ST_EVENT_WILD_DELIVERY:case ST_EVENT_REACTOR_DELIVER:
    case ST_EVENT_MONSTER_REWARD:case ST_EVENT_DRAGONFLY_REWARD:
    case ST_EVENT_SCARAB_DESTROYED:case ST_EVENT_EXPERIMENT_STOP:
        begin(RECEIPT);break;
    }
}
void st_record_mark(uint8_t result) ST_GAME_BANKED {
    if(!st_fresh_result)return;
    st_fresh_result=0u;
    if(result==ST_BEST_NEW || result==ST_BEST_FIRST)begin(RECORD);
}
static void place(uint8_t id,uint8_t tile,uint8_t x,uint8_t y){
    set_sprite_tile(id,tile);
    set_sprite_prop(id,S_BANK|5u);
    move_sprite(id,x+8u,y+16u);
}
static uint8_t cell(uint8_t x,uint8_t y){
    return get_vram_byte((uint8_t *)0x9800u+32u*y+x);
}
static uint8_t attribute(uint8_t x,uint8_t y){
    uint8_t a;
    VBK_REG=VBK_ATTRIBUTES;a=cell(x,y);VBK_REG=VBK_TILES;
    return a&7u;
}
/* Read only published geometry. Never choose a route or add a target.
 * Local slot 39 comes last in scanline priority. A fully occupied sky
 * keeps every world and simply omits the extra light. */
static uint8_t ax,ay,bx,by,tracked;
static uint8_t chart(void){
    if(st_main_map_local){
        if(shadow_OAM[39].y || !shadow_OAM[0].y)return 0u;
        ax=80u;ay=68u;
        bx=shadow_OAM[0].x-4u;by=shadow_OAM[0].y-12u;
        tracked=attribute(0u,1u)==ST_UI_CAUTION;
    }else{
        if(st_route_goal>=ST_MAP_COLUMNS*ST_MAP_ROWS || st_route_goal==st_route_origin)return 0u;
        ax=(ST_MAP_X0+st_route_origin%ST_MAP_COLUMNS)*8u+4u;
        ay=(ST_MAP_Y0+st_route_origin/ST_MAP_COLUMNS)*8u+4u;
        bx=(ST_MAP_X0+st_route_goal%ST_MAP_COLUMNS)*8u+4u;
        by=(ST_MAP_Y0+st_route_goal/ST_MAP_COLUMNS)*8u+4u;
        tracked=attribute(0u,1u)==7u;
    }
    return 1u;
}
static void route(uint8_t step){
    uint8_t slot=st_main_map_local?39u:0u;
    if(step<16u){
        uint8_t x=ax+(((int16_t)bx-ax)*step)/16;
        uint8_t y=ay+(((int16_t)by-ay)*step)/16;
        place(slot,DOT,x-4u,y-3u);
        /* Respect foreground labels, planet centers and chart symbols. */
        set_sprite_prop(slot,S_BANK|5u|S_PRIORITY);
    }else if(tracked){
        /* Both headers reserve the gap after T: even for long names. */
        place(slot,step>=18u && step<21u?STAR:DOT,16u,8u);
    }else memset(&shadow_OAM[slot],0,4u);
}
static void stop(void){
    if(!live)return;
    if(st_main_page==PAGE_MAP && st_main_map_local)memset(&shadow_OAM[39],0,4u);
    else {HIDE_SPRITES;hide_sprite(0u);hide_sprite(1u);}
    live=0u;
}
static void prepare(void){
    uint8_t i;
    const palette_color_t *ink=ice;
    if(st_main_page==PAGE_TRADE && !st_main_max_trade_quantity())return;
    if(st_main_page==PAGE_MAP){
        if(!chart())return;
        ink=gold;
    }else if(st_main_page==PAGE_QUEST_LOG){
        /* The three public timers already use caution/danger on their
         * detail row. Prefer the most urgent visible card. */
        uint8_t best=0u;
        uint8_t count=st_main_quest_count-(st_main_quest_cursor&0xfcu);
        for(i=4u;i<15u && count;i+=3u,--count){
            uint8_t role=attribute(5u,i);
            if((role==ST_UI_CAUTION || role==ST_UI_DANGER) && role>best){best=role;ay=i*8u;}
        }
        if(!best)return;
        ink=gold;
    }else if(motion==RECEIPT)ink=mint;
    else if(motion==RECORD || st_main_page==PAGE_RANKINGS)ink=gold;
    else if(st_main_page==PAGE_PORT_REPORT && attribute(15u,0u)!=7u)return;
    else if(st_main_page==PAGE_GEAR_SELL){
        uint8_t s=st_main_gear_slot;
        if(s>=ST_SLOTS || (st_main_sell_category==ST_EQUIP_SHIELD?st_main_game.shield[s]:
            st_main_sell_category==ST_EQUIP_GADGET?st_main_game.gadget[s]:st_main_game.weapon[s])<0)return;
    }
    if(st_main_page!=PAGE_MAP || !st_main_map_local){
        for(i=0u;i<40u;i++)hide_sprite(i);
        SPRITES_8x8;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(0u,sizeof(marks)/16u,marks[0]);
    VBK_REG=VBK_TILES;
    set_sprite_palette(5u,1u,ink);
    live=1u;
}
static void cargo(uint8_t good,uint8_t step,uint8_t glow){
    /* Local coordinates in each commodity's 32x32 illustration. */
    static const uint8_t anchors[][2]={
        {19,57},{8,46},{17,55},{10,44},{10,49},
        {12,50},{11,54},{16,46},{10,45},{12,47}
    };
    uint8_t x,y;
    if(good>=ST_GOODS)return;
    x=anchors[good][0];y=anchors[good][1];
    switch(good){
    case 0u:place(0u,DROP,x,y-step/2u);break;
    case 4u:case 9u:place(0u,step&4u?LAMP:DOT,x,y);break;
    case 7u:place(0u,step&2u?COG_A:COG_B,x,y);break;
    default:place(0u,glow,x+step/3u,y);break;
    }
}
static void paint(uint8_t step){
    uint8_t glow=step<4u || step>=20u?DOT:step<9u || step>=15u?STAR:FLARE;
    switch(st_main_page){
    case PAGE_MAP:route(step);break;
    case PAGE_QUEST_LOG:place(0u,step<12u?CLOCK:CLOCK_NEXT,31u,ay);break;
    case PAGE_SPECIAL:place(0u,step<4u?TICK:CHECK,131u,48u);break;
    case PAGE_ENDING:
        place(0u,glow,12u-step/3u,120u);
        place(1u,glow,140u+step/3u,120u);break;
    case PAGE_RANKINGS:place(0u,glow,149u,0u);break;
    case PAGE_NEWS:place(0u,ROLL,42u+step*3u,111u);break;
    case PAGE_PORT_REPORT:
        place(0u,DUST,122u+step,12u-step/3u);
        place(1u,glow,144u,2u);break;
    case PAGE_MARKET:place(0u,glow,8u,32u+st_main_good*8u);break;
    case PAGE_TRADE:cargo(st_main_good,step,glow);break;
    case PAGE_GEAR_LIST:case PAGE_GEAR_SELL:{
        uint8_t cat=st_main_page==PAGE_GEAR_LIST?st_main_gear_category:st_main_sell_category;
        if(cat==ST_EQUIP_SHIELD)place(0u,step&4u?ARC_A:ARC_B,12u,49u);
        else if(cat==ST_EQUIP_GADGET)place(0u,step&2u?COG_A:COG_B,12u,52u);
        else place(0u,glow,6u+step/2u,49u);
        break;
    }
    }
}
void st_menu_motion_tick(uint8_t keys) ST_GAME_BANKED {
    uint8_t start=motion==IDLE?104u:12u;
    if(keys && (motion==IDLE || clock_frame>=start)){
        stop();clock_frame=0u;
        if(motion!=IDLE)motion=FINISHED;
        return;
    }
    if(motion==FINISHED)return;
    ++clock_frame;
    if(clock_frame==start+48u){
        stop();
        if(motion!=IDLE)motion=FINISHED;
    }else if(clock_frame>=start && clock_frame<start+48u && !(clock_frame&1u)){
        if(clock_frame==start)prepare();
        if(live){paint((clock_frame-start)>>1u);SHOW_SPRITES;}
    }
}
