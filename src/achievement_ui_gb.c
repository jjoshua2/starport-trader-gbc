/* Native GBC achievement pages. GPL-2.0-or-later */
#pragma bank 65
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "achievement_ui_gb.h"
#include "ui_colors.h"
static const palette_color_t page_palette[]={RGB(1,4,9),RGB(5,14,21),RGB(13,23,29),RGB(29,31,30)};
void st_ach_gb_draw(const STAchUI *ui,const STAchView *view) ST_ACH_UI_BANKED {
    uint8_t row,role;char text[21];
    st_ui_colors_clear();set_bkg_palette(0u,1u,page_palette);st_ui_clear_screen();st_ui_colors_begin(1u);
    for(row=0u;row<ST_ACH_UI_ROWS;row++){
        role=st_ach_ui_row(ui,view,row,text);
        gotoxy(0u,row);printf("%s",text);
        if(role)st_ui_color_row(row,role);
    }
}
uint8_t st_ach_gb_toast(const STAchToast *toast,const STAchView *view,uint8_t top) ST_ACH_UI_BANKED {
    uint8_t row;char text[21];
    if(top>12u || !toast->count || toast->slot!=view->slot)return 0u;
    for(row=0u;row<4u;row++){
        fill_bkg_rect(0u,top+row,20u,1u,0u);
        st_ach_ui_toast_row(toast,view,row,text);
        gotoxy(0u,top+row);printf("%s",text);
        st_ui_color_row(top+row,ST_UI_CAUTION);
    }
    return 1u;
}
