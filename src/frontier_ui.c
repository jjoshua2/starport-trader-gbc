/* A single modal controller owns Frontier. Nothing beneath this page can
 * execute a home-port action while the ship is across the gate.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 97
#include <gb/gb.h>
#include <string.h>
#include "frontier_ui.h"
#include "achievement_live.h"
#include "audio.h"
#include "map_projection.h"
#include "galaxy_render.h"
#include "sram_gb.h"
#include "cargo_quests.h"
#include "local_chart_prepare.h"
#define g st_main_game
#define f st_main_game.frontier
#define ui st_desk
STFrontDesk st_desk;

static void tab(uint8_t page){
    uint8_t i;
    ui.tab=page;ui.confirm=ui.message=ui.cursor=ui.sell=0u;
    ui.quantity=0u;
    if(page==FD_MARKET)ui.cursor=ui.good;
    if(page==FD_MAP){
        for(i=0;i<F_PORTS;i++)if(!st_front_route(&g,i)){ui.cursor=i;break;}
        if(!i && f.here!=F_HAVEN)ui.cursor=F_HAVEN;
    }
}
void st_front_resume(void) ST_GAME_BANKED {
    ui.good=0u;ui.return_page=PAGE_HUB;tab(FD_STORY);st_main_page=PAGE_FRONTIER;
}
uint8_t st_front_launch(void) ST_GAME_BANKED {
    STProfileProgress p;
    uint8_t selected=ui.chosen;
    /* Keep the draft on a failed initial checkpoint. The successful
     * checkpoint and the slot selector both reset it with the editor. */
    if(!selected)return 1u;
    return !st_main_setup_choice && st_sram_load_progress(&p) &&
           st_front_begin(&g,selected,p.moon_victories)==F_OK;
}
/* Only a committed win in this slot opens the two-way career menu.
 * Keep the draft separate from the resume target and from the saved game. */
uint8_t st_choose_career(void) ST_GAME_BANKED {
    ui.return_page=st_main_page;
    if(!st_sram_frontier_menu(&ui.preview))return 0u;
    ui.cursor=1u;
    st_main_page=PAGE_NEW_GAME;
    return 1u;
}
static uint8_t career_key(uint8_t key){
    uint8_t i;
    if(key&J_B)st_main_page=ui.return_page;
    else if(key&(J_UP|J_DOWN|J_LEFT|J_RIGHT))ui.cursor^=1u;
    else if(key==J_A || key==J_START){
        if(ui.cursor!=ui.plus){
            ui.plus=ui.cursor;
            ui.preferred=F_PATH;
            if(ui.plus){
                for(i=F_PATH;i<=F_SHIELD;i++){
                    if(st_front_allowed(&ui.preview,i) && !(ui.preview.clears&F_BIT(i))){
                        ui.preferred=i;break;
                    }
                }
            }
            ui.chosen=ui.plus?ui.preferred:F_NONE;
            st_main_setup_selection=ui.plus?SETUP_FRONTIER:0u;
            st_main_setup_choice=ST_SETUP_CLASSIC;
        }
        st_refresh_setup_limits();
        st_main_page=PAGE_SETUP;
    }else return FD_DRAW;
    st_audio_play(key&J_B?ST_AUDIO_CANCEL:key&(J_A|J_START)?ST_AUDIO_CONFIRM:ST_AUDIO_MOVE);
    return FD_DRAW;
}
/* Choice, preview and confirm all use the same action ID. */
uint8_t st_front_choices(uint8_t i) ST_GAME_BANKED {
    if(!f.here){
        if(f.stage==F_LEAD && g.current==f.origin && !i)return F_INVESTIGATE;
        if(f.stage==F_SCAN && g.current==f.gate && i<2u)return i?F_RESERVE:F_PUBLISH;
        if(f.stage>=F_GATE && g.current==f.gate && !i)return FC_FLY;
        return 255u;
    }
    if(f.foe)return i>2u?255u:i==2u?F_RETREAT:i?F_SPECIAL:F_FIGHT;
    if(f.here==F_HAVEN && f.stage==F_WARNING && !i)return F_COMMIT;
    if(f.here==F_EMBER){
        if(!i)return F_SITE;
        if(i==1u)return F_SPECIAL;
        if(i==2u && f.charter!=F_LIFE)return F_ALT;
    }
    if(f.here==F_VALE){
        if(f.stage==F_CUT && !f.proof && !f.manifest){
            if(!i)return F_SITE;
            if(i==1u && f.charter==F_PATH)return F_SPECIAL;
        }
        if(f.stage==F_COUNCIL && f.charter==F_PATH && !f.compact && !i)return F_TREATY;
    }
    if(f.here==F_CAIRN){
        if(!i && (f.stage==F_CUT || f.stage==F_RELAY || (f.stage==F_FAILED && !f.relay)))return F_SITE;
        if(f.stage==F_RELAY && i<3u)return i==1u?F_ALT:F_SPECIAL;
    }
    if(f.here==F_SPIRE && f.stage==F_COUNCIL && !(f.known&F_BIT(F_DAWN))){
        if(!i)return f.charter==F_SHIELD?F_FIGHT:F_TREATY;
        if(i==1u && f.charter!=F_SHIELD)return F_ALT;
    }
    if(f.here==F_DAWN && f.stage==F_COUNCIL && i<2u)return i?F_GRANT:F_DECIDE;
    if(f.stage==F_WON && !f.finish && i<2u)return i?FC_FINISH:FC_CONTINUE;
    return 255u;
}
static uint8_t action(void){
    switch(ui.tab){
    case FD_MAP:return FC_FLY;
    case FD_MARKET:return ui.sell?FC_SELL:FC_BUY;
    case FD_BOARD:return FC_JOB;
    case FD_SHOP:return ui.cursor==3u?FC_REPAIR:FC_INSTALL;
    case FD_NEWS:return ui.cursor?F_ABORT:255u;
    default:return st_front_choices(ui.cursor);
    }
}
/* Check only the selected mission choice. F_SPECIAL also means Guard
 * in a duel, and F_SITE becomes a free exit repair after a failed run. */
