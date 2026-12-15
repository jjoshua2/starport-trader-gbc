/* The Broken Relay | 20 x 18 native terminal.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 98
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdio.h>
#include <string.h>
#include "frontier_ui.h"
#include "career.h"
#include "cinematic.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "ui_text_row.h"
#include "cargo_quests.h"
#define g st_main_game
#define f st_main_game.frontier
#define ui st_desk
#define gold ST_UI_CAUTION
#define blue ST_UI_INFO
#define green ST_UI_GOOD
#define red ST_UI_DANGER
static const char *const names[]={"Home gate","Haven","Vale","Cairn","Ember","Spire","Dawn"};
static const char *const charters[]={"","Pathfinder","Lifeline","Silent Cargo","Frontier Shield"};
static const char *const outcomes[]={"","Free Ports Accord","Trade Commonwealth","Shadow Exchange","Frontier Shield"};
static const char *const gifts[]={"","Survey array","Rescue cradle","Salvage rig","Shield pennant"};
static const char *const offices[]={"League","Wardens","Free Captains"};
static const char *const reports[]={"Claim race","Ally","Won the race","Spared","Hostile","Escaped","Destroyed"};
static const char *const losses[]={"Evacuation open","People saved","Kit recovered","Port lost"};
static const char *const errors[]={"","License or pact due","No route here","Need free bays","Need funds","Need more cargo","Closed","No laser fitted","Local export ban","Sold out","Check gadget slot","Clear ship first","Shipment seized","Evacuation missed","Withdrew","Hull disabled"};
static const char *rival(void){return f.rival?"Nia / Kestrel":"Ivo / Shrike";}
static void row(uint8_t y,const char *text,uint8_t color){
    uint8_t tiles[20]={0},x=0;
    while(x<20u && text[x]){tiles[x]=text[x]-32u;++x;}
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,y,20u,1u,tiles);
    st_ui_color_row(y,color);
}
static void line(uint8_t y,const char *text){row(y,text,blue);}
static void count(uint8_t y,const char *label,uint16_t value,uint8_t color){
    char buf[32];sprintf(buf,"%s %u",label,(unsigned)value);row(y,buf,color);
}
static void funds(uint8_t y){
    uint8_t tiles[20]={0};
    uint8_t x=st_text_u32(tiles,0u,g.credits);
    x=st_text_append(tiles,x," cr ");
    x=st_text_u16(tiles,x,st_game_cargo_bays(&g)-st_game_hold(&g));
    st_text_append(tiles,x," free");
    set_bkg_tiles(0u,y,20u,1u,tiles);st_ui_color_row(y,blue);
}
static void score(const char *label,int32_t points){
    uint8_t tiles[20]={0};
    uint8_t x=st_text_append(tiles,0u,label);
    if(points<0)tiles[x++]='-'-32;
    st_text_u32(tiles,x,points<0?0UL-(uint32_t)points:(uint32_t)points);
    set_bkg_tiles(0u,14u,20u,1u,tiles);st_ui_color_row(14u,green);
}
void st_front_hint(void) ST_GAME_BANKED {
    row(10u,"Down: Frontier",blue);
}
static void new_game(void){
    row(0u,"      NEW GAME",ST_UI_HEADING);
    st_front_gallery(ui.cursor?FG_PLUS:FG_CLASSIC);
    row(7u,ui.cursor?"  CLASSIC":"> CLASSIC",ui.cursor?blue:ST_UI_HEADING);
    line(8u,"  Original rules");
    line(9u,"  20 skill points");
    row(10u,ui.cursor?"> NEW GAME+":"  NEW GAME+",ui.cursor?ST_UI_HEADING:blue);
    line(11u,"  Bonus points");
    line(12u,"  Challenge rules");
    line(13u,"  Optional Frontier");
    row(15u," Frontier unlocked!",green);
    line(16u,"  Up/down: Choose");
    st_ui_action_footer(ST_CTL_SELECT,ST_CTL_BACK,7u);
}
static void setup(void){
    static const char *const purpose[]={"Survey Vale.","Deliver 3 food.","Smuggle a crystal.","Hunt the raider."};
    static const char *const rules[]={"Negotiate a treaty.","Rescue by jump 7.","Evade inspection.","Win a duel at Spire."};
    uint8_t c=ui.cursor+1u,bit=F_BIT(c),can=st_front_allowed(&ui.preview,c);
    char buf[32];
    row(0u,"NEW GAME+ / FRONTIER",ST_UI_HEADING);
    st_front_gallery(FG_PATH+ui.cursor);
    sprintf(buf,"%u/4  %s",(unsigned)c,charters[c]);row(5u,buf,gold);
    row(6u,!can?(c==3u?"Clear 1 charter":"Clear 2 different"):
        ui.preview.clears&bit?"Cleared / replay":ui.preview.attempted&bit?"Attempted / retry":"Available",can?green:red);
    line(8u,purpose[ui.cursor]);line(9u,rules[ui.cursor]);
    row(10u,c==F_SILENT?"Police State rules":c==F_LIFE?"Keep 4 bays free":c==F_SHIELD?"Laser and 85+ hull":"Two signatures",blue);
    line(12u,ui.preview.clears&bit?"Already earned":"First clear earns");
    row(13u,gifts[c],green);
    if(ui.preview.results&bit)score("Best ",ui.preview.best[ui.cursor]);
    if(ui.preview.clears==15u)row(15u,"Master of four",gold);
    line(16u,"Up/down: Charter");
    st_ui_action_footer(can?ST_CTL_ACCEPT:ST_CTL_NONE,ST_CTL_BACK,7u);
}
static void ending(void){
    row(0u,"FRONTIER  /  RECORD",ST_UI_HEADING);
    st_front_gallery(g.game_over==ST_CAREER_DEFEAT || f.stage==F_FAILED?FG_LOSS:FG_DAWN);
    row(6u,g.commander_name,gold);line(7u,charters[f.charter]);
    row(8u,g.game_over==ST_CAREER_CHARTERED?"Utopia victory":
        g.game_over==ST_CAREER_DEFEAT?"Captain lost":f.finish==2u?"Charter ending":"Retired",green);
    row(9u,f.stage==F_WON?outcomes[f.charter]:"Charter incomplete",gold);
    if(f.stage==F_WON)line(10u,f.control==1u?"Dawn relief depot":"Dawn trade hub");
    if(f.stage>=F_CUT){line(11u,f.ember?losses[f.ember]:"Ember unresolved");line(12u,rival());line(13u,reports[f.relation]);}
    score("Score ",st_career_points(&g));
    count(15u,"Days",g.days,blue);
    /* Every Frontier result belongs to a slot with a prior Utopia win. */
    line(16u,"  Start: New Game+");
    st_ui_action_footer(ST_CTL_RANKINGS,ST_CTL_TITLE,7u);
}
static void news(void){
    uint8_t i;
    char buf[32];
    row(4u,rival(),gold);line(5u,reports[f.relation]);

    if(f.stage>=F_CUT){
        line(6u,f.relay?"Exports restored":f.charter==F_SHIELD?"Blockade: ore ban":"Outage: medicine ban");
        row(7u,f.ember?losses[f.ember]:"Ember calls for aid",f.ember==F_LOST?red:blue);
        if(!f.ember)count(8u,"Loss in jumps",f.turns,gold);
        else line(8u,"Ember closed");
        if(!f.relay && f.standing[F_LEAGUE]>(f.patron==F_LEAGUE))line(6u,"Cairn exempt / ban");
    }
    for(i=0u;i<3u;i++){
        sprintf(buf,"%s %u/3",offices[i],(unsigned)f.standing[i]);line(9u+i,buf);
    }
    row(12u,"Free 2: Pact option",green);
    line(13u,"League 2: Low rates");
    line(14u,"Wardens 2: Repairs");
    if(f.stage>=F_CUT && f.stage<=F_COUNCIL){
        if(ui.confirm)row(15u,"Retry needs new run",red);
        else if(ui.cursor)row(15u,"> Abandon charter",red);
        else line(15u,"Down: Withdraw");
    }
}
static void chart(void){
    static const char *const rule[]={"","Guild / Shipyard","Commune / Farms","Council / Mines","Republic / Lab","Wardens / Repair","Free traders"};
    uint8_t i,t=ui.cursor,rc=st_front_route(&g,t);
    STFrontierPort p;
    char buf[32];
    st_front_lanes(f.known,f.ember);
    for(i=1u;i<F_PORTS;i++)if(f.known&F_BIT(i)){
        uint8_t mark;
        st_front_info(i,&p);
        mark=i==f.here?'@':i==t?'>':i==F_EMBER && f.ember?'X':
            st_front_embargo(&f,i)?'!':f.visited&F_BIT(i)?'*':'o';
        mark-=32u;set_bkg_tiles(p.x,p.y+4u,1u,1u,&mark);
        fill_bkg_rect_attributes(p.x,p.y+4u,1u,1u,i==F_EMBER && f.ember?red:i==t?gold:i==f.here?green:blue);
    }
    line(8u,t?"@ Here  > Target":"@ Here  Gate: Haven");
    row(9u,names[t],gold);
    if(t){
        st_front_info(t,&p);
        sprintf(buf,"T%u  %s",(unsigned)p.tech,rule[t]);line(10u,buf);
        if(t==F_EMBER && f.ember)row(11u,"Lost / no services",red);
        else if(st_front_seizure(&g,t))row(11u,"Police: seizure!",red);
        else if(!f.relay && t==F_CAIRN && f.standing[F_LEAGUE]>(f.patron==F_LEAGUE))line(11u,"Relief corridor");
        else if(st_front_embargo(&f,t))row(11u,f.charter==F_SHIELD?"! Ore embargo":"! Medicine embargo",red);
        else line(11u,f.visited&F_BIT(t)?"Visited":"Unvisited");
    }else{
        line(10u,st_system_names[f.gate]);
        line(11u,f.job?"Close job to leave":f.passengers?"Land at Haven":"Home connection");
    }
    if(!rc && st_front_seizure(&g,t))row(12u,"Charter will fail",red);
    else row(12u,rc?(rc==F_CLOSED?"Closed":"No direct edge"):"Open / fuel covered",rc?red:green);
    if(!f.ember && f.turns)count(13u,"Ember lost in",f.turns,gold);
    line(14u,"Up/down: Cycle");

}
static void market(void){
    uint8_t k=ui.cursor;
    uint16_t q=st_front_quote(&g,k,ui.sell);
    uint8_t limit;
    row(4u,ui.sell?"SELL":"BUY",gold);
    line(5u,st_goods[k].name);
    count(6u,"Stock",f.stock[f.here-1u][k],blue);
    count(7u,"Aboard",g.cargo[k],blue);
    if(q)count(8u,"Unit price",q,green);
    st_front_good_art(k);
    funds(10u);
    if(ui.quantity){
        uint8_t tiles[20]={0};
        char buf[22];
        st_front_limit(&g,k,ui.sell,&limit);
        sprintf(buf,"Quantity %u / %u",(unsigned)ui.quantity,(unsigned)limit);
        row(11u,buf,gold);
        st_text_u32(tiles,st_text_append(tiles,0u,"Total "),(uint32_t)q*ui.quantity);
        set_bkg_tiles(0u,12u,20u,1u,tiles);st_ui_color_row(12u,green);
        line(14u,"U/D +/-1  L/R +/-5");
        line(15u,"Select: Max / 1");
    }else{
        count(11u,"Reserved",g.leave_empty,blue);
        if(f.manifest && k==ST_GOOD_CRYSTALS)row(12u,"1 crystal sealed",gold);
        if(k==ST_GOOD_FOOD && f.charter==F_LIFE && f.stage==F_CUT && f.proof)
            row(12u,"3 food sealed",gold);
        line(13u,"Up/down: Goods");
        line(14u,"Select: Buy / sell");
        if(!st_front_block())line(15u,"Start: Quantity");
    }
}
static void board(void){
    uint8_t job=f.job?f.job:ui.cursor+1u;
    if(!f.job && f.receipt && f.here==F_CAIRN){
        row(4u,"LAST JOB",gold);
        if(f.receipt==3u)line(6u,"Closed / no payout");
        else{
            row(6u,f.receipt==F_SUPPLY?"Water paid 240 cr":"Scan paid 180 cr",green);
            line(7u,offices[f.issuer]);
            count(8u,"Standing",f.standing[f.issuer],green);
        }
        line(11u,"Return for new jobs");
        return;
    }
    row(4u,offices[f.job?f.issuer:job==1u?F_LEAGUE:f.rotation?F_WARDENS:F_FREE],gold);
    if(job==1u){
        line(5u,"Take 2 water");line(6u,"to Cairn / 2 bays");line(7u,"240 cr +1 League");
    }else{
        line(5u,"Scan Vale, then");line(6u,"report at Cairn");line(7u,"180 cr +1 standing");
    }
    if(job==F_SUPPLY && !f.relay)line(8u,"Lift ban at Cairn");
    if(f.job){
        count(9u,"Jumps left",f.hops,gold);
        line(10u,job==2u && !f.scan?"Next: Vale":"Next: Cairn");
        if(ui.cursor || !st_front_block())row(12u,ui.cursor?"Cancel / no pay":"File milestone",ui.cursor?red:green);
        line(13u,"Up/down: Change");
    }else{
        line(9u,"5 jumps / legal");
        line(10u,"No pay on expiry");
        if(f.here==F_HAVEN && f.stage!=F_WARNING)row(12u,"Sign contract",green);
        line(13u,"Up/down: Offers");
        if(f.receipt==3u)row(14u,"Last job: no payout",gold);
    }
    if(f.job)line(14u,"Close job for exit");
}
static void shop(void){
    static const char *const role[]={"Vale deep scan","Rescue with 1 free","Relay: 150 for 650"};
    uint8_t item=ui.cursor+F_SURVEY;
    if(ui.cursor==3u){
        row(4u,"Spire / Hull works",gold);line(6u,"Restore full hull");
        line(7u,f.standing[F_WARDENS]>=2u?"Wardens: free":"Service: 80 cr");
        count(9u,"Hull now",g.hull,blue);
    }else{
        uint8_t rc=st_front_fit(&g,item,0u);
        row(4u,st_gadgets[item].name,gold);line(5u,role[ui.cursor]);
        line(6u,item==F_CRADLE?"1 gadget + 2 bays":"1 gadget slot");
        count(7u,"Price",st_gadgets[item].price,blue);
        line(8u,"Install at Haven");
        row(9u,st_game_has_gadget(&g,item)?"Already fitted":
            !st_front_license(&f.record,item)?"License required":f.here!=F_HAVEN?"Only at Haven":
            rc==F_SPACE?"Need 2 free bays":rc==F_SLOT?"Need gadget slot":rc?"Funds or debt":"Available",rc?gold:green);
        line(10u,"Sell at home yard");
    }
    funds(12u);line(14u,"Up/down: Services");
}
static void objective(void){
    if(f.stage==F_FAILED){
        row(5u,"Charter failed",red);line(6u,errors[f.loss]);
        line(7u,!f.relay?"Cairn: patch gate":"Exit via Haven");
        line(8u,"Retry: new career");return;
    }
    if(f.stage==F_WON){
        row(5u,outcomes[f.charter],green);
        line(6u,f.control==1u?"Dawn: relief depot":"Dawn: trade hub");
        line(7u,f.control==1u?"Half price medicine":"Half price machines");
        line(8u,gifts[f.charter]);line(9u,reports[f.relation]);
        if(f.finish)line(10u,"Return via Haven");
        return;
    }
    if(f.stage==F_WARNING){
        row(5u,"Ember sends an SOS",gold);
        line(6u,"Rescue shuts gate.");
        line(7u,"Ember lost: jump 8");
        line(8u,"All voyages count.");
        line(9u,f.charter==F_SHIELD?"Ore ban / Raiders":"Medicine export ban");
        line(10u,"B: Map to go home");
        return;
    }
    if(!f.ember && f.turns)count(5u,"Ember lost in",f.turns,gold);
    else row(5u,losses[f.ember],gold);
    if(f.here==F_EMBER){
        line(6u,"Wreck: last ferry");
        line(7u,"Leave for Cairn.");
        line(8u,"Port lost either way");
        line(9u,"To Haven with crew");
        return;
    }
    if(f.stage==F_CUT){
        row(6u,"Gate severed",red);
        if(f.charter==F_LIFE){
            uint8_t food=g.cargo[ST_GOOD_FOOD];
            line(7u,f.passengers?"To Haven: evacuees":food<3u?"Buy food at Market":
                !f.proof?"Seal food at Vale":!f.ember?"Ember: rescue crew":"Cairn: give 3 food");
            count(8u,"Food aboard",food,blue);
            line(9u,f.proof?"3 sealed for Cairn":"Need 3 for Cairn");
        }else if(f.charter==F_SILENT){
            line(7u,!f.manifest?"Vale: take crystal":f.manifest==1u?"Via Ember to evade":"Cairn: hand over");
            line(8u,"Direct: confiscate");
            line(9u,"Hidden hold bypass");
        }else{
            line(7u,f.proof?"Cairn: find core":f.charter==F_PATH?"Survey Vale":"Vale: identify foe");
            line(8u,f.charter==F_PATH?"Array: pact access":rival());
        }
    }else if(f.stage==F_RELAY){
        line(6u,"Cairn: broken relay");
        line(7u,"Repair: +1 Wardens");
        line(8u,"Salvage: +1 League");
        line(9u,"Both open a route.");
    }else if(f.known&F_BIT(F_DAWN)){
        line(6u,"Set policy at Dawn");line(7u,"Depot: cheap meds");
        line(8u,"Hub: cheap machines");
    }else if(f.charter==F_SHIELD){
        row(6u,rival(),red);
        count(7u,"Cutter hull",f.foe?f.foe:f.relation==F_BEATEN?90u:75u,gold);
        count(8u,"Your hull",g.hull,green);
        row(9u,f.foe==45u?"Broadside! 28 dmg":"Spire: 14 per hit",f.foe==45u?red:blue);
        line(10u,f.foe?"Guard: half power":"Retreat fails job");
    }else{
        line(6u,f.charter==F_PATH && !f.compact?"Vale: get consent":"Sign at Spire");
        line(7u,"Pact: ally, array");
        line(8u,"or Free standing 2");
        line(9u,"Ally: Dawn 10% off");
    }
}
static void home(void){
    uint8_t lead=f.stage==F_LEAD;
    row(5u,lead?"Unknown signal":f.stage==F_SCAN?"Signal located":"Gate site",gold);
    line(6u,st_system_names[lead?f.origin:f.gate]);
    if(lead){
        line(7u,"A lost crew calls");
        line(8u,"from a hidden gate.");
        line(9u,g.current==f.origin?"Trade before scan":"Return here to scan.");
        line(10u,"2 safe jumps");
    }else if(f.stage==F_SCAN){
        if(f.race>1u)line(7u,f.race==3u?"2 safe jumps":"1 safe jump");
        else row(7u,f.race?(g.current==f.gate?"Last chance now":"0 safe jumps"):"Claim lost",red);
        line(8u,f.charter==F_SHIELD?"Rival wants control":"Share: Free pact");
        line(9u,"Reserve: League");
        line(10u,f.charter==F_SHIELD?"Late: 90 vs 75 HP":f.charter==F_PATH?"Later Vale consent":"Pact if on time");
    }else{
        line(7u,"Fuel paid / 1 jump");
        line(8u,"Quest clocks run.");
        line(9u,"Return until cut.");
        line(10u,"Clear Wild, pests,");
        line(11u,"reactor, legacy job");
    }
    if(f.record.clears&8u)row(14u,"* Shield pennant *",gold);
    line(15u,"Port: Select, Down");
    if(!lead)line(16u,"Quest log: Start");
}
static const char *option(uint8_t a){
    switch(a){
    case F_INVESTIGATE:return "Trace signal";
    case F_PUBLISH:return "Publish +1 Free";
    case F_RESERVE:return "Reserve +1 League";
    case FC_FLY:return "Cross to Haven";
    case F_COMMIT:return "Commit to rescue";
    case F_SITE:
        if(f.here==F_EMBER)return "Rescue / 4 bays";
        if(f.here==F_VALE)return f.charter==F_SILENT?"Take 1 crystal":f.charter==F_LIFE?"Seal 3 food":
            f.charter==F_SHIELD?"Identify cutter":"Survey ridge";
        return f.stage==F_FAILED?"Patch exit":f.stage==F_RELAY?"Repair relay":f.charter==F_PATH?"Recover gyro":
            f.charter==F_LIFE?"Deliver food":f.charter==F_SHIELD?"Trace raiders":"Give crystal";
    case F_ALT:return f.here==F_EMBER?"Kit / 450 cr":f.here==F_CAIRN?"Salvage / 300":"Forge alliance";
    case F_SPECIAL:return f.foe?"Guard / take 7":f.here==F_VALE?"Use survey array":f.here==F_EMBER?"Cradle / 1 bay":"Rig: pay 150 +650";
    case F_TREATY:return f.here==F_VALE?"Secure agreement":"Sign truce";
    case F_FIGHT:return f.foe?"Fire volley":"Engage cutter";
    case F_RETREAT:return "Flee / fail";
    case F_DECIDE:return "Relief depot";
    case F_GRANT:return "Trade hub";
    case FC_FINISH:return "End career now";
    case FC_CONTINUE:return "Keep sailing";
    }
    return "";
}
static void mission(void){
    uint8_t i,a;
    char buf[24];
    row(4u,charters[f.charter],green);
    if(f.here)objective();else home();
    for(i=0u;i<3u;i++){
        a=st_front_choices(i);
        if(a==255u)break;
        if(!i && f.charter==F_LIFE && f.here==F_CAIRN && f.stage==F_CUT && st_front_block())return;
        sprintf(buf,"%c %s",i==ui.cursor?'>':' ',option(a));row(12u+i,buf,i==ui.cursor?gold:blue);
    }
    if(!i)line(13u,f.here?"Sector map":"Show on galaxy map");
}
static const char *block_reason(uint8_t rc){
    switch(rc){
    case FD_NO_SERVICE:return "At Spire only";
    case FD_HULL_FULL:return "Hull already full";
    case FD_GO_HAVEN:return ui.tab==FD_BOARD?"Sign at Haven":"Land crew at Haven";
    case FD_GO_CAIRN:return "File at Cairn";
    case FD_GO_VALE:return "Visit Vale first";
    case FD_NEED_RESCUE:return "Rescue crew first";
    case FD_NEED_FOOD:return "Need 3 food";
    case FD_NEED_WATER:return "Need 2 water";
    case FD_COMMIT_FIRST:return "Commit first";
    case FD_SEALED:return "Cargo sealed";
    case FD_NEED_ARRAY:return "Need survey array";
    case FD_NEED_CRADLE:return "Need rescue cradle";
    case FD_NEED_RIG:return "Need salvage rig";
    case FD_NEED_BAY:return "Need 1 free bay";
    case FD_NEED_FOUR:return "Need 4 free bays";
    case FD_NEED_CONSENT:return "Get consent at Vale";
    case FD_NEED_ALLY:return "Need Free standing 2";
    case F_NEED:return "None aboard";
    case F_SPACE:return "Hold full / reserve";
    default:return errors[rc];
    }
}
static void actions(void){
    uint8_t a=ST_CTL_ACCEPT,b=ST_CTL_MISSION,rc=st_front_block();
    uint8_t choice=ui.tab==FD_STORY?st_front_choices(ui.cursor):255u;
    if(ui.confirm){
        const char *prompt="Confirm this choice?";
        if(ui.tab==FD_NEWS)prompt="Abandon charter?";
        else if(ui.tab==FD_MAP)prompt="Fly anyway?";
        else if(ui.tab==FD_BOARD && f.job && ui.cursor)prompt="Cancel without pay?";
        else if(choice==FC_FINISH)prompt="End this career?";
        else if(choice==F_RETREAT)prompt="Flee and fail?";
        else if(choice==F_COMMIT)prompt="Close gate to help?";
        row(16u,prompt,gold);
        st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,7u);
        return;
    }
    if(ui.tab==FD_STORY){
        b=f.foe?ST_CTL_NONE:f.here?ST_CTL_MAP:ui.return_page==PAGE_PORT_REPORT?ST_CTL_REPORT:
            ui.return_page==PAGE_QUEST_LOG?ST_CTL_QUESTS:ST_CTL_PORT;
        if(choice==255u)a=ST_CTL_MAP;
        else if(choice==FC_FINISH)a=ST_CTL_END;
        else if(choice==F_RETREAT)a=ST_CTL_FLEE;
        else if(choice==FC_FLY)a=ST_CTL_FLY;
        else if(f.foe)a=ST_CTL_SELECT;
    }else if(ui.tab==FD_MAP)a=ST_CTL_FLY;
    else if(ui.tab==FD_NEWS)a=ui.cursor?ST_CTL_ABANDON:ST_CTL_NONE;
    else if(ui.tab==FD_BOARD)a=!f.job?ST_CTL_SIGN:ui.cursor?ST_CTL_CANCEL:ST_CTL_FILE;
    else if(ui.tab==FD_SHOP)a=ui.cursor==3u?ST_CTL_REPAIR:ST_CTL_INSTALL;
    else if(ui.quantity){a=ui.sell?ST_CTL_SELL:ST_CTL_BUY;b=ST_CTL_CANCEL;}
    else a=ui.sell?ST_CTL_SELL_ONE:ST_CTL_BUY_ONE;
    if(rc){
        a=ST_CTL_NONE;
        if(ui.tab!=FD_MAP && !(ui.tab==FD_SHOP && ui.cursor!=3u))
            row(15u,block_reason(rc),gold);
    }
    st_ui_action_footer(a,b,7u);
}
void st_front_draw(void) ST_GAME_BANKED {
    static const palette_color_t ink[]={RGB(1,4,9),RGB(5,14,21),RGB(13,23,29),RGB(31,30,25)};
    static const char *const tabs[]={"Mission","Map","Market","Jobs","Yard","News"};
    char buf[28];
    uint8_t style=0u;
    st_ui_colors_clear(0u);st_ui_clear_screen();set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    if(st_main_page==PAGE_NEW_GAME){new_game();return;}
    if(st_main_page==PAGE_CHARTERS){setup();return;}
    if(st_main_page==PAGE_ENDING){ending();return;}
    if(f.here){
        sprintf(buf,"%s / %s",names[f.here],tabs[ui.tab]);
        row(0u,buf,ST_UI_HEADING);
        style=f.here==F_EMBER?2u:(ui.tab==FD_NEWS || f.here==F_SPIRE) && f.relation!=F_DEAD?3u:
              f.here==F_CAIRN && !f.relay?1u:f.stage==F_WON?5u:0u;
    }else row(0u,"THE BROKEN RELAY",ST_UI_HEADING);
    st_front_banner(style,f.rival);
    if(!ui.confirm && !ui.quantity)st_cinematic_detail(ST_DETAIL_RELAY);
    switch(ui.tab){
    case FD_MAP:chart();break;
    case FD_MARKET:market();break;
    case FD_BOARD:board();break;
    case FD_SHOP:shop();break;
    case FD_NEWS:news();break;
    default:mission();break;
    }
    if(f.here && !f.foe && !ui.quantity){
        const char *left=tabs[ui.tab?ui.tab-1u:FD_COUNT-1u];
        const char *right=tabs[ui.tab+1u==FD_COUNT?0u:ui.tab+1u];
        uint8_t pos=19u-strlen(right);
        memset(buf,' ',20u);
        buf[0]='<';memcpy(buf+1,left,strlen(left));
        buf[9]='1'+ui.tab;buf[10]='/';buf[11]='0'+FD_COUNT;
        memcpy(buf+pos,right,strlen(right));buf[19]='>';buf[20]=0;
        row(16u,buf,ST_UI_HEADING);
    }
    if(ui.message)row(15u,ui.message==F_SPACE?"Hold full / reserve":ui.message==F_FUNDS?"Need more credits":
        ui.message==F_CLOSED?"Route closed":ui.message==F_NEED?"Objective missing":errors[ui.message],red);
    actions();
}
