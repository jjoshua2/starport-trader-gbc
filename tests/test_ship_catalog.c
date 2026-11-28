#include "ship_catalog.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
    uint8_t i;
    assert(strcmp(st_shiptypes[0].name,"Flea")==0);
    assert(strcmp(st_shiptypes[1].name,"Gnat")==0);
    assert(strcmp(st_shiptypes[9].name,"Wasp")==0);
    assert(strcmp(st_shiptypes[14].name,"Bottle")==0);
    assert(st_shiptypes[1].cargo_bays==15);
    assert(st_shiptypes[1].fuel_tanks==14);
    assert(st_shiptypes[1].fuel_cost==2);
    assert(st_shiptypes[1].occurrence==28);
    assert(st_shiptypes[1].hull_strength==100);
    assert(st_shiptypes[0].fuel_tanks==20);
    assert(st_shiptypes[5].cargo_bays==50);
    assert(st_shiptypes[8].cargo_bays==60);
    assert(st_shiptypes[9].price==300000UL);
    assert(st_shiptypes[10].price==500000UL);
    assert(st_weapons[0].power==15 && st_weapons[0].price==2000UL);
    assert(st_shields[1].power==200 && st_shields[1].price==20000UL);
    assert(st_gadgets[0].price==2500UL);
    assert(st_gadgets[5].price==30000UL);
    for(i=0;i<ST_BUYABLE_SHIPS;i++){
        assert(st_shiptypes[i].fuel_tanks>0 && st_shiptypes[i].cargo_bays>0);
        assert(st_shiptypes[i].price>=2000 && st_shiptypes[i].price<=300000);
        assert(st_shiptypes[i].weapon_slots<=3 && st_shiptypes[i].shield_slots<=3 && st_shiptypes[i].gadget_slots<=3);
        assert(st_shiptypes[i].min_tech<=7);
    }
    puts("PASS: original 15 ships, 4 weapons, 3 shields, 6 gadgets and equipment constraints");
    return 0;
}