static uint8_t mission_block(uint8_t choice){
    if(f.foe)return F_OK;
    if(choice==F_SPECIAL){
        if(f.here==F_VALE && !st_game_has_gadget(&g,F_SURVEY))return FD_NEED_ARRAY;
        if(f.here==F_EMBER){
            if(!st_game_has_gadget(&g,F_CRADLE))return FD_NEED_CRADLE;
            if(st_game_hold(&g)>=st_game_cargo_bays(&g))return FD_NEED_BAY;
        }
        if(f.here==F_CAIRN){
            if(!st_game_has_gadget(&g,F_RIG))return FD_NEED_RIG;
            if(st_game_spendable(&g)<150u)return F_FUNDS;
        }
    }
    if(choice==F_SITE){
        if(f.here==F_EMBER)
            return st_game_hold(&g)+4u>st_game_cargo_bays(&g)?FD_NEED_FOUR:F_OK;
        if(f.stage!=F_CUT)return F_OK;
        if(f.here==F_CAIRN && !f.proof && !f.manifest)return FD_GO_VALE;
        if(f.charter==F_SILENT && f.here==F_VALE && st_game_hold(&g)>=st_game_cargo_bays(&g))
            return FD_NEED_BAY;
        if(f.charter==F_LIFE){
            if(f.here==F_CAIRN){
                if(f.passengers)return FD_GO_HAVEN;
                if(f.ember!=F_RESCUE)return FD_NEED_RESCUE;
            }
            if(g.cargo[ST_GOOD_FOOD]<3u)return FD_NEED_FOOD;
        }
    }
    if(f.here==F_SPIRE && (choice==F_TREATY || choice==F_ALT)){
        if(f.charter==F_PATH && f.patron==F_LEAGUE && !f.compact)return FD_NEED_CONSENT;
        if(choice==F_ALT && f.standing[F_FREE]<2u && f.relation!=F_ALLY && f.proof!=2u)
            return FD_NEED_ALLY;
    }
    return F_OK;
}
/* One availability decision drives both the button prompt and input.
 * Keep the simulation's own checks in place for direct callers. */
