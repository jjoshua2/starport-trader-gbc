/* Controller encounter rendering, original GBC interface. GPL-2.0-or-later. */
#ifdef __SDCC
#ifdef ST_ACHIEVEMENT_REVIEW
/* The expanded achievement codec shares bank 7 with the CRC table.
 * Keep it intact; relocate only the independently banked encounter UI. */
#pragma bank 85
#else
#pragma bank 7
#endif
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <string.h>
#include <stdio.h>
#include "encounter_ui.h"
#include "audio.h"
#include "main_game.h"
#include "cinematic.h"
#include "rare_ui.h"
#include "ui_colors.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#endif
#include "ui_controls.h"
#include "console_art.h"

/* Last revealed values and private preparation baseline. Canceling an
 * unpublished turn leaves last_loss/last_pause untouched. */
static uint16_t before_hull,before_shields,last_loss,before_enemy_hull,before_enemy_shields;
static uint16_t enemy_shields(const STGame *g){
    uint8_t i;uint16_t n=0u;
    for(i=0u;i<ST_SLOTS;i++)if(g->encounter.session.opponent.ship.shield[i]>=0)
        n+=g->encounter.session.opponent.ship.shield_strength[i];
    return n;
}
static uint8_t last_pause,last_wreck,auto_wide;
/* Never display the engine's private receipt directly. Only synchronous
 * manual completion or the auto reveal boundary can publish this copy. */
