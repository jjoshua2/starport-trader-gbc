/* Controller browser shared by the cartridge renderer and native tests.
 * No gameplay mutation, dynamic allocation, RNG or save access. GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 80
#endif
#include "achievement_ui.h"
#include <string.h>
typedef struct { const char *title,*description; uint8_t hidden; } Entry;
static const Entry entries[ST_ACH_COUNT]={
#define ST_ACH(id,symbol,title,requirement,hidden,story) {title,requirement,hidden},
#include "achievement_catalog.def"
#undef ST_ACH
};
static const char *const categories[]={"Getting Started","Economy","Exploration","Combat","Victories","Challenges","Discoveries"};
static const char *const filters[]={"All","Unfinished","Earned","New"};
static uint8_t bit(const uint8_t *mask,uint8_t id){return (mask[id>>3]>>(id&7u))&1u;}
static uint8_t category(uint8_t id){
    if(entries[id].hidden)return 6u;
    if(id<=8u)return 0u;
    if(id<=13u)return 1u;
    if(id<=25u)return 2u;
    if(id<=33u)return 3u;
    if(id<=40u || id==ST_ACH_LEGEND || id==ST_ACH_COMPLETIONIST)return 4u;
    return 5u;
}
static uint8_t earned_count(const STAchView *v){uint8_t i,n=0;for(i=0;i<ST_ACH_COUNT;i++)n+=bit(v->earned,i);return n;}
static uint8_t matches(const STAchUI *u,const STAchView *v,uint8_t id){
    uint8_t earned=bit(v->earned,id);
    if(category(id)!=u->category)return 0u;
    if(u->filter==ST_ACH_UI_UNFINISHED)return !earned;
    if(u->filter==ST_ACH_UI_EARNED)return earned;
    if(u->filter==ST_ACH_UI_NEW)return earned && !bit(v->acknowledged,id);
    return 1u;
}
static uint8_t count(const STAchUI *u,const STAchView *v){uint8_t i,n=0;for(i=0;i<ST_ACH_COUNT;i++)n+=matches(u,v,i);return n;}
static uint8_t nth(const STAchUI *u,const STAchView *v,uint8_t n){uint8_t i;for(i=0;i<ST_ACH_COUNT;i++)if(matches(u,v,i)){if(!n)return i;--n;}return ST_ACH_COUNT;}
/* Both presentations advertise only actions with an inspectable target. */
static const char *primary_action(const STAchUI *u,const STAchView *v){
    if(!u->screen)return "Open";
    return u->screen==1u && nth(u,v,u->cursor)<ST_ACH_COUNT?"Info":0;
}
/* Row strings are bounded even when a future catalog string is too long. */
static void add(char *out,const char *s){uint8_t n=(uint8_t)strlen(out);while(n<20u && *s)out[n++]=*s++;out[n]=0;}
static void number(char *out,uint16_t n){char rev[6];uint8_t i=0,len=(uint8_t)strlen(out);do{rev[i++]=(char)('0'+n%10u);n/=10u;}while(n);while(i && len<20u)out[len++]=rev[--i];out[len]=0;}
static void fraction(char *out,uint16_t n,uint16_t goal){number(out,n);add(out,"/");number(out,goal);}
static void wrap(char *out,const char *s,uint8_t line){
    uint8_t n,k;while(*s){n=0;while(n<20u && s[n])++n;k=n;if(s[n] && s[n]!=' '){while(k && s[k]!=' ')--k;if(!k)k=n;}if(!line){memcpy(out,s,k);out[k]=0;return;}--line;s+=k;while(*s==' ')++s;}
}
void st_ach_ui_fact_title(uint8_t id,char out[21]) ST_ACH_UI_BANKED {
    out[0]=0;add(out,id<ST_ACH_COUNT?entries[id].title:"Unknown fact");
}
void st_ach_ui_open(STAchUI *u) ST_ACH_UI_BANKED {memset(u,0,sizeof(*u));}
uint8_t st_ach_ui_key(STAchUI *u,const STAchView *v,uint8_t hit) ST_ACH_UI_BANKED {
    uint8_t n;
    /* B wins chords; other chords cannot accidentally confirm. */
    if(hit&ST_ACH_UI_B){if(u->screen==2u)u->screen=1u;else if(u->screen==1u)u->screen=0u;else return ST_ACH_UI_EXIT;return ST_ACH_UI_REDRAW;}
    if(!hit || (hit&(hit-1u)))return ST_ACH_UI_STAY;
    if(!u->screen){
        if(hit==ST_ACH_UI_UP)u->category=u->category?u->category-1u:ST_ACH_UI_CATEGORIES-1u;
        else if(hit==ST_ACH_UI_DOWN)u->category=(u->category+1u)%ST_ACH_UI_CATEGORIES;
        else if(hit==ST_ACH_UI_A){u->screen=1u;u->cursor=0u;}
        else return ST_ACH_UI_STAY;
    }else if(u->screen==1u){
        n=count(u,v);if(u->cursor>=n)u->cursor=n?n-1u:0u;
        if(hit==ST_ACH_UI_SELECT){u->filter=(u->filter+1u)%4u;u->cursor=0u;}
        else if(!n)return ST_ACH_UI_STAY;
        else if(hit==ST_ACH_UI_UP)u->cursor=u->cursor?u->cursor-1u:n-1u;
        else if(hit==ST_ACH_UI_DOWN)u->cursor=(u->cursor+1u)%n;
        else if(hit==ST_ACH_UI_LEFT)u->cursor=u->cursor>=ST_ACH_UI_PAGE?u->cursor-ST_ACH_UI_PAGE:0u;
        else if(hit==ST_ACH_UI_RIGHT)u->cursor=u->cursor+ST_ACH_UI_PAGE<n?u->cursor+ST_ACH_UI_PAGE:n-1u;
        else if(hit==ST_ACH_UI_A)u->screen=2u;
        else return ST_ACH_UI_STAY;
    }else return ST_ACH_UI_STAY;
    return ST_ACH_UI_REDRAW;
}
static uint8_t detail(uint8_t id,const STAchView *v,uint8_t row,char out[21]){
    uint8_t e=bit(v->earned,id);uint16_t n=0,goal=0;
    if(row==0u){add(out,"ACHIEVEMENT DETAILS");return 1u;}
    if(row==2u){add(out,entries[id].hidden&&!e?"???":entries[id].title);return 2u;}
    if(row==3u){add(out,e?"EARNED":"NOT YET EARNED");return e?3u:4u;}
    if(entries[id].hidden&&!e){if(row==5u)add(out,"Hidden achievement");if(row==6u)add(out,"Discover in play.");return 0u;}
    if(row>=5u && row<=8u){wrap(out,entries[id].description,row-5u);return 0u;}
    switch(id){
    case ST_ACH_EXPLORER:n=v->visited;goal=30u;break;
    case ST_ACH_CARTOGRAPHER:n=v->visited;goal=120u;break;
    case ST_ACH_ACE:n=v->pirates;goal=25u;break;
    case ST_ACH_MERCHANT:n=v->margin;goal=10000u;break;
    case ST_ACH_FLEET:n=v->ships;goal=10u;break;
    case ST_ACH_ALL_DIFFICULTIES:n=v->classic_clears;goal=5u;break;
    case ST_ACH_ALL_MODIFIERS:n=v->core_clears;goal=3u;break;
    case ST_ACH_LEGEND:n=v->moon_wins;goal=5u;break;
    case ST_ACH_COMPLETIONIST:n=earned_count(v)-e;goal=63u;break;
    default:break;
    }
    if(goal){
        uint8_t lifetime=(uint8_t)(id==ST_ACH_FLEET || id==ST_ACH_ALL_DIFFICULTIES || id==ST_ACH_ALL_MODIFIERS || id==ST_ACH_LEGEND || id==ST_ACH_COMPLETIONIST);
        if(row==10u){add(out,lifetime?"Lifetime progress":"Current career");return 2u;}
        if(row==11u){if(e)add(out,"Completed");else if(!lifetime&&!v->active)add(out,v->profile_only?"View from Career":"No active career");else fraction(out,n>goal?goal:n,goal);return e?3u:0u;}
    }
    if(e || row<10u || row>13u)return 0u;
    if(id==ST_ACH_PEACEFUL || id==ST_ACH_PURIST || id==ST_ACH_QUICK_MOON || id==ST_ACH_LOW_COST_MOON){
        uint8_t eligible=(uint8_t)(v->active && v->budget>=20u && v->budget<=25u && v->mode<=3u);
        if(id==ST_ACH_PEACEFUL)eligible&=!v->destroyed;
        if(id==ST_ACH_PURIST)eligible&=(v->difficulty==4u && !v->mode && v->budget==20u);
        if(id==ST_ACH_QUICK_MOON)eligible&=v->days<=ST_ACH_MOONSHOT_DAYS;
        if(id==ST_ACH_LOW_COST_MOON)eligible&=!v->large_ship;
        if(row==10u){add(out,!v->active?(v->profile_only?"View from Career":"No active career"):!v->budget?"Tracking pending":eligible?"Still eligible":"Try a new career");return eligible?3u:4u;}
        if(v->active && !v->budget)return 0u;
        if(row==11u && v->active){
            if(id==ST_ACH_QUICK_MOON){add(out,"Day ");fraction(out,v->days,ST_ACH_MOONSHOT_DAYS);}
            else if(id==ST_ACH_PEACEFUL)add(out,v->destroyed?"Ship destroyed":"No ships destroyed");
            else if(id==ST_ACH_PURIST){add(out,"Start points: ");number(out,v->budget);}
            else add(out,v->large_ship?"Larger ship bought":"Flea/Gnat only");
        }
        if(row==13u){add(out,id==ST_ACH_PEACEFUL?"Trade and evade.":id==ST_ACH_PURIST?"Select 20 points.":id==ST_ACH_QUICK_MOON?"Keep routes short.":"Trade in small ships");return 2u;}
    }
    return 0u;
}
uint8_t st_ach_ui_row(const STAchUI *u,const STAchView *v,uint8_t row,char out[21]) ST_ACH_UI_BANKED {
    uint8_t i,n=0,e=0,id,k,cat;out[0]=0;
    if(row>=ST_ACH_UI_ROWS)return 0u;
    if(row==17u){
        const char *action=primary_action(u,v);
        if(action){add(out,"A: ");add(out,action);add(out,"  ");}
        add(out,"B: Back");return 2u;
    }
    if(u->screen==2u){id=nth(u,v,u->cursor);if(id<ST_ACH_COUNT)return detail(id,v,row,out);}
    if(row==0u){add(out,"ACHIEVEMENTS");return 1u;}
    if(!u->screen){
        if(row==1u){add(out,"Earned: ");fraction(out,earned_count(v),ST_ACH_COUNT);return 2u;}
        if(row==2u){n=earned_count(v);for(i=0;i<16u;i++)out[i]=(i<n/4u)?'#':'-';out[16]=0;return 3u;}
        if(row>=4u && row<11u){cat=row-4u;for(i=0;i<ST_ACH_COUNT;i++)if(category(i)==cat){++n;e+=bit(v->earned,i);}add(out,cat==u->category?">":" ");add(out,categories[cat]);add(out," ");fraction(out,e,n);return cat==u->category?2u:0u;}
        return 0u;
    }
    if(row==1u){add(out,categories[u->category]);return 1u;}
    if(row==2u){add(out,filters[u->filter]);add(out," ");n=count(u,v);fraction(out,n?u->cursor+1u:0u,n);return 2u;}
    if(row>=3u && row<=14u){
        k=(uint8_t)((u->cursor/ST_ACH_UI_PAGE)*ST_ACH_UI_PAGE+(row-3u)/2u);id=nth(u,v,k);
        if(id>=ST_ACH_COUNT){if(row==3u)add(out,"No matching goals");return 0u;}
        e=bit(v->earned,id);
        if((row-3u)%2u==0u){add(out,entries[id].hidden&&!e?"???":entries[id].title);return k==u->cursor?2u:0u;}
        add(out,k==u->cursor?"> ":"  ");add(out,e?"* Earned":"- Locked");if(e&&!bit(v->acknowledged,id))add(out," NEW");return e?3u:0u;
    }
    if(row==16u){add(out,"Select: Filter");return 2u;}
    return 0u;
}
uint8_t st_ach_ui_toast_start(STAchToast *t,const STAchView *v,uint8_t safe) ST_ACH_UI_BANKED {
    uint8_t i;if(!safe || t->count)return 0u;
    t->frames=0u;t->slot=v->slot;for(i=0u;i<ST_ACH_COUNT && t->count<2u;i++)if(bit(v->earned,i)&&!bit(v->acknowledged,i))t->ids[t->count++]=i;
    return t->count;
}
uint8_t st_ach_ui_toast_tick(STAchToast *t,uint8_t safe) ST_ACH_UI_BANKED {
    if(!safe){t->count=t->frames=0u;return 0u;}
    if(!t->count || t->frames>=ST_ACH_UI_TOAST_FRAMES)return 0u;
    return ++t->frames==ST_ACH_UI_TOAST_FRAMES;
}
uint8_t st_ach_ui_toast_ack(STAchToast *t,uint8_t slot,const uint8_t *earned,uint8_t *ack) ST_ACH_UI_BANKED {
    uint8_t i,id,n=0;if(t->slot!=slot){t->count=t->frames=0u;return 0u;}
    if(t->frames!=ST_ACH_UI_TOAST_FRAMES)return 0u;
    for(i=0u;i<t->count && i<2u;i++){id=t->ids[i];if(id<ST_ACH_COUNT && bit(earned,id) && !bit(ack,id)){ack[id>>3]|=(uint8_t)(1u<<(id&7u));++n;}}
    t->count=t->frames=0u;return n;
}
uint8_t st_ach_ui_toast_row(const STAchToast *t,const STAchView *v,uint8_t row,char out[21]) ST_ACH_UI_BANKED {
    out[0]=0;if(!t->count || t->slot!=v->slot || row>=4u)return 0u;
    if(row==0u)add(out,t->count>1u?"* 2 ACHIEVEMENTS! *":"* ACHIEVEMENT! *");
    else if(row<=t->count && t->ids[row-1u]<ST_ACH_COUNT)add(out,entries[t->ids[row-1u]].title);
    else if(row==3u){fraction(out,earned_count(v),ST_ACH_COUNT);add(out," earned");}
    return 4u;
}

