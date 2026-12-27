/* Original Space Trader shipyard / equipment regression tests.
 * Original economic constants (C) Pieter Spronck, GPL-2.0-or-later.
 */
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;

static void fresh(void){
    /* Retain the original test's Trader=3 by making a valid 20-point commander. */
    assert(st_game_new_commander(&g,0x22446688UL,2,6,6,3,5));
    g.galaxy.systems[g.current].market.tech=7;
    g.credits=500000UL;
}
static void check_preview(void){
    STGame before;
    uint8_t expected,actual,cat,item,variant;
    for(variant=0u;variant<5u;++variant){
        fresh();
        if(variant==1u)g.galaxy.systems[g.current].market.tech=0u;
        if(variant==2u)g.credits=0u;
        if(variant==3u)g.debt=1u;
        if(variant==4u)assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,ST_GADGET_AUTO_REPAIR)==ST_TRADE_OK);
        for(cat=0u;cat<=ST_EQUIP_GADGET+1u;++cat){
            for(item=0u;item<=ST_GADGETS;++item){
                memcpy(&before,&g,sizeof(g));
                expected=st_game_equipment_buy_status(&g,cat,item);
                assert(!memcmp(&g,&before,sizeof(g)));
                actual=st_game_buy_equipment(&g,cat,item);
                assert(actual==expected);
                if(actual!=ST_TRADE_OK)assert(!memcmp(&g,&before,sizeof(g)));
                memcpy(&g,&before,sizeof(g));
            }
        }
    }
}
static void check_sale_quote(void){
    STGame before;
    uint8_t cat,slot,variant,status;
    uint32_t refund;
    for(variant=0u;variant<4u;variant++){
        fresh();
        assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
        g.weapon[0]=1;g.shield[0]=0;g.shield_strength[0]=22u;
        g.gadget[0]=ST_GADGET_EXTRA_BAYS;
        if(variant==1u)g.cargo[0]=23u;
        if(variant==2u)g.credits=ST_MAX_CREDITS-1u;
        if(variant==3u)g.gadget[0]=ST_GADGET_FUEL_COMPACTOR;
        for(cat=0u;cat<=ST_EQUIP_GADGET+1u;cat++)for(slot=0u;slot<=ST_SLOTS;slot++){
            before=g;
            status=st_game_equipment_sell_quote(&g,cat,slot,&refund);
            assert(!memcmp(&before,&g,sizeof(g)));
            assert(st_game_sell_equipment(&g,cat,slot)==status);
            if(status==ST_TRADE_OK)assert(g.credits-before.credits==refund);
            else assert(!refund && !memcmp(&before,&g,sizeof(g)));
            g=before;
        }
    }
}
static void expect_ship_offer(uint8_t next,uint8_t keep,uint8_t status,int32_t expected){
    STGame before=g;
    int32_t delta=INT32_MIN;
    assert(st_game_ship_offer(&g,next,keep,&delta)==status);
    assert(delta==expected && !memcmp(&before,&g,sizeof(g)));
}
static void check_ship_reserve(void){
    STGame before;
    uint8_t keep;
    for(keep=0u;keep<=1u;keep++){
        /* A full Firefly is worth 18,750 for insurance. Keeping Morgan's
         * laser adds 37,500. Apply the 25% no-claim discount in that case. */
        uint32_t fee=keep?105u:46u,cost=keep?16750UL:15250UL;
        fresh();
        g.services.escape_pod=g.services.insurance=1u;
        g.preferences|=ST_PREF_RESERVE;
        if(keep){g.weapon[0]=ST_BUYABLE_WEAPONS;g.services.no_claim=25u;}
        g.credits=cost+fee-1u;
        assert(st_game_next_service_cost(&g)<fee);
        before=g;
        expect_ship_offer(2u,keep,ST_TRADE_NO_FUNDS,(int32_t)cost);
        assert(st_game_purchase_ship_selected(&g,2u,keep)==ST_TRADE_NO_FUNDS);
        assert(!memcmp(&before,&g,sizeof(g)));
        ++g.credits;
        expect_ship_offer(2u,keep,ST_TRADE_OK,(int32_t)cost);
        assert(st_game_purchase_ship_selected(&g,2u,keep)==ST_TRADE_OK);
        assert(g.services.escape_pod && g.services.insurance);
        assert(g.credits==fee && st_game_next_service_cost(&g)==fee);
        g=before;
        g.preferences&=~ST_PREF_RESERVE;
        g.credits=cost;
        expect_ship_offer(2u,keep,ST_TRADE_OK,(int32_t)cost);
        assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK && !g.credits);
    }
}
static void check_equipment_reserve(void){
    STGame before;
    const uint8_t item=ST_GADGET_CLOAKING;
    /* Trader 3 pays 97,000. Insured value rises from 9,000 to 84,000. */
    fresh();
    g.services.escape_pod=g.services.insurance=1u;
    g.preferences|=ST_PREF_RESERVE;
    g.credits=97000UL+209u;
    assert(st_game_next_service_cost(&g)==22u);
    before=g;
    assert(st_game_equipment_buy_status(&g,ST_EQUIP_GADGET,item)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&before,&g,sizeof(g)));
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,item)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&before,&g,sizeof(g)));
    ++g.credits;
    assert(st_game_equipment_buy_status(&g,ST_EQUIP_GADGET,item)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,item)==ST_TRADE_OK);
    assert(g.credits==210u && g.credits==st_game_next_service_cost(&g));
    g=before;
    g.preferences&=~ST_PREF_RESERVE;
    g.credits=97000UL;
    assert(st_game_equipment_buy_status(&g,ST_EQUIP_GADGET,item)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,item)==ST_TRADE_OK && !g.credits);
}
static void check_ship_refund(void){
    STGame before;
    uint8_t room;
    for(room=0u;room<=1u;room++){
        fresh();
        g.credits=ST_MAX_CREDITS-room;
        before=g;
        expect_ship_offer(0u,0u,ST_TRADE_OK,-(int32_t)room);
        assert(st_game_ship_delta(&g,0u)==-(int32_t)room);
        assert(!memcmp(&before,&g,sizeof(g)));
        assert(st_game_purchase_ship(&g,0u)==ST_TRADE_OK);
        assert(g.ship_type==0u && g.credits==ST_MAX_CREDITS);
        /* Apply the cap after computing the selected transfer. Selling the
         * compactor refunds 5,750, keeping both still costs 16,750. */
        g=before;
        g.weapon[0]=ST_BUYABLE_WEAPONS;
        g.gadget[0]=ST_GADGET_FUEL_COMPACTOR;
        g.fuel=st_game_fuel_tanks(&g);
        assert(st_game_ship_delta(&g,2u)==16750L);
        expect_ship_offer(2u,1u,ST_TRADE_OK,-(int32_t)room);
        assert(st_game_ship_delta_selected(&g,2u,1u)==-(int32_t)room);
        assert(st_game_purchase_ship_selected(&g,2u,1u)==ST_TRADE_OK);
        assert(g.credits==ST_MAX_CREDITS && g.weapon[0]==ST_BUYABLE_WEAPONS && g.gadget[0]==-1);
    }
}
/* Og's original reward is repeatable while a shield slot remains free.
 * Obtain every rare shield through that helper, rather than inventing
 * a duplicate equipment state. Distinct remaining charges expose any
 * accidental reordering during the later transfer. */