static uint16_t last_bounty,auto_bounty;
uint8_t st_ui_encounter_action(STGame *g,uint8_t action) ST_GAME_BANKED {
    uint8_t result;
#ifdef ST_ACHIEVEMENT_REVIEW
    result=st_ach_live_encounter(g,action);
#else
    result=st_game_encounter_action(g,action);
#endif
    last_bounty=result==ST_ENC_OUTCOME_WON?st_game_encounter_paid_bounty():0u;
    return result;
}
void st_auto_note_before(const STGame *g) ST_GAME_BANKED {
    before_hull=g->hull;
    before_shields=st_game_shield_total(g,0u);
    before_enemy_hull=g->encounter.session.opponent.ship.hull;
    before_enemy_shields=enemy_shields(g);
}
/* Match the strongest fitted class used by the visible volley. */
static uint8_t round_cue(const STGame *g,uint8_t action){
    static const uint8_t volley[]={ST_AUDIO_COMBAT,ST_AUDIO_BEAM,ST_AUDIO_BURST,ST_AUDIO_MORGAN};
    uint8_t i,best=0u;
    if(action==ST_ENC_ACTION_FLEE)return ST_AUDIO_EVADE;
    if(action!=ST_ENC_ACTION_ATTACK)return ST_AUDIO_CUE_COUNT;
    for(i=0u;i<ST_SLOTS;i++){
        uint8_t kind=(uint8_t)g->weapon[i];
        if(kind<sizeof(volley) && kind>best)best=kind;
    }
    return volley[best];
}
uint8_t st_auto_after_round(const STGame *g,uint8_t action,uint8_t one_round) ST_GAME_BANKED {
    uint8_t impacts=(uint8_t)((before_shields>st_game_shield_total(g,0u)?1u:0u)|
        (before_hull>g->hull?2u:0u)|(before_enemy_shields>enemy_shields(g)?4u:0u)|
        (before_enemy_hull>g->encounter.session.opponent.ship.hull?8u:0u));
    st_cinematic_impact(impacts);
    /* The result has been accepted, never style the private next turn. */
    st_battle_style(g,255u);
    last_loss=before_hull>g->hull?before_hull-g->hull:0u;
    last_pause=0u;
    if(!one_round && (g->preferences&ST_PREF_CONTINUOUS))
        last_pause=st_game_auto_pause(g,before_hull,before_shields);
    st_audio_round(round_cue(g,action),impacts,last_pause);
    if(one_round || !(g->preferences&ST_PREF_CONTINUOUS))return 0u;
    return !last_pause && st_game_encounter_can_repeat(g,action);
}
static const char *pause_text(uint8_t reason){
    switch(reason){
        case ST_AUTO_PAUSE_HULL:return "PAUSED: LOW HULL";
        case ST_AUTO_PAUSE_SHIELD:return "PAUSED: SHIELDS DOWN";
        case ST_AUTO_PAUSE_HEAVY:return "PAUSED: HEAVY HIT";
        default:return 0;
    }
}
static void shield_line(const STGame *g,uint16_t loss){
    gotoxy(0,10);printf("S %u/%u",(unsigned)st_game_shield_total(g,0u),
        (unsigned)st_game_shield_total(g,1u));
    if(loss==UINT16_MAX)printf(" H--");
    else printf(" H-%u",(unsigned)loss);
}
static const char *const enc_action_names[]={
    "PASS","FLEE","ATTACK","ALLOW INSPECTION","OFFER BRIBE","SURRENDER CARGO","BUY CARGO","SELL CARGO",
    "SALVAGE HOLD","BOARD FOR CARGO","SURRENDER TO LAW","GIVE ARTIFACT","JETTISON CARGO",
    "MEET CAPTAIN","DRINK TONIC","TAKE ONE CRYSTAL","TAKE CARGO"
};
static const char *encounter_notice(uint8_t feedback){
    switch(feedback){
    case ST_ENC_OUTCOME_INVALID:return "Action unavailable";
    case ST_ENC_OUTCOME_CLEARED:return "Inspection cleared";
    case ST_ENC_OUTCOME_SEIZED:return "Cargo confiscated";
#ifdef ST_ACHIEVEMENT_REVIEW
    case ST_ENC_OUTCOME_REACTOR_ONLY:return "Reactor seized only";
#endif
    case ST_ENC_OUTCOME_BRIBED:return "Patrol let you pass";
    case ST_ENC_OUTCOME_SURRENDERED:return "Cargo surrendered";
    case ST_ENC_OUTCOME_BLACKMAIL:return "Ransom paid/owed";
    case ST_ENC_OUTCOME_TRADED:return "Cargo transferred";
    case ST_ENC_OUTCOME_SALVAGED:return "Cargo recovered";
    case ST_ENC_OUTCOME_RESCUED:return "Escape pod recovered";
    case ST_ENC_OUTCOME_ARRESTED:return "Arrested by police";
    case ST_ENC_OUTCOME_ARTIFACT_LOST:return "Artifact lost";
    case ST_ENC_OUTCOME_JETTISONED:return "Cargo jettisoned";
    case ST_ENC_OUTCOME_LITTERING:return "Caught littering";
    case ST_ENC_OUTCOME_TRAINED:return "Training complete";
    case ST_ENC_OUTCOME_TONIC_GOOD:return "Skill tonic taken";
    case ST_ENC_OUTCOME_TONIC_OLD:return "Strange tonic taken";
    case ST_ENC_OUTCOME_BOARDED:return "Boarding complete";
    case ST_ENC_OUTCOME_ESCAPED:return "Escaped";
    case ST_ENC_OUTCOME_WON:return "Opponent defeated";
    default:return 0;
    }
}

static void draw_notice(const char *notice,uint8_t feedback,uint8_t row){
    if(!notice)return;
    gotoxy(0,row);
    if(feedback==ST_ENC_OUTCOME_WON && last_bounty)
        printf("Bounty +%u cr",(unsigned)last_bounty);
    else printf("%s",notice);
}
uint8_t st_draw_encounter_notice(uint8_t feedback,uint8_t row) ST_GAME_BANKED {
    const char *notice=encounter_notice(feedback);
    uint8_t width;
    if(!notice)return 0u;
    draw_notice(notice,feedback,row);
    /* Includes the actual digits of a bounty. A full line wraps to x=0. */
    width=posx();
    return width?width:20u;
}
/* Full and cursor-only draws share the lower action area. No state
 * transition, sprite/palette reload or RNG draw when browsing. */
