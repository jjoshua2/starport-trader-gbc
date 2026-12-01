/* Native, original static special-event illustrations. GPL-2.0-or-later. */
#pragma bank 16
#include <gb/gb.h>
#include <gb/cgb.h>
#include "campaign.h"
#include "ui_colors.h"
#include "event_art.h"
#include "event_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t base[4]={SPACE,RGB(3,14,17),RGB(8,22,23),RGB(27,31,28)};
static const palette_color_t ink[7][4]={
    {SPACE,RGB(12,9,7),RGB(25,18,9),RGB(31,28,18)},
    {SPACE,RGB(6,11,20),RGB(15,22,28),RGB(28,31,29)},
    {SPACE,RGB(5,14,12),RGB(13,24,20),RGB(25,31,26)},
    {SPACE,RGB(9,7,18),RGB(19,14,27),RGB(29,24,31)},
    {SPACE,RGB(15,6,9),RGB(26,12,10),RGB(31,24,17)},
    {SPACE,RGB(14,9,5),RGB(25,19,9),RGB(31,28,18)},
    {SPACE,RGB(5,13,11),RGB(12,23,15),RGB(22,31,23)}
};
/* Use only the event already disclosed on screen. Never inspect unseen
 * offers, future destinations, contents of crates or RNG. */
static uint8_t event_kind(uint8_t e){
    switch(e){
        case ST_EVENT_MOON_SALE:case ST_EVENT_MOON_CLAIM:return 0u;
        case ST_EVENT_JAREK_PICKUP:case ST_EVENT_JAREK_DELIVERY:
        case ST_EVENT_WILD_PICKUP:case ST_EVENT_WILD_DELIVERY:return 1u;
        case ST_EVENT_MEDICINE_PICKUP:case ST_EVENT_MEDICINE_DELIVERY:
        case ST_EVENT_CARGO:case ST_EVENT_REACTOR_PICKUP:case ST_EVENT_REACTOR_DELIVER:return 2u;
        case ST_EVENT_ARTIFACT_PICKUP:case ST_EVENT_ARTIFACT_DELIVERY:case ST_EVENT_COMPACTOR:
        case ST_EVENT_LIGHTNING_SHIELD:case ST_EVENT_MORGAN_LASER:
        case ST_EVENT_HULL_UPGRADE:case ST_EVENT_EXPERIMENT_OFFER:
        case ST_EVENT_EXPERIMENT_STOP:case ST_EVENT_EXPERIMENT_FAILED:return 3u;
        case ST_EVENT_INVASION_WARNING:case ST_EVENT_INVASION_RESCUED:case ST_EVENT_INVASION_FAILED:
        case ST_EVENT_MONSTER_OFFER:case ST_EVENT_MONSTER_REWARD:
        case ST_EVENT_DRAGONFLY_OFFER:case ST_EVENT_DRAGONFLY_CLUE:case ST_EVENT_DRAGONFLY_REWARD:
        case ST_EVENT_SCARAB_OFFER:case ST_EVENT_SCARAB_DESTROYED:return 4u;
        default:return 5u;
    }
}
void st_draw_event_art(uint8_t event,uint8_t feedback) __banked{
    uint8_t kind=feedback==ST_TRADE_OK?6u:event_kind(event);
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,base);
    set_bkg_palette(6u,1u,ink[kind]);
    /* Replace the generic title with a full-width event heading, retaining
     * the current system on row 1. Scene occupies only the four blank/new
     * rows; all dialogue, requirements and choices stay visible. */
    fill_bkg_rect(0u,0u,20u,1u,0u);
    st_ui_color_row(0u,ST_UI_HEADING);
    /* Each group has a scene-use mask, tile count and packed length.
     * Skip unused groups in constant time; only reconstruct the tiles
     * referenced by the visible map. Each pattern uses two 8-bit masks
     * and nonzero literals. Upload contiguous groups in chunks of up to eight tiles using
     * 128 transient stack bytes; no persistent RAM. */
    {
        const uint8_t *src=event_patterns;
        uint8_t tile[128],i=0u,groups=ST_EVENT_GROUP_COUNT;
        uint8_t scene=(uint8_t)(1u<<kind);
        VBK_REG=VBK_ATTRIBUTES;
        while(groups--){
            uint8_t use=*src++,count=*src++;
            uint16_t bytes=*src++;
            bytes|=(uint16_t)*src++<<8;
            if(!(use&scene)){
                src+=bytes;i+=count;
                continue;
            }
            while(count){
                uint8_t n=count>8u?8u:count,remaining=n;
                uint8_t *dst=tile;
                do{
                    uint8_t lo=*src++,hi=*src++,j;
                    for(j=8u;j;j--,lo>>=1)*dst++=(lo&1u)?*src++:0u;
                    for(j=8u;j;j--,hi>>=1)*dst++=(hi&1u)?*src++:0u;
                }while(--remaining);
                set_bkg_data(i,n,tile);
                i+=n;count-=n;
            }
        }
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,4u,event_maps[kind]);
    fill_bkg_rect_attributes(1u,2u,18u,4u,14u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(6u,feedback==ST_TRADE_OK?ST_UI_GOOD:ST_UI_HEADING);
}
