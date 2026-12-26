/* Real practice controller under a native no-op video/input fixture. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "achievement_lab.h"
static int mock_printf(const char *fmt,...){(void)fmt;return 0;}
static int mock_putchar(int c){return c;}
#define printf mock_printf
#define putchar mock_putchar
#include "../src/flight_practice.c"
#undef printf
#undef putchar
void st_practice_panel(uint8_t art,uint8_t row){assert(art<=ART_SAVE && row<=15u);}
void st_audio_play(uint8_t cue){(void)cue;}
void st_ui_colors_begin(uint8_t dark){(void)dark;}
void st_ui_color_row(uint8_t row,uint8_t role){(void)row;(void)role;}
void st_ui_action_footer(uint8_t a,uint8_t b,uint8_t slot){(void)a;(void)b;(void)slot;}
/* Exercise the same one-shot completion event consumed by the game. */
static void input(STAchievementState *s,uint8_t key,uint8_t hit){
    mock_keys=key;
    st_practice_poll(key,hit);
    if(st_practice_take_completed())st_ach_training_complete(s);
    assert(!st_practice_take_completed());
}
static void tap(STAchievementState *s,uint8_t key){input(s,key,key);input(s,0u,0u);}
void test_flight_school(void){
    STAchievementState s={0},other={0},prior;
    STGame real,copy;
    unsigned i,n;
    assert(st_game_new(&real,93099u,2u));copy=real;
    st_practice_begin();tap(&s,J_START);tap(&s,J_B);
    assert(!st_practice_active() && !st_ach_has(s.profile,ST_ACH_FLIGHT_SCHOOL));
    st_practice_begin();tap(&s,J_LEFT);tap(&s,J_A);tap(&s,J_B);tap(&s,J_B);tap(&s,J_B);
    assert(!st_practice_active() && !st_ach_has(s.profile,ST_ACH_FLIGHT_SCHOOL));
    for(i=0u;i<5u;i++){
        st_practice_begin();
        tap(&s,J_A);tap(&s,J_A);tap(&s,J_A);assert(stage==DEPART);
        tap(&s,J_A);tap(&s,J_A);tap(&s,J_A);assert(stage==PORT_B);
        tap(&s,J_A);tap(&s,J_A);assert(stage==SELL && !choice && cargo==1u);
        tap(&s,J_RIGHT);assert(stage==SELL && choice && cargo==1u);
        tap(&s,J_A);tap(&s,J_A);assert(stage==SERVICE);
        tap(&s,J_A);tap(&s,J_A);assert(stage==EQUIP);
        tap(&s,J_A);tap(&s,J_A);assert(stage==COMBAT);
        if(i==0u){
            tap(&s,J_SELECT);assert(stage==AUTO_RUN);
            sys_time+=ST_AUTO_FAST_FRAMES;input(&s,J_RIGHT,J_RIGHT);
            assert(fast && rounds==2u);
            sys_time+=30u;input(&s,0u,0u);
            assert(!fast && rounds==3u);
            tap(&s,J_B);assert(stage==AUTO_READY);
        }
        prior=s;
        if(i<2u){
            tap(&s,J_B);assert(stage==SAVE && rounds<50u);
        }else{
            /* Single steps, uninterrupted Medium, and a Fast run stopped
             * on the last frame. No speed gesture is needed to win. */
            uint8_t held=i==4u?J_RIGHT:0u;
            tap(&s,i==2u?J_A:J_SELECT);
            for(n=1u;n<50u;n++){
                assert(rounds==n && stage==(i==2u?AUTO_READY:AUTO_RUN));
                if(i==2u)tap(&s,J_A);
                else{
                    sys_time+=held?ST_AUTO_FAST_FRAMES:30u;
                    if(i==4u && n==49u){
                        input(&s,J_RIGHT|J_B,J_B);
                        assert(stage==AUTO_READY && rounds==49u);
                        tap(&s,J_SELECT);
                        sys_time+=ST_AUTO_FAST_FRAMES;
                    }
                    input(&s,held,0u);
                }
            }
            assert(stage==SAVE && rounds==50u && st_practice_draw());
            sys_time+=120u;input(&s,held,0u);tap(&s,J_A);
            assert(stage==SAVE && rounds==50u);
        }
        assert(st_ach_equal(&s,&prior));
        if(!i)assert(!st_ach_has(s.profile,ST_ACH_FLIGHT_SCHOOL));
        tap(&s,J_START);assert(stage==DONE && st_ach_has(s.profile,ST_ACH_FLIGHT_SCHOOL));
        assert(!st_ach_has(s.career,ST_ACH_FLIGHT_SCHOOL));
        assert(st_ach_has(s.new_this_career,ST_ACH_FLIGHT_SCHOOL)==!i);
        prior=s;tap(&s,J_START);tap(&s,J_A);assert(!st_practice_active());
        assert(st_ach_equal(&s,&prior) && st_ach_state_valid(&s));
        st_ach_begin(&s);
    }
    assert(!st_ach_has(other.profile,ST_ACH_FLIGHT_SCHOOL));
    assert(!memcmp(&real,&copy,sizeof(real)));
    puts("PASS: real flight drill completion, cancel, replay, profile-only award");
}