uint8_t st_front_block(void) ST_GAME_BANKED {
    uint8_t rc,max;
    switch(ui.tab){
    case FD_MAP:return st_front_route(&g,ui.cursor);
    case FD_MARKET:
        rc=st_front_limit(&g,ui.cursor,ui.sell,&max);
        return rc==F_LOCKED?FD_SEALED:rc;
    case FD_SHOP:
        if(ui.cursor!=3u)return st_front_fit(&g,ui.cursor+F_SURVEY,0u);
        if(f.here!=F_SPIRE)return FD_NO_SERVICE;
        if(g.hull==st_game_hull_max(&g))return FD_HULL_FULL;
        if(f.standing[F_WARDENS]<2u && st_game_spendable(&g)<80u)return F_FUNDS;
        break;
    case FD_BOARD:
        if(!f.job){
            if(f.stage==F_WARNING)return FD_COMMIT_FIRST;
            if(f.here!=F_HAVEN)return FD_GO_HAVEN;
        }else if(!ui.cursor){
            if(f.job==F_SURVEY_JOB && !f.scan)return f.here==F_VALE?F_OK:FD_GO_VALE;
            if(f.here!=F_CAIRN)return FD_GO_CAIRN;
            if(f.job==F_SUPPLY && g.cargo[0]<2u)return FD_NEED_WATER;
        }
        break;
    case FD_STORY:return mission_block(action());
    }
    return F_OK;
}
static void cycle(uint8_t down){
    uint8_t n=1u;
    if(ui.tab==FD_STORY){
        while(n<3u && st_front_choices(n)!=255u)++n;
    }else if(ui.tab==FD_MAP)n=F_PORTS;
    else if(ui.tab==FD_MARKET)n=ST_GOODS;
    else if(ui.tab==FD_BOARD || (ui.tab==FD_NEWS && f.stage>=F_CUT && f.stage<=F_COUNCIL))n=2u;
    else if(ui.tab==FD_SHOP)n=4u;
    do{
        ui.cursor=down?(ui.cursor+1u)%n:ui.cursor?ui.cursor-1u:n-1u;
    }while(ui.tab==FD_MAP && ((ui.cursor && !(f.known&F_BIT(ui.cursor))) || ui.cursor==f.here));
}
static uint8_t execute(uint8_t a){
    uint8_t rc=F_OK;
    if(a==FC_FLY){
        uint8_t to=ui.tab==FD_MAP?ui.cursor:F_HAVEN;
        if(!f.here && st_front_legacy_busy())return F_BUSY;
        rc=st_front_fly(&g,to);
        if(!rc || rc==F_SEIZED){
            tab(FD_STORY);
#ifdef ST_LOCAL_PRECACHE_PREVIEW
            st_local_precache_validate(&g,st_main_tracked_world);
#endif
        }
    }else if(a==FC_BUY || a==FC_SELL){
        rc=st_front_order(&g,ui.cursor,ui.sell,ui.quantity?ui.quantity:1u);
        ui.quantity=0u;
    }
    else if(a==FC_INSTALL)rc=st_front_fit(&g,ui.cursor+F_SURVEY,1u);
    else if(a==FC_REPAIR){
        if(f.here!=F_SPIRE || g.hull==st_game_hull_max(&g))return F_ROUTE;
        if(f.standing[F_WARDENS]<2u){
            if(st_game_spendable(&g)<80u)return F_FUNDS;
            g.credits-=80u;
        }
        g.hull=st_game_hull_max(&g);
    }else if(a==FC_JOB){
        rc=st_front_job(&g,f.job?(ui.cursor?0u:f.job):ui.cursor+1u);
        if(!rc)ui.cursor=0u;
    }else if(a==FC_CONTINUE)f.finish=1u;
    else{
        rc=st_front_act(&g,a);
        if(!rc){
            if(a==F_INVESTIGATE){
                g.career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_FRONTIER;
                st_main_target=st_main_tracked_world=f.gate;
#ifdef ST_LOCAL_PRECACHE_PREVIEW
                st_local_precache_validate(&g,st_main_tracked_world);
#endif
            }
            tab(FD_STORY);
        }
    }
    return rc;
}
static uint8_t charter_key(uint8_t key){
    if(key&J_B){st_main_page=PAGE_SETUP;st_audio_play(ST_AUDIO_CANCEL);return FD_DRAW;}
    if(key&(J_UP|J_DOWN|J_LEFT|J_RIGHT)){
        /* All four charters can be inspected, independent of the last
         * captain's map visibility, ship location or selected tab. */
        ui.cursor=(ui.cursor+(key&(J_DOWN|J_RIGHT)?1u:3u))%4u;
        st_audio_play(ST_AUDIO_MOVE);
    }else if(key==J_A && st_front_allowed(&ui.preview,ui.cursor+1u)){
        ui.chosen=ui.preferred=ui.cursor+1u;
        st_main_page=PAGE_SETUP;
        st_audio_play(ST_AUDIO_CONFIRM);
    }else if(key==J_A)st_audio_play(ST_AUDIO_DENIED);
    return FD_DRAW;
}
/* A committed action owns its cue. Capture job state before execute()
 * clears a completed contract. A seizure or charter loss overrides it. */
