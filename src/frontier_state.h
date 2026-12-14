/* The Broken Relay. Names, routes and economies live in ROM.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_FRONTIER_STATE_H
#define ST_FRONTIER_STATE_H
#include <stdint.h>
enum { F_CORE, F_HAVEN, F_VALE, F_CAIRN, F_EMBER, F_SPIRE, F_DAWN, F_PORTS };
enum { F_NONE, F_PATH, F_LIFE, F_SILENT, F_SHIELD };
enum { F_LEAD, F_SCAN, F_GATE, F_WARNING, F_CUT, F_RELAY, F_COUNCIL, F_WON, F_FAILED };
enum { F_LEAGUE, F_WARDENS, F_FREE };
enum { F_RACE, F_ALLY, F_BEATEN, F_SPARED, F_HOSTILE, F_FLED, F_DEAD };
enum { F_OPEN, F_RESCUE, F_SALVAGE, F_LOST };
enum { F_SURVEY=7, F_CRADLE, F_RIG };
#define F_BIT(i) (1u<<((i)-1u))
typedef struct {
    uint8_t attempted,clears,stories,explored;
    int32_t best[4];
    uint8_t results;
} STFrontierRecord;
typedef struct {
    STFrontierRecord record;
    uint8_t charter,stage,origin,gate,here,known,visited;
    uint8_t patron,rival,relation,race,standing[3];
    uint8_t turns,ember,passengers,relay,compact,proof,manifest,foe;
    uint8_t job,hops,scan,issuer,rotation,receipt;
    uint8_t stock[F_PORTS-1][10],restock;
    uint8_t finish,control,loss;
} STFrontier;
#endif