void st_draw_encounter_menu(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint8_t confirm,uint8_t partial) ST_GAME_BANKED {
    uint8_t i;
    const STEncounterSession *enc=&g->encounter.session;
    const char *notice=encounter_notice(feedback);
    uint8_t actions[4],count=st_game_encounter_options(g,actions,good),action,status,attack;
    if(partial)fill_bkg_rect(0,10,20,8,0u);
    fill_bkg_rect_attributes(0u,10u,20u,8u,4u);
    VBK_REG=VBK_TILES;
    if(feedback==ST_ENC_OUTCOME_STILL_FIGHTING && last_pause)notice=pause_text(last_pause);
    if(*choice>=count)*choice=0u;
    action=actions[*choice];
    status=st_game_encounter_action_status(g,action);
    attack=(uint8_t)(st_game_encounter_action_status(g,ST_ENC_ACTION_ATTACK)==ST_ENC_READY);
    if(status==ST_ENC_NO_WEAPONS)notice="No weapons installed";
    else if(status==ST_ENC_NO_CREDITS)notice="Not enough credits";
    if(enc->hostile && enc->phase==ST_ENC_ACTIVE && g->encounter.kind<ST_ENC_MARIE)
        shield_line(g,feedback==ST_ENC_OUTCOME_STILL_FIGHTING?last_loss:UINT16_MAX);
    gotoxy(0,11);
    if(action==ST_ENC_ACTION_JETTISON || action==ST_ENC_ACTION_PLUNDER){
        if(st_game_encounter_select_good(g,action,1u,0u,good))printf("%s < >",st_goods[(*good)].name);
    }else if(action==ST_ENC_ACTION_BUY || action==ST_ENC_ACTION_SELL){
        if(st_game_encounter_select_good(g,action,1u,0u,good)){
            printf("%s",st_goods[(*good)].name);
            gotoxy(0,10);printf("%u cr / unit",(unsigned)st_game_encounter_quote(g,action,(*good)));
        }else printf("No cargo offered");
    }else if(action==ST_ENC_ACTION_BRIBE){
        printf("Cost: %u cr",(unsigned)st_game_encounter_bribe(g));
    }else if(action==ST_ENC_ACTION_SURRENDER && !st_game_hold(g)){
        printf("Ransom: %u cr",(unsigned)st_game_encounter_blackmail(g));
    }else if(action==ST_ENC_ACTION_BOARD){
        printf("Board: choose loot");
    }else if(enc->phase==ST_ENC_WON){
        i=st_game_encounter_wreck_good(g);
        printf("%s",i<ST_GOODS?st_goods[i].name:"Drifting cargo");
    }else{
        printf("%s",enc->opponent_surrendered ? "Opponent surrenders" :
                      enc->opponent_fleeing ? "Opponent fleeing" :
                      (enc->hostile ? "Hostile contact" :
                       (g->encounter.kind==ST_ENC_POLICE && !enc->police_pass ?
                        "Inspection requested" : "Contact is neutral")));
    }
    if(g->encounter.kind>=ST_ENC_MARIE)st_draw_rare_contact(g,action);
    /* A blocked selected action keeps its actionable explanation even if
     * the preceding victory advanced directly into this contact. */
    if(!confirm)draw_notice(notice,status==ST_ENC_READY?feedback:ST_ENC_OUTCOME_INVALID,12u);
    for(i=0;i<count;i++){
        gotoxy(0,(uint8_t)(13u+i));printf("%c %s",i==(*choice)?'>':' ',
            actions[i]==ST_ENC_ACTION_ATTACK && !attack?"ATTACK (unarmed)":
            actions[i]==ST_ENC_ACTION_SURRENDER && !st_game_hold(g)?"PAY RANSOM":enc_action_names[actions[i]]);
    }
    fill_bkg_rect_attributes(0u,11u,20u,1u,0u);
    fill_bkg_rect_attributes(0u,13u+*choice,20u,1u,status==ST_ENC_READY?5u:7u);
    VBK_REG=VBK_TILES;
    /* While a decision is pending B cancels. Never label it FLEE or AUTO. */
    if(confirm){st_draw_encounter_confirmation(g,confirm-1u);return;}
    if(!notice){
        gotoxy(0u,12u);
        /* The four-choice menu leaves one secondary row. SEL/Atk are
         * compact here; the selected action and A prompt spell Attack.
         * Never promise repetition: safety/posture may stop the next round. */
        printf(attack && st_game_encounter_action_index(actions,count,ST_ENC_ACTION_ATTACK)!=ST_ENC_ACTION_NO_SHORTCUT?
            "SEL:Atk  Start:Save":"Start: Save");
    }
    st_ui_action_footer(status==ST_ENC_READY?st_encounter_action_control(g,action):ST_CTL_NONE,
        st_encounter_action_control(g,st_game_encounter_back_action(actions,count)),0x84u);
}