static void rare_shields(uint8_t count,uint8_t ordinary_first){
    uint8_t home,i,reward;
    fresh();home=g.current;
    assert(st_game_purchase_ship(&g,count+ordinary_first>2u?8u:4u)==ST_TRADE_OK);
    if(ordinary_first)assert(st_game_buy_equipment(&g,ST_EQUIP_SHIELD,0u)==ST_TRADE_OK);
    g.current=70u;st_game_mark_visited(&g,g.current);st_game_quotes(&g);
    for(reward=0u;reward<count;reward++){
        /* One salvaged unit of every good is legal cargo for the reward. */
        for(i=0u;i<ST_GOODS;i++)g.cargo[i]=1u;
        assert(st_game_og_reward(&g));
        assert(!st_game_hold(&g));
    }
    for(i=0u;i<count;i++){
        assert(g.shield[ordinary_first+i]==ST_BUYABLE_SHIELDS);
        g.shield_strength[ordinary_first+i]=(uint16_t)(111u*(i+1u));
    }
    g.current=home;st_game_quotes(&g);
}
static void check_rare_shield_transfers(void){
    static const uint8_t destinations[]={0u,2u,6u,8u};
    STGame before;
    uint8_t count,capacity,keep,i,next,retained,status;
    int32_t sold,delta;
    for(count=1u;count<=3u;count++){
        rare_shields(count,0u);before=g;
        for(capacity=0u;capacity<=3u;capacity++){
            next=destinations[capacity];retained=count<capacity?count:capacity;
            assert(st_shiptypes[next].shield_slots==capacity);
            assert(st_game_ship_transfer_count(&g,next,ST_EQUIP_SHIELD)==retained);
            assert(st_game_ship_transfer_mask(&g,next)==(retained?2u:0u));
            /* A partial transfer is available, but does not fit ALL gear. */
            assert(st_game_ship_gear_fits(&g,next)==(count<=capacity));
            for(keep=0u;keep<=2u;keep+=2u){
                if(next==g.ship_type || (keep && !retained)){
                    status=next==g.ship_type?ST_TRADE_UNAVAILABLE:ST_TRADE_NO_SLOT;
                    expect_ship_offer(next,keep,status,0L);
                    assert(st_game_purchase_ship_selected(&g,next,keep)==status);
                    assert(!memcmp(&g,&before,sizeof(g)));
                    continue;
                }
                assert(st_game_ship_offer(&g,next,0u,&sold)==ST_TRADE_OK);
                assert(!memcmp(&g,&before,sizeof(g)));
                /* The excess copies retain their ordinary sale value;
                 * each kept copy cancels exactly its 33,750-credit refund. */
                delta=sold+(keep?(int32_t)retained*33750L:0L);
                expect_ship_offer(next,keep,ST_TRADE_OK,delta);
                assert(st_game_purchase_ship_selected(&g,next,keep)==ST_TRADE_OK);
                assert(g.ship_type==next && (int32_t)g.credits==(int32_t)before.credits-delta);
                for(i=0u;i<ST_SLOTS;i++){
                    assert(g.shield[i]==(keep && i<retained?(int8_t)ST_BUYABLE_SHIELDS:-1));
                    assert(g.shield_strength[i]==(keep && i<retained?before.shield_strength[i]:0u));
                }
                g=before;
            }
        }
        assert(!st_game_ship_transfer_count(&g,ST_BUYABLE_SHIPS,ST_EQUIP_SHIELD));
        assert(!st_game_ship_transfer_count(&g,g.ship_type,ST_EQUIP_GADGET+1u));
        assert(!st_game_ship_gear_fits(&g,ST_BUYABLE_SHIPS));
    }
    /* Ordinary equipment before the two rares must be sold, while the
     * first rare and its remaining charge move into the sole new slot. */
    rare_shields(2u,1u);
    assert(st_game_ship_transfer_count(&g,2u,ST_EQUIP_SHIELD)==1u);
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
    assert(g.shield[0]==ST_BUYABLE_SHIELDS && g.shield_strength[0]==111u);
    assert(g.shield[1]==-1 && !g.shield_strength[1]);
}
static void check_partial_shield_value(void){
    STGame before,direct;
    uint32_t credits;
    uint8_t room;
    /* A default partial transfer must equal explicitly selling only the
     * excess shield first. Neither path duplicates gear or sale proceeds. */
    rare_shields(2u,0u);before=g;
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);direct=g;
    g=before;
    assert(st_game_sell_equipment(&g,ST_EQUIP_SHIELD,1u)==ST_TRADE_OK);
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
    assert(!memcmp(&g,&direct,sizeof(g)));
    for(room=0u;room<=1u;room++){
        g=before;g.credits=ST_MAX_CREDITS-room;
        expect_ship_offer(2u,2u,ST_TRADE_OK,-(int32_t)room);
        assert(st_game_purchase_ship_selected(&g,2u,2u)==ST_TRADE_OK);
        assert(g.credits==ST_MAX_CREDITS && g.shield[0]==ST_BUYABLE_SHIELDS);
        assert(g.shield_strength[0]==111u && g.shield[1]==-1);
    }
    /* A three-to-two transfer still obeys debt, cash and post-purchase
     * insurance reserves. Trader 3 pays 88,500; 25% no-claim reduces the
     * new Wasp + two Lightning Shields premium from 731 to 548. */
    rare_shields(3u,0u);g.debt=1u;before=g;
    expect_ship_offer(9u,2u,ST_TRADE_DEBT,88500L);
    assert(st_game_purchase_ship_selected(&g,9u,2u)==ST_TRADE_DEBT);
    assert(!memcmp(&g,&before,sizeof(g)));
    g.debt=0u;g.credits=88499UL;before=g;
    expect_ship_offer(9u,2u,ST_TRADE_NO_FUNDS,88500L);
    assert(st_game_purchase_ship_selected(&g,9u,2u)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&g,&before,sizeof(g)));
    g.services.escape_pod=g.services.insurance=1u;g.services.no_claim=25u;
    g.preferences|=ST_PREF_RESERVE;g.credits=88500UL+547u;before=g;
    expect_ship_offer(9u,2u,ST_TRADE_NO_FUNDS,88500L);
    assert(st_game_purchase_ship_selected(&g,9u,2u)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&g,&before,sizeof(g)));
    ++g.credits;
    expect_ship_offer(9u,2u,ST_TRADE_OK,88500L);
    assert(st_game_purchase_ship_selected(&g,9u,2u)==ST_TRADE_OK);
    assert(g.credits==548u && st_game_next_service_cost(&g)==548u);
    assert(g.shield_strength[0]==111u && g.shield_strength[1]==222u && !g.shield_strength[2]);
    /* Keeping both copies through a complete hull cycle still costs the
     * original 22% spread on the 60,000 + 225,000-credit hulls. */
    rare_shields(2u,0u);credits=g.credits;
    assert(st_game_purchase_ship(&g,8u)==ST_TRADE_OK);
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
    assert(g.credits==credits-62700UL && g.shield[0]==ST_BUYABLE_SHIELDS && g.shield[1]==ST_BUYABLE_SHIELDS);
}
static void check_comparisons(void){
    STGame before,after;
    int8_t gear[ST_SLOTS];
    uint8_t hull,keep,difficulty,item,skill;
    fresh();
    g.ship_type=ST_SHIP_GRASSHOPPER;
    g.gadget[0]=ST_GADGET_EXTRA_BAYS;
    g.gadget[1]=ST_GADGET_FUEL_COMPACTOR;
    g.campaign.medicine=1u;
    before=g;
    for(hull=0u;hull<ST_BUYABLE_SHIPS;hull++)for(keep=0u;keep<8u;keep++){
        if(keep&~st_game_ship_transfer_mask(&g,hull))continue;
        st_ship_planned_gadgets(&g,hull,keep,gear);
        assert(!memcmp(&before,&g,sizeof(g)));
        after=g;
        if(hull!=g.ship_type)assert(st_game_purchase_ship_selected(&after,hull,keep)==ST_TRADE_OK);
        assert(!memcmp(gear,after.gadget,ST_SLOTS));
        assert(st_loadout_bays(&g,hull,gear)==st_game_cargo_bays(&after));
        assert(st_loadout_fuel(hull,gear)==st_game_fuel_tanks(&after));
    }
    fresh();
    g.ship_type=ST_SHIP_GRASSHOPPER;
    g.commander_pilot=1u;
    g.gadget[0]=ST_GADGET_CLOAKING;
    for(difficulty=0u;difficulty<=4u;difficulty++){
        g.difficulty=difficulty;
        for(item=ST_GADGET_AUTO_REPAIR;item<=ST_GADGET_TARGETING;item++){
            after=g;
            assert(st_game_buy_equipment(&after,ST_EQUIP_GADGET,item)==ST_TRADE_OK);
            memcpy(gear,g.gadget,ST_SLOTS);
            gear[1]=item;
            for(skill=0u;skill<4u;skill++)
                assert(st_loadout_skill(&g,skill,gear)==st_game_effective_skill(&after,skill));
        }
    }
    g.difficulty=4u;
    memset(gear,-1,sizeof(gear));
    assert(st_game_effective_skill(&g,ST_SKILL_PILOT)==2u);
    assert(st_loadout_skill(&g,ST_SKILL_PILOT,gear)==1u);
}

