/* Projected native 160x144 GBC map: coordinate and fuel range invariants. */
#include "map_projection.h"
#include <assert.h>
#include <stdio.h>
static STGame game;
int main(void){
    uint8_t i,old,neighbor=ST_SYSTEMS;
    assert(st_game_new(&game,0xCAFE1234UL,2));
    for(i=0;i<ST_SYSTEMS;i++){
        const STSystem *s=&game.galaxy.systems[i];
        assert(st_map_column(s)>=ST_MAP_X0);
        assert(st_map_column(s)<ST_MAP_X0+ST_MAP_COLUMNS);
        assert(st_map_row(s)>=ST_MAP_Y0);
        assert(st_map_row(s)<ST_MAP_Y0+ST_MAP_ROWS);
        if(st_map_is_reachable(&game,i))neighbor=i;
    }
    assert(neighbor<ST_SYSTEMS);
    assert(!st_map_is_reachable(&game,game.current));
    assert(!st_map_is_reachable(&game,ST_SYSTEMS));
    old=game.current;
    game.current=game.galaxy.wormholes[0];
    game.fuel=0;
    assert(st_map_is_reachable(&game,game.galaxy.wormholes[1]));
    assert(!st_map_is_reachable(&game,game.galaxy.wormholes[0]));
    game.current=old;
    printf("PASS: all 120 planet map coordinates and fuel-limited / wormhole navigation\n");
    return 0;
}