void st_draw_encounter(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t confirm,uint8_t last_action,uint8_t auto_action) ST_GAME_BANKED {
    uint8_t i;
    const STEncounterSession *enc=&g->encounter.session;
    uint8_t wreck=enc->phase==ST_ENC_WON;
    auto_wide=auto_action && st_cinematic_auto(g,auto_action);
    if(auto_wide){*drawn_round=enc->rounds;last_wreck=0u;return;}
    /* Only the live transition to a salvageable wreck animates. Resume,
     * START, trade dialogs and subsequent redraws show settled debris. */
    st_cinematic_contact(g,(feedback==ST_ENC_OUTCOME_STILL_FIGHTING &&
                         enc->rounds>(*drawn_round))?last_action:0u,
                         wreck && !last_wreck && feedback==ST_ENC_OUTCOME_WON?2u:wreck);
    last_wreck=wreck;
    (*drawn_round)=enc->rounds;
    /* Replace the generic title without obscuring the current world. */
    fill_bkg_rect(0u,0u,20u,1u,0u);
    st_console_heading(0u,ST_HEAD_CONTACT);
    gotoxy(0,3);
    if(g->encounter.kind==ST_ENC_PIRATE)printf("PIRATE SHIP");
    else if(g->encounter.kind==ST_ENC_POLICE)printf("POLICE PATROL");
    else if(g->encounter.kind==ST_ENC_MANTIS)printf("ALIEN MANTIS");
    else if(g->encounter.kind>=ST_ENC_MONSTER && g->encounter.kind<ST_ENC_MARIE)printf("QUEST ENCOUNTER");
    else if(g->encounter.kind>=ST_ENC_MARIE){}
    else printf("TRADING VESSEL");
    gotoxy(0u,4u);
    for(i=0;i<11u && st_shiptypes[enc->opponent.ship.ship_type].name[i];++i)
        putchar(st_shiptypes[enc->opponent.ship.ship_type].name[i]);
    gotoxy(0,9);printf("Your hull: %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    gotoxy(9,8);printf("Hull %u",(unsigned)enc->opponent.ship.hull);
    gotoxy(13,1);printf("R %u",(unsigned)enc->rounds);
    {
        gotoxy(0,2);printf("HULL");gotoxy(10,2);printf("SHLD");
        st_cinematic_gauges(g->hull,st_game_hull_max(g),
            st_game_shield_total(g,0u),st_game_shield_total(g,1u),1u);
    }
    st_draw_encounter_menu(g,feedback,choice,good,confirm,0u);
}

/* Prepare numeric tiles in WRAM before the reveal; no VRAM access or
 * visible outcome during the private part of the round. */
static uint8_t auto_hud[80];
static uint8_t auto_line(uint8_t *dst,const char *label,uint16_t value){
    uint8_t i=0u,n=0u,digits[5];
    while(*label)dst[i++]=(uint8_t)(*label++-32);
    do{digits[n++]=(uint8_t)(value%10u+'0'-32);value/=10u;}while(value);
    while(n)dst[i++]=digits[--n];
    return i;
}
static void prepare_auto_hud(const STGame *g){
    memset(auto_hud,0,sizeof(auto_hud));
    {uint8_t n=auto_line(auto_hud,"Your hull: ",g->hull);
     auto_line(auto_hud+n,"/",st_game_hull_max(g));}
    auto_line(auto_hud+20u,"Enemy hull: ",g->encounter.session.opponent.ship.hull);
    auto_line(auto_hud+40u,"Battle round: ",g->encounter.session.rounds);
    {uint8_t *row=auto_hud+60u;
     uint8_t n=auto_line(row,"S ",st_game_shield_total(g,0u));
     n+=auto_line(row+n,"/",st_game_shield_total(g,1u));
     auto_line(row+n," H-",before_hull>g->hull?before_hull-g->hull:0u);}
}
static void publish_auto_hud(const STGame *g){
    VBK_REG=VBK_TILES;
    if(auto_wide){
        set_bkg_tiles(0u,1u,20u,2u,auto_hud+20u);
        set_bkg_tiles(0u,14u,20u,1u,auto_hud);
        set_bkg_tiles(0u,15u,20u,1u,auto_hud+60u);
        return;
    }
    set_bkg_tiles(0u,9u,20u,1u,auto_hud);
    set_bkg_tiles(14u,8u,5u,1u,auto_hud+32u);
    set_bkg_tiles(15u,1u,5u,1u,auto_hud+54u);
    set_bkg_tiles(0u,10u,20u,1u,auto_hud+60u);
    st_cinematic_gauges(g->hull,st_game_hull_max(g),st_game_shield_total(g,0u),st_game_shield_total(g,1u),0u);
}

uint8_t st_draw_manual_round(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t last_action) ST_GAME_BANKED {
    if(feedback!=ST_ENC_OUTCOME_STILL_FIGHTING ||
       g->encounter.session.rounds<=*drawn_round || !st_cinematic_manual_resident())return 0u;
    /* The synchronous action has already committed. Reuse the same
     * bounded HUD publication as automatic combat; do not clear the
     * orbit, reload hulls or expose a privately prepared future turn. */
    auto_wide=0u;
    prepare_auto_hud(g);
    /* Publish the accepted impact and refresh the lower action area
     * before the new numeric rows. The menu clears its old shield row;
     * publishing the new round first would expose an incomplete result. */
    st_cinematic_round(last_action);
    st_draw_encounter_menu(g,feedback,choice,good,0u,1u);
    publish_auto_hud(g);
    *drawn_round=g->encounter.session.rounds;
    return 1u;
}

/* WRAM bank 2 is reserved exclusively for the unpublished turn's rollback
 * image. The linker and normal stack use fixed C000-CFFF and bank 1 at
 * D000-DFFF. A complete STGame fits one spare bank, even if its live
 * allocation straddles CFFF/D000. Copy in bounded chunks; no stack access,
 * C calls or interrupt handler while bank 2 is mapped. Restore bank 1
 * before EI/RET. No SRAM, no second live game and no save layout changes.
 * Bank 0 and 1 map the same switchable WRAM; all callers run in bank 1. */
typedef char st_auto_snapshot_fits[(sizeof(STGame)<=4096u)?1:-1];
#define ST_WRAM_COPY_BANK 2
#define ST_WRAM_COPY_CHUNK copy_auto_chunk
#include "wram_copy.h"
static void copy_auto_game(STGame *g,uint8_t restore){
    uint8_t *live=(uint8_t *)g;
    uint16_t offset=0u;
    while(offset<sizeof(*g)){
        uint16_t count=sizeof(*g)-offset,addr=(uint16_t)(live+offset);
        if(count>128u)count=128u;
        if(addr<0xd000u && 0xd000u-addr<count)count=0xd000u-addr;
        copy_auto_chunk(live+offset,(uint8_t *)(0xd000u+offset),count,restore);
        offset+=count;
    }
}
static uint8_t auto_pending,auto_feedback,auto_started,auto_period;
void st_auto_begin(const STGame *g) ST_GAME_BANKED {
    auto_pending=0u;
    auto_bounty=0u;
    st_auto_note_before(g);
    auto_period=st_game_auto_period(g);
    auto_started=(uint8_t)sys_time;
}
static uint8_t stop_auto(STGame *g){
    if(auto_pending)copy_auto_game(g,1u);
    auto_pending=0u;
    auto_bounty=0u;
#ifdef ST_ACHIEVEMENT_REVIEW
    st_ach_live_cancel_encounter();
#endif
    return ST_AUTO_STOP;
}
uint8_t st_auto_poll(STGame *g,uint8_t act,uint8_t keys,uint8_t hit,
                     uint8_t *feedback) ST_GAME_BANKED {
    /* Right is a momentary speed override. Other new edges win even in
     * a chord, including at the deadline. An initially held action key
     * must be released; it never starts another automatic action. */
    if(hit & (uint8_t)~J_RIGHT)return stop_auto(g);
    if(keys & (uint8_t)~J_RIGHT)return ST_AUTO_WAIT;
    if(!auto_pending){
        st_auto_capture_begin();
        copy_auto_game(g,0u);
        auto_pending=1u;
#ifdef ST_ACHIEVEMENT_REVIEW
        auto_feedback=st_ach_live_prepare_encounter(g,act);
#else
        auto_feedback=st_game_encounter_action(g,act);
#endif
        auto_bounty=auto_feedback==ST_ENC_OUTCOME_WON?st_game_encounter_paid_bounty():0u;
        if(auto_feedback==ST_ENC_OUTCOME_STILL_FIGHTING)prepare_auto_hud(g);
        if(st_auto_capture_end() & (uint8_t)~J_RIGHT)return stop_auto(g);
        /* Always take a fresh input sample after potentially lengthy work. */
        return ST_AUTO_WAIT;
    }
    if((uint8_t)((uint8_t)sys_time-auto_started)<
       ((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:auto_period))return ST_AUTO_WAIT;
    keys=joypad();
    if(keys & (uint8_t)~J_RIGHT)return stop_auto(g);
    /* Releasing Right before the reveal immediately restores the chosen
     * period, measured from the last round. No queued/catch-up turns. */
    if((uint8_t)((uint8_t)sys_time-auto_started)<
       ((keys&J_RIGHT)?ST_AUTO_FAST_FRAMES:auto_period))return ST_AUTO_WAIT;
    auto_pending=0u;
    *feedback=auto_feedback;
    last_bounty=auto_bounty;
#ifdef ST_ACHIEVEMENT_REVIEW
    st_ach_live_commit_encounter(g);
#endif
    /* This is the authorization/reveal boundary. Continuing results
     * are already formatted. For terminal actions visibly close the stop
     * window before the durable arrival/defeat write and full redraw. */
    if(auto_feedback==ST_ENC_OUTCOME_STILL_FIGHTING)publish_auto_hud(g);
    else{
        fill_bkg_rect(0,17,20,1,0u);
        gotoxy(0,17);printf("Resolving round");
    }
    return ST_AUTO_REVEAL;
}

void st_draw_auto_controls(const STGame *g,uint8_t action) ST_GAME_BANKED {
    if(auto_wide){
        prepare_auto_hud(g);publish_auto_hud(g);
        gotoxy(0u,0u);printf(action==ST_ENC_ACTION_ATTACK?"AUTO ATTACK":"AUTO RETREAT");
        gotoxy(2u,16u);printf("Hold Right: Fast");
        st_ui_action_footer(ST_CTL_STOP,ST_CTL_STOP,0x84u);
        return;
    }
    fill_bkg_rect(0,12,20,1,0u);
    gotoxy(0,12);printf(action==ST_ENC_ACTION_ATTACK?"AUTO ATTACK":"AUTO RETREAT");
    fill_bkg_rect(0,10,20,2,0u);
    shield_line(g,last_loss);
    gotoxy(0,11);printf("Hostile contact");
    fill_bkg_rect(0,13,20,4,0u);
    fill_bkg_rect_attributes(0u,13u,20u,4u,4u);
    VBK_REG=VBK_TILES;
    gotoxy(0,15);printf("Hold Right: Fast");
    gotoxy(0,16);printf("Release: Your speed");
    st_ui_action_footer(ST_CTL_STOP,ST_CTL_STOP,0x84u);
}