int main(void){
    check_comparisons();
    uint8_t i;
    int32_t delta;
    check_preview();
    check_sale_quote();
    check_ship_reserve();
    check_equipment_reserve();
    check_ship_refund();
    check_rare_shield_transfers();
    check_partial_shield_value();
    fresh();
    assert(g.ship_type==ST_SHIP_GNAT);
    assert(g.trader_skill==3);
    assert(g.fuel==14 && g.hull==100);
    assert(st_game_cargo_bays(&g)==15);
    assert(st_game_fuel_cost(&g)==2);
    assert(g.weapon[0]==0 && g.weapon[1]==-1);
    assert(st_game_ship_tradein(&g)==9000);
    assert(st_game_ship_delta(&g,2)==15250);
    assert(st_game_ship_delta(&g,1)==0);
    assert(st_game_purchase_ship(&g,15)==ST_TRADE_UNAVAILABLE);
    assert(st_game_purchase_ship(&g,1)==ST_TRADE_UNAVAILABLE);
    g.galaxy.systems[g.current].market.tech=4;
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_UNAVAILABLE);
    g.galaxy.systems[g.current].market.tech=7;
    g.credits=15000;
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_NO_FUNDS);
    assert(g.ship_type==1 && g.credits==15000);
    g.credits=500000;
    delta=st_game_ship_delta(&g,2);
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_OK);
    assert(g.ship_type==2 && g.credits==500000UL-(uint32_t)delta);
    assert(st_game_cargo_bays(&g)==20 && st_game_fuel_tanks(&g)==17);
    assert(st_game_fuel_cost(&g)==3);
    assert(g.hull==100 && g.fuel==17);
    for(i=0;i<ST_SLOTS;i++){
        assert(g.weapon[i]==-1 && g.shield[i]==-1 && g.gadget[i]==-1);
    }
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,1)==ST_TRADE_OK);
    assert(g.weapon[0]==1);
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,0)==ST_TRADE_NO_SLOT);
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,3)==ST_TRADE_UNAVAILABLE);
    assert(st_game_sell_equipment(&g,ST_EQUIP_WEAPON,0)==ST_TRADE_OK);
    assert(g.weapon[0]==-1);
    assert(st_game_buy_equipment(&g,ST_EQUIP_SHIELD,0)==ST_TRADE_OK);
    assert(g.shield[0]==0 && g.shield_strength[0]==100);
    assert(st_game_sell_equipment(&g,ST_EQUIP_SHIELD,0)==ST_TRADE_OK);
    assert(g.shield[0]==-1 && g.shield_strength[0]==0);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,ST_GADGET_EXTRA_BAYS)==ST_TRADE_OK);
    assert(st_game_cargo_bays(&g)==25);
    g.cargo[0]=23;
    assert(st_game_sell_equipment(&g,ST_EQUIP_GADGET,0)==ST_TRADE_NO_SPACE);
    assert(g.gadget[0]==0);
    g.cargo[0]=0;
    assert(st_game_sell_equipment(&g,ST_EQUIP_GADGET,0)==ST_TRADE_OK);
    assert(st_game_cargo_bays(&g)==20);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,5)==ST_TRADE_UNAVAILABLE);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,99)==ST_TRADE_UNAVAILABLE);
    g.hull=50;
    g.credits=10;
    assert(st_game_repair(&g,50)==ST_TRADE_OK);
    assert(g.hull==60 && g.credits==0);
    assert(st_game_repair(&g,1)==ST_TRADE_NO_FUNDS);
    g.credits=1000;
    assert(st_game_repair(&g,1000)==ST_TRADE_OK);
    assert(g.hull==100);
    assert(st_game_repair(&g,1)==ST_TRADE_NONE);
    fresh();
    assert(st_game_purchase_ship(&g,0)==ST_TRADE_OK);
    assert(g.ship_type==0 && st_game_cargo_bays(&g)==10);
    assert(st_game_fuel_tanks(&g)==20 && st_game_fuel_cost(&g)==1);
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,0)==ST_TRADE_NO_SLOT);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,0)==ST_TRADE_NO_SLOT);
    fresh();
    /* Original ship trade-in includes purchase cost basis, then clears cargo. */
    g.cargo[0]=2;g.cost_basis[0]=64;
    assert(st_game_ship_tradein(&g)==9064);
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_OK);
    assert(g.cargo[0]==0 && g.cost_basis[0]==0);
    fresh();
    g.weapon[0]=ST_BUYABLE_WEAPONS;
    g.gadget[0]=ST_GADGET_FUEL_COMPACTOR;
    g.fuel=st_game_fuel_tanks(&g);
    assert(!st_game_ship_gear_fits(&g,0u));
    assert(st_game_ship_transfer_mask(&g,0u)==0u);
    assert(st_game_purchase_ship_selected(&g,0u,1u)==ST_TRADE_NO_SLOT);
    assert(g.credits==500000UL && g.ship_type==ST_SHIP_GNAT &&
           g.weapon[0]==ST_BUYABLE_WEAPONS && g.gadget[0]==ST_GADGET_FUEL_COMPACTOR);
    /* The Flea can be bought by explicitly selling gear that won't fit. */
    {STGame original=g;
     delta=st_game_ship_delta(&g,0u);assert(delta<0);
     assert(st_game_purchase_ship(&g,0u)==ST_TRADE_OK);
     assert(g.credits==500000UL+(uint32_t)(-delta) && g.weapon[0]==-1 && g.gadget[0]==-1);
     g=original;
     /* Keep only Morgan's laser; compactor receives its ordinary trade-in credit. */
     assert(st_game_ship_delta_selected(&g,2u,1u)==-5750L);
     assert(st_game_purchase_ship_selected(&g,2u,1u)==ST_TRADE_OK);
     assert(g.credits==505750UL && g.weapon[0]==ST_BUYABLE_WEAPONS && g.gadget[0]==-1 && g.fuel==17u);
     g=original;
     /* Palm's 33333+20000 fees create a 5634-credit swap profit at Trader 3.
      * Retaining full trade-in value makes an identical cycle lose 7700. */
     assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
     assert(st_game_purchase_ship(&g,1u)==ST_TRADE_OK);
     assert(g.credits==492300UL && g.weapon[0]==ST_BUYABLE_WEAPONS && g.gadget[0]==ST_GADGET_FUEL_COMPACTOR);
     g=original;
    }
    /* Retention gives no trade-in credit for the special items. */
    assert(st_game_ship_delta(&g,2u)==16750L);
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
    assert(g.credits==483250UL && g.weapon[0]==ST_BUYABLE_WEAPONS &&
           g.gadget[0]==ST_GADGET_FUEL_COMPACTOR && g.fuel==18u);
    g.shield[0]=ST_BUYABLE_SHIELDS;
    g.shield_strength[0]=123u;
    assert(st_game_ship_gear_fits(&g,3u));
    assert(st_game_purchase_ship(&g,3u)==ST_TRADE_OK);
    assert(g.shield[0]==ST_BUYABLE_SHIELDS && g.shield_strength[0]==123u);
    fresh();
    /* Original DetermineShipPrices replaces an exact zero base delta by 1. */
    g.cargo[0]=1u;g.cost_basis[0]=15250u;
    assert(st_game_ship_delta(&g,2u)==1L);
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK && g.credits==499999UL);
    /* A base-price credit from selling rare gear must not disguise a paid
     * upgrade when that gear is retained. Reject without mutation. */
    fresh();g.weapon[0]=ST_BUYABLE_WEAPONS;g.debt=1u;
    expect_ship_offer(2u,1u,ST_TRADE_DEBT,16750L);
    assert(st_game_ship_delta_selected(&g,2u,0u)==-20750L);
    assert(st_game_ship_delta_selected(&g,2u,1u)==16750L);
    {STGame before=g;
     assert(st_game_purchase_ship_selected(&g,2u,1u)==ST_TRADE_DEBT);
     assert(!memcmp(&before,&g,sizeof(g)));}
    /* Debt prohibits paid upgrades, not a sale/trade-down returning credits. */
    fresh();
    g.debt=1u;
    assert(st_game_ship_delta(&g,2)>0);
    assert(st_game_purchase_ship(&g,2)==ST_TRADE_DEBT);
    assert(g.ship_type==ST_SHIP_GNAT && g.credits==500000UL && g.debt==1u);
    assert(st_game_buy_equipment(&g,ST_EQUIP_GADGET,ST_GADGET_EXTRA_BAYS)==ST_TRADE_DEBT);
    assert(g.gadget[0]==-1 && g.credits==500000UL);
    delta=st_game_ship_delta(&g,0);
    assert(delta<0);
    assert(st_game_purchase_ship(&g,0)==ST_TRADE_OK);
    assert(g.credits==500000UL+(uint32_t)(-delta) && g.debt==1u);
    puts("PASS: 10 purchasable ships, prices, restrictions, 3 equipment categories, repairs, fuel, trade-in and cargo reset");
    return 0;
}