static uint8_t action_sound(uint8_t a){
    switch(a){
    case FC_BUY:return ST_AUDIO_TRADE;
    case FC_SELL:return ST_AUDIO_SELL;
    case FC_INSTALL:return ST_AUDIO_EQUIP;
    case FC_REPAIR:return ST_AUDIO_REPAIR;
    case FC_FLY:return ST_AUDIO_LAND;
    case FC_JOB:return !f.job?ST_AUDIO_ASSIGNMENT:ui.cursor?ST_AUDIO_CANCEL:ST_AUDIO_QUEST;
    case F_INVESTIGATE:return ST_AUDIO_CLUE;
    case F_RETREAT:return ST_AUDIO_EVADE;
    case F_FIGHT:return ST_AUDIO_COMBAT;
    case F_SPECIAL:if(f.foe)return ST_AUDIO_SHIELD;break;
    case FC_CONTINUE:return ST_AUDIO_CONFIRM;
    }
    return ST_AUDIO_QUEST;
}
uint8_t st_front_key(uint8_t key) ST_GAME_BANKED {
    uint8_t a,rc,limit,step,previous,cue;
    if(st_main_page==PAGE_NEW_GAME)return career_key(key);
    if(st_main_page==PAGE_CHARTERS)return charter_key(key);
    if(st_main_page!=PAGE_FRONTIER){
        if(st_main_page==PAGE_SETUP && (key&J_B) &&
           st_main_setup_max_difficulty!=4u && ui.return_page==PAGE_ENDING){
            st_main_page=PAGE_ENDING;
            st_audio_play(ST_AUDIO_CANCEL);
            return FD_DRAW;
        }
        if(st_main_page==PAGE_SETUP && st_main_setup_max_difficulty==4u){
            if(key&J_B){
                ui.cursor=ui.plus;
                st_main_page=PAGE_NEW_GAME;
                st_audio_play(ST_AUDIO_CANCEL);
                return FD_DRAW;
            }
            if(ui.plus && st_main_setup_selection==SETUP_FRONTIER){
                if(key==J_SELECT && !st_main_setup_choice){
                    ui.cursor=ui.preferred-1u;st_main_page=PAGE_CHARTERS;
                    st_audio_play(ST_AUDIO_CONFIRM);return FD_DRAW;
                }
                if(key&(J_LEFT|J_RIGHT|J_SELECT)){
                    if(st_main_setup_choice)st_audio_play(ST_AUDIO_DENIED);
                    else{
                        ui.chosen=ui.chosen?F_NONE:ui.preferred;
                        st_audio_play(ST_AUDIO_MOVE);
                    }
                    return FD_DRAW;
                }
            }
        }
        if(f.charter && ((st_main_page==PAGE_PORT_REPORT && key==J_DOWN) ||
           (st_main_page==PAGE_QUEST_LOG && key==J_START))){
            ui.return_page=st_main_page;st_main_page=PAGE_FRONTIER;tab(FD_STORY);
            st_audio_play(ST_AUDIO_CONFIRM);return FD_DRAW;
        }
        return FD_PASS;
    }
    ui.message=0u;
    if(key==J_B){
        if(ui.quantity)ui.quantity=0u;
        else if(ui.confirm){
            ui.confirm=0u;
            if(ui.tab==FD_NEWS)ui.cursor=0u;
        }
        else if(ui.tab!=FD_STORY)tab(FD_STORY);
        else if(!f.here)st_main_page=ui.return_page;
        else if(!f.foe)tab(FD_MAP);
        else return FD_DRAW;
        st_audio_play(ST_AUDIO_CANCEL);
        return FD_DRAW;
    }
    if(ui.tab==FD_MARKET && (ui.quantity || key==J_START)){
        if(st_front_limit(&g,ui.cursor,ui.sell,&limit)){
            st_audio_play(ST_AUDIO_DENIED);return FD_DRAW;
        }
        previous=ui.quantity;
        if(!ui.quantity)ui.quantity=1u;
        else if(key==J_A){a=action();goto commit;}
        else if(key==J_SELECT)ui.quantity=ui.quantity==limit?1u:limit;
        else{
            step=key&(J_LEFT|J_RIGHT)?5u:1u;
            if(key&(J_RIGHT|J_UP))ui.quantity=limit-ui.quantity<step?limit:ui.quantity+step;
            else if(key&(J_LEFT|J_DOWN))ui.quantity=ui.quantity<=step?1u:ui.quantity-step;
        }
        if(previous!=ui.quantity)st_audio_play(previous?ST_AUDIO_MOVE:ST_AUDIO_CONFIRM);
        return FD_DRAW;
    }
    if(!ui.confirm){
        if(f.here && !f.foe && (key&(J_LEFT|J_RIGHT))){
            tab((ui.tab+(key==J_RIGHT?1u:FD_COUNT-1u))%FD_COUNT);
            st_audio_play(ST_AUDIO_MOVE);
        }else if(key&(J_UP|J_DOWN)){
            previous=ui.cursor;
            cycle(key==J_DOWN);
            if(ui.cursor!=previous)st_audio_play(ST_AUDIO_MOVE);
            if(ui.tab==FD_MARKET)ui.good=ui.cursor;
        }
        else if(key==J_SELECT && ui.tab==FD_MARKET){
            ui.sell^=1u;st_audio_play(ST_AUDIO_CONFIRM);
        }
        else if(key==J_A){
            if(st_front_block()){st_audio_play(ST_AUDIO_DENIED);return FD_DRAW;}
            a=action();
            if(a==255u){
                if(ui.tab==FD_NEWS)return FD_DRAW;
                if(f.here)tab(FD_MAP);
                else{
                    /* Like the Quest Log map shortcut, only preview the named
                     * world. The normal Navigator still owns travel and cost. */
                    st_main_target=f.stage==F_LEAD?f.origin:f.gate;
                    st_main_quest_map_return=ui.return_page==PAGE_QUEST_LOG;
                    st_main_jump_mode=st_main_map_local=0u;st_map_view_reset();
                    st_main_page=PAGE_MAP;
                }
            }
            else if(a==FC_FLY || a==FC_BUY || a==FC_SELL || f.foe){
                if((a==FC_FLY && (!f.here || st_front_seizure(&g,ui.cursor))) || a==F_RETREAT)ui.confirm=1u;
                else goto commit;
            }else ui.confirm=1u;
            st_audio_play(ST_AUDIO_CONFIRM);
        }
        return FD_DRAW;
    }
    if(key!=J_A)return FD_DRAW;
    a=action();ui.confirm=0u;
commit:
    if(a==FC_FINISH){f.finish=2u;return FD_FINISH;}
    cue=action_sound(a);previous=f.stage;
    rc=execute(a);ui.message=rc;
    if(rc && rc!=F_SEIZED){st_audio_play(ST_AUDIO_DENIED);return FD_DRAW;}
    if(rc==F_SEIZED)cue=ST_AUDIO_FINE;
    else if(previous!=f.stage && f.stage==F_FAILED)cue=ST_AUDIO_FAILED;
    else if(previous!=f.stage && f.stage==F_WON)cue=ST_AUDIO_WIN;
    st_audio_play(cue);
    return FD_SAVE;
}
