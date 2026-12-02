/* Native, original static special-event illustrations. GPL-2.0-or-later. */
#pragma bank 16
#include <gb/gb.h>
#include <gb/cgb.h>
#include "campaign.h"
#include "ui_colors.h"
#include "event_art.h"
#include "story_frame.h"
#include "event_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t base[4]={SPACE,RGB(3,14,17),RGB(8,22,23),RGB(27,31,28)};
static const palette_color_t ink[ST_EVENT_SCENES][4]={
    {SPACE,RGB(12,9,7),RGB(25,18,9),RGB(31,28,18)},
    {SPACE,RGB(6,11,20),RGB(15,22,28),RGB(28,31,29)},
    {SPACE,RGB(5,14,12),RGB(13,24,20),RGB(25,31,26)},
    {SPACE,RGB(9,7,18),RGB(19,14,27),RGB(29,24,31)},
    {SPACE,RGB(15,6,9),RGB(26,12,10),RGB(31,24,17)},
    {SPACE,RGB(14,9,5),RGB(25,19,9),RGB(31,28,18)},
    {SPACE,RGB(5,13,11),RGB(12,23,15),RGB(22,31,23)},
    {SPACE,RGB(10,8,16),RGB(19,15,24),RGB(29,23,28)},
    {SPACE,RGB(9,11,16),RGB(18,21,23),RGB(29,29,24)},
    {SPACE,RGB(12,6,7),RGB(26,12,7),RGB(31,27,12)},
    {SPACE,RGB(9,8,18),RGB(23,12,19),RGB(31,24,19)},
    {SPACE,RGB(8,13,8),RGB(15,24,11),RGB(29,31,17)},
    {SPACE,RGB(6,9,19),RGB(12,21,30),RGB(27,30,31)},
    {SPACE,RGB(13,9,6),RGB(24,18,10),RGB(31,28,18)},
    {SPACE,RGB(9,7,18),RGB(18,16,27),RGB(27,30,31)}
};
/* Use only the event already disclosed on screen. Never inspect unseen
 * offers, future destinations, contents of crates or RNG. */
static uint8_t event_kind(uint8_t e){
    switch(e){
        case ST_EVENT_MOON_SALE:case ST_EVENT_MOON_CLAIM:return 0u;
        case ST_EVENT_JAREK_PICKUP:case ST_EVENT_JAREK_DELIVERY:return 1u;
        case ST_EVENT_WILD_PICKUP:case ST_EVENT_WILD_DELIVERY:return 7u;
        case ST_EVENT_MEDICINE_PICKUP:case ST_EVENT_MEDICINE_DELIVERY:return 2u;
        case ST_EVENT_CARGO:return 8u;
        case ST_EVENT_REACTOR_PICKUP:case ST_EVENT_REACTOR_DELIVER:return 9u;
        case ST_EVENT_ARTIFACT_PICKUP:case ST_EVENT_ARTIFACT_DELIVERY:case ST_EVENT_COMPACTOR:
        case ST_EVENT_LIGHTNING_SHIELD:case ST_EVENT_MORGAN_LASER:
        case ST_EVENT_HULL_UPGRADE:return 3u;
        case ST_EVENT_EXPERIMENT_OFFER:case ST_EVENT_EXPERIMENT_STOP:case ST_EVENT_EXPERIMENT_FAILED:return 14u;
        case ST_EVENT_INVASION_WARNING:case ST_EVENT_INVASION_RESCUED:case ST_EVENT_INVASION_FAILED:return 10u;
        case ST_EVENT_MONSTER_OFFER:case ST_EVENT_MONSTER_REWARD:return 11u;
        case ST_EVENT_DRAGONFLY_OFFER:case ST_EVENT_DRAGONFLY_CLUE:case ST_EVENT_DRAGONFLY_REWARD:return 12u;
        case ST_EVENT_SCARAB_OFFER:case ST_EVENT_SCARAB_DESTROYED:return 13u;
        default:return 5u;
    }
}
void st_draw_event_art(uint8_t event,uint8_t feedback) __banked{
    uint8_t kind=feedback==ST_TRADE_OK?6u:event_kind(event);
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,base);
#ifdef ST_WIDE_JAREK_OFFER
#ifdef ST_WIDE_EXPERIMENT_OFFER
#ifdef ST_WIDE_QUEST_OFFERS
    if(feedback!=ST_TRADE_OK){
        switch(event){
            case ST_EVENT_CARGO:st_draw_sealed_cargo_offer_art();return;
            case ST_EVENT_INVASION_WARNING:st_draw_invasion_offer_art();return;
            case ST_EVENT_MONSTER_OFFER:st_draw_monster_offer_art();return;
            default:break;
        }
    }
#endif
    if(event==ST_EVENT_EXPERIMENT_OFFER && feedback!=ST_TRADE_OK){
        st_draw_experiment_offer_art();
        return;
    }
#endif
    if(event==ST_EVENT_JAREK_PICKUP && feedback!=ST_TRADE_OK){
        st_draw_jarek_offer_art();
        return;
    }
#endif
    set_bkg_palette(6u,1u,ink[kind]);
    /* Replace the generic title with a full-width event heading, retaining
     * the current system on row 1. Scene occupies only the four blank/new
     * rows; all dialogue, requirements and choices stay visible. */
    fill_bkg_rect(0u,0u,20u,1u,0u);
    st_ui_color_row(0u,ST_UI_HEADING);
#ifdef ST_WIDE_MOON_OFFER
    if(event==ST_EVENT_MOON_SALE && feedback!=ST_TRADE_OK){
        st_draw_moon_offer_art();
        return;
    }
#endif
    /* Expanded ROM bank 16 permits contiguous raw tiles. Deduplicate
     * within each scene at build time, then upload only that scene once.
     * No decoder, stack scratch or writes to unrelated VRAM patterns. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,event_counts[kind],event_patterns[kind]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,4u,event_maps[kind]);
    fill_bkg_rect_attributes(1u,2u,18u,4u,14u);
    VBK_REG=VBK_TILES;
    st_story_frame(2u,5u,14u);
    st_ui_color_row(6u,feedback==ST_TRADE_OK?ST_UI_GOOD:ST_UI_HEADING);
}
