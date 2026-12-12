/* Standalone renderer fixture, never the shipping cartridge. GPL-2.0-or-later */
#include <gb/gb.h>
#include <string.h>
#include "achievement_ui_gb.h"
#include "audio.h"
#include "ui_input.h"
static STAchView view;
static STAchUI ui;
static STAchToast toast;
static STUIInput input;
static void seed_view(void){
    view.earned[0]=10u;view.active=1u;view.visited=74u;view.days=132u;view.budget=20u;view.difficulty=4u;
}
void main(void){
    DISPLAY_ON;st_audio_init();seed_view();st_ach_ui_open(&ui);st_ach_gb_begin(&ui,&view);
    for(;;){
        uint8_t keys,hit;
        wait_vbl_done();st_audio_tick();keys=joypad();hit=st_ui_input(&input,keys,J_UP|J_DOWN|J_LEFT|J_RIGHT);
        if(toast.count){
            if(hit){st_ach_ui_toast_tick(&toast,0u);st_ach_gb_draw(&ui,&view);}
            else if(st_ach_ui_toast_tick(&toast,1u)){
                st_ach_ui_toast_ack(&toast,view.slot,view.earned,view.acknowledged);st_ach_gb_draw(&ui,&view);
            }
        }
        if(!toast.count){
            /* Renderer-only edge cases without forging a cartridge save. */
            if(hit==J_SELECT && !ui.screen){
                memset(view.earned,0xff,sizeof(view.earned));
                st_ach_gb_draw(&ui,&view);
            }else if(hit==J_START && ui.screen==2u){
                view.destroyed=1u;
                st_ach_gb_draw(&ui,&view);
            }else if(hit==J_START && !ui.screen){
                if(st_ach_ui_toast_start(&toast,&view,1u) && st_ach_gb_toast(&toast,&view,12u))st_audio_play(ST_AUDIO_ACHIEVEMENT);
            }else if(st_ach_ui_key(&ui,&view,hit)==ST_ACH_UI_REDRAW){st_ach_gb_draw(&ui,&view);}
        }
    }
}
