/* Source: Space Trader 1.2.2 Src/Global.c (Pieter Spronck).
 * License: GPL-2.0-or-later. Original numbers retained exactly.
 */
#include "ship_catalog.h"
const STShipType st_shiptypes[ST_SHIPS] = {
    { "Flea", 10, 0, 0, 0, 1, 20, 4, 1, 2000, 5, 2, 25, -1, -1, 0, 1, 0 },
    { "Gnat", 15, 1, 0, 1, 1, 14, 5, 2, 10000, 50, 28, 100, 0, 0, 0, 1, 1 },
    { "Firefly", 20, 1, 1, 1, 1, 17, 5, 3, 25000, 75, 20, 100, 0, 0, 0, 1, 1 },
    { "Mosquito", 15, 2, 1, 1, 1, 13, 5, 5, 30000, 100, 20, 100, 0, 1, 0, 1, 1 },
    { "Bumblebee", 25, 1, 2, 2, 2, 15, 5, 7, 60000, 125, 15, 100, 1, 1, 0, 1, 2 },
    { "Beetle", 50, 0, 1, 1, 3, 14, 5, 10, 80000, 50, 3, 50, -1, -1, 0, 1, 2 },
    { "Hornet", 20, 3, 2, 1, 2, 16, 6, 15, 100000, 200, 6, 150, 2, 3, 1, 2, 3 },
    { "Grasshopper", 30, 2, 2, 3, 3, 15, 6, 15, 150000, 300, 2, 150, 3, 4, 2, 3, 3 },
    { "Termite", 60, 1, 3, 2, 3, 13, 7, 20, 225000, 300, 2, 200, 4, 5, 3, 4, 4 },
    { "Wasp", 35, 3, 2, 2, 3, 14, 7, 20, 300000, 500, 2, 200, 5, 6, 4, 5, 4 },
    { "Space monster", 0, 3, 0, 0, 1, 1, 8, 1, 500000, 0, 0, 500, 8, 8, 8, 1, 4 },
    { "Dragonfly", 0, 2, 3, 2, 1, 1, 8, 1, 500000, 0, 0, 10, 8, 8, 8, 1, 1 },
    { "Mantis", 0, 3, 1, 3, 3, 1, 8, 1, 500000, 0, 0, 300, 8, 8, 8, 1, 2 },
    { "Scarab", 20, 2, 0, 0, 2, 1, 8, 1, 500000, 0, 0, 400, 8, 8, 8, 1, 3 },
    { "Bottle", 0, 0, 0, 0, 0, 1, 8, 1, 100, 0, 0, 10, 8, 8, 8, 1, 1 }
};
const STWeaponType st_weapons[ST_WEAPONS] = {
    { "Pulse laser", 15, 2000, 5, 50 },
    { "Beam laser", 25, 12500, 6, 35 },
    { "Military laser", 35, 35000, 7, 15 },
    { "Morgan's laser", 85, 50000, 8, 0 }
};
const STShieldType st_shields[ST_SHIELDS] = {
    { "Energy shield", 100, 5000, 5, 70 },
    { "Reflective shield", 200, 20000, 6, 30 },
    { "Lightning shield", 350, 45000, 8, 0 }
};
const STGadgetType st_gadgets[ST_GADGETS] = {
    { "5 extra cargo bays", 2500, 4, 35 },
    { "Auto-repair system", 7500, 5, 20 },
    { "Navigating system", 15000, 6, 20 },
    { "Targeting system", 25000, 6, 20 },
    { "Cloaking device", 100000, 7, 5 },
    { "Fuel compactor", 30000, 8, 0 },
#ifdef ST_ACHIEVEMENT_REVIEW
    { "Smuggler's hold", 20000, 5, 0 },
    { "Survey array", 800, 0, 0 },
    { "Rescue cradle", 900, 0, 0 },
    { "Salvage rig", 1200, 0, 0 },
#endif
};