/* Visual layout uses the same authoritative catalog and selection state as
 * the text model. No hidden description is passed to the tile renderer. */
#include "achievement_skin.h"
static const uint8_t category_icons[]={ACH_ROCKET,ACH_COINS,ACH_PLANET,ACH_SWORDS,ACH_MEDAL,ACH_STAR,ACH_SEARCH};
static void skin_text(uint8_t *tiles,uint8_t x,const char *s,uint8_t bold){
    uint8_t c;
    while(x<20u && *s){
        c=(uint8_t)*s++;
        if(bold && c>='A' && c<='Z')tiles[x++]=128u+c-'A';
        else if(bold && c>='a' && c<='z')tiles[x++]=154u+c-'a';
        else if(bold && c==':')tiles[x++]=180u;
        else tiles[x++]=(c>=32u && c<=126u)?c-32u:0u;
    }
}
static void skin_init(uint8_t *tiles,uint8_t *attrs,uint8_t pal){memset(tiles,0,20u);memset(attrs,pal,20u);}
static void skin_rule(uint8_t *tiles,uint8_t *attrs){memset(tiles,ACH_LINE,20u);memset(attrs,ACH_RULE,20u);}
static void skin_header(uint8_t *tiles,uint8_t *attrs,const char *title){
    skin_init(tiles,attrs,ACH_HEADER);tiles[0]=ACH_TROPHY;attrs[0]=ACH_TOAST;skin_text(tiles,2u,title,1u);
}
static void skin_footer(uint8_t *tiles,uint8_t *attrs,const char *action){
    skin_init(tiles,attrs,ACH_HEADER);
    /* Match the common footer's edge alignment and thin labels while
     * retaining the browser's own icon tiles and palette ownership. */
    if(action){tiles[0]=ACH_A;skin_text(tiles,2u,action,0u);}
    tiles[14]=ACH_B;skin_text(tiles,16u,"Back",0u);
}
static void skin_bar(uint8_t *tiles,uint8_t *attrs,uint16_t n,uint16_t goal){
    uint8_t i,px,fill;
    if(!goal)return;
    if(n>goal)n=goal;
    px=(uint8_t)(((uint32_t)n*128u)/goal);
    tiles[1]=ACH_BAR_LEFT;tiles[18]=ACH_BAR_RIGHT;
    for(i=0u;i<16u;i++){fill=px>=(i+1u)*8u?8u:px>i*8u?px-i*8u:0u;tiles[i+2u]=ACH_BAR_0+fill;}
    for(i=1u;i<=18u;i++)attrs[i]=ACH_RULE;
}
static void skin_wrap_title(uint8_t *tiles,uint8_t x,const char *s,uint8_t line,uint8_t bold){
    char piece[21];uint8_t width=20u-x,n,k;
    n=0u;while(n<width && s[n])++n;k=n;
    if(s[n] && s[n]!=' '){while(k && s[k]!=' ')--k;if(!k)k=n;}
    if(line){s+=k;while(*s==' ')++s;n=0u;while(n<width && s[n])++n;k=n;}
    memcpy(piece,s,k);piece[k]=0;skin_text(tiles,x,piece,bold);
}
static uint8_t skin_fraction(const char *s,uint16_t *n,uint16_t *goal){
    *n=*goal=0u;
    if(*s<'0' || *s>'9')return 0u;
    while(*s>='0' && *s<='9')*n=(uint16_t)(*n*10u+*s++-'0');
    if(*s++!='/')return 0u;
    while(*s>='0' && *s<='9')*goal=(uint16_t)(*goal*10u+*s++-'0');
    return !*s && *goal;
}
uint8_t st_ach_skin_badge(const STAchUI *u,const STAchView *v) ST_ACH_UI_BANKED {
    uint8_t id=nth(u,v,u->cursor);
    if(u->screen!=2u || id>=ST_ACH_COUNT || (entries[id].hidden && !bit(v->earned,id)))return ST_ACH_COUNT;
    return id;
}
void st_ach_skin_row(const STAchUI *u,const STAchView *v,uint8_t row,uint8_t tiles[20],uint8_t attrs[20]) ST_ACH_UI_BANKED {
    uint8_t i,cat,id,e,n,k,role,selected;uint16_t cur,goal;char text[21];const char *title;
    skin_init(tiles,attrs,ACH_BODY);
    if(row>=18u)return;
    if(!row){skin_header(tiles,attrs,u->screen==2u?"ACHIEVEMENT":"ACHIEVEMENTS");return;}
    if(row==17u){skin_footer(tiles,attrs,primary_action(u,v));return;}
    if(!u->screen){
        if(row==1u){st_ach_ui_row(u,v,1u,text);skin_text(tiles,1u,text,1u);return;}
        if(row==2u){skin_bar(tiles,attrs,earned_count(v),ST_ACH_COUNT);return;}
        if(row==3u){skin_rule(tiles,attrs);return;}
        if(row>=4u && !(row&1u)){
            cat=(row-4u)/2u;if(cat>=ST_ACH_UI_CATEGORIES)return;
            n=e=0u;for(i=0u;i<ST_ACH_COUNT;i++)if(category(i)==cat){++n;e+=bit(v->earned,i);}
            selected=cat==u->category;
            if(selected){memset(attrs,ACH_SELECTED,20u);tiles[0]=ACH_CURSOR;}
            tiles[1]=category_icons[cat];if(!selected)attrs[1]=ACH_GOLD;
            skin_text(tiles,3u,cat==0u?"First Steps":categories[cat],selected);
            text[0]=0;fraction(text,e,n);skin_text(tiles,(uint8_t)(20u-strlen(text)),text,0u);
        }
        return;
    }
    if(u->screen==1u){
        if(row==1u){skin_init(tiles,attrs,ACH_SELECTED);tiles[0]=category_icons[u->category];skin_text(tiles,2u,categories[u->category],1u);return;}
        if(row==2u){st_ach_ui_row(u,v,2u,text);skin_text(tiles,1u,text,0u);return;}
        if(row==15u){skin_rule(tiles,attrs);return;}
        if(row==16u){skin_text(tiles,1u,"Select: Filter",0u);return;}
        if(row<3u || row>14u)return;
        k=(uint8_t)((u->cursor/ST_ACH_UI_PAGE)*ST_ACH_UI_PAGE+(row-3u)/2u);id=nth(u,v,k);
        if(id>=ST_ACH_COUNT){if(row==3u)skin_text(tiles,1u,"No matching goals",0u);return;}
        e=bit(v->earned,id);selected=k==u->cursor;
        if(selected)memset(attrs,ACH_SELECTED,20u);
        title=entries[id].hidden&&!e?"???":entries[id].title;
        if(!((row-3u)&1u)){
            if(selected)tiles[0]=ACH_CURSOR;
            tiles[1]=e?ACH_CHECK:ACH_BOX;if(!selected)attrs[1]=e?ACH_EARNED:ACH_MUTED;
            skin_wrap_title(tiles,2u,title,0u,selected);
        }else{
            /* Even two-line names need an explicit status. The longest
             * wrapped suffix in the catalog is ten cells ("Prosperity"). */
            if(strlen(title)>18u){
                skin_wrap_title(tiles,2u,title,1u,selected);
                skin_text(tiles,14u,e?"Earned":"Locked",0u);
                if(e && !bit(v->acknowledged,id))tiles[13]=ACH_NEW;
            }else skin_text(tiles,2u,e?(bit(v->acknowledged,id)?"Earned":"Earned / NEW"):"Locked",0u);
            if(!selected)memset(attrs,e?ACH_EARNED:ACH_MUTED,20u);
        }
        return;
    }
    id=nth(u,v,u->cursor);if(id>=ST_ACH_COUNT)return;
    e=bit(v->earned,id);title=entries[id].hidden&&!e?"???":entries[id].title;
    if(row==1u || row==9u || row==15u){skin_rule(tiles,attrs);return;}
    if(row>=2u && row<=4u){
        for(i=0u;i<3u;i++){tiles[i]=ACH_BADGE_FIRST+(row-2u)*3u+i;attrs[i]=e?ACH_GOLD:ACH_MUTED;}
        if(row<4u)skin_wrap_title(tiles,4u,title,row-2u,1u);
        else {for(i=4u;i<20u;i++)attrs[i]=e?ACH_EARNED:ACH_GOLD;skin_text(tiles,4u,e?"EARNED":"NOT YET EARNED",1u);}
        return;
    }
    text[0]=0;role=detail(id,v,row,text);
    if(row==12u && !text[0]){
        text[0]=0;detail(id,v,11u,text);
        if(skin_fraction(text,&cur,&goal))skin_bar(tiles,attrs,cur,goal);
        else if(!strcmp(text,"Completed"))skin_bar(tiles,attrs,1u,1u);
        return;
    }
    if(role==3u)memset(attrs,ACH_EARNED,20u);
    else if(role==4u)memset(attrs,ACH_GOLD,20u);
    skin_text(tiles,0u,text,role==2u || role==3u || role==4u);
}
void st_ach_skin_toast(const STAchToast *t,const STAchView *v,uint8_t row,uint8_t tiles[20],uint8_t attrs[20]) ST_ACH_UI_BANKED {
    char text[21];skin_init(tiles,attrs,ACH_TOAST);
    if(!t->count || t->slot!=v->slot || row>=4u)return;
    if(!row){tiles[0]=ACH_TROPHY;skin_text(tiles,2u,t->count>1u?"2 ACHIEVEMENTS!":"ACHIEVEMENT!",1u);return;}
    st_ach_ui_toast_row(t,v,row,text);skin_text(tiles,0u,text,0u);
}
