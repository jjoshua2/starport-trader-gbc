/* Native GBC achievement pages. GPL-2.0-or-later */
#pragma bank 80
#include <gb/gb.h>
#include <gb/cgb.h>
#include "achievement_ui_gb.h"
#include "achievement_skin.h"
#include "ui_colors.h"
#include "ui_font.h"
static uint8_t loaded_badge;
static void upload_icons(void){
    uint8_t tile,data[16];
    VBK_REG=VBK_TILES;
    for(tile=ACH_TROPHY;tile<ACH_ICON_END;tile++){st_ach_skin_tile(tile,0u,data);set_bkg_data(tile,1u,data);}
}
static void upload_badge(uint8_t badge){
    uint8_t tile,data[16];
    if(badge==loaded_badge)return;
    loaded_badge=badge;VBK_REG=VBK_TILES;
    for(tile=ACH_BADGE_FIRST;tile<ACH_BADGE_END;tile++){st_ach_skin_tile(tile,badge,data);set_bkg_data(tile,1u,data);}
}
static void publish(uint8_t row,const uint8_t *tiles,const uint8_t *attrs){
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,row,20u,1u,tiles);
    VBK_REG=VBK_ATTRIBUTES;set_bkg_tiles(0u,row,20u,1u,attrs);VBK_REG=VBK_TILES;
}
void st_ach_gb_begin(const STAchUI *ui,const STAchView *view) ST_ACH_UI_BANKED {
    st_ui_colors_clear(0u);st_ui_clear_screen();st_ui_colors_claim();
    st_load_ui_font();st_ui_emphasis_load();
    set_bkg_palette(0u,8u,st_ach_skin_palettes[0]);
    loaded_badge=255u;upload_icons();st_ach_gb_draw(ui,view);
}
void st_ach_gb_draw(const STAchUI *ui,const STAchView *view) ST_ACH_UI_BANKED {
    uint8_t row,tiles[20],attrs[20];
    if(ui->screen==2u)upload_badge(st_ach_skin_badge(ui,view));
    for(row=0u;row<ST_ACH_UI_ROWS;row++){st_ach_skin_row(ui,view,row,tiles,attrs);publish(row,tiles,attrs);}
}
uint8_t st_ach_gb_toast(const STAchToast *toast,const STAchView *view,uint8_t top) ST_ACH_UI_BANKED {
    uint8_t row,tiles[20],attrs[20];
    if(top>12u || !toast->count || toast->slot!=view->slot)return 0u;
    /* This review toast is for the achievement page's reserved tile/palette
     * ranges. A future port overlay must claim/restore its own resources. */
    for(row=0u;row<4u;row++){st_ach_skin_toast(toast,view,row,tiles,attrs);publish(top+row,tiles,attrs);}
    return 1u;
}
