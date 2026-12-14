/* Public government/scenario activity descriptions from Palm Global.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Each renderer keeps its own bank-local table. Never return one of these
 * pointers across a ROM bank switch. These describe the public baseline,
 * not the difficulty, ship, record or quest modifiers of a contact roll.
 */
#ifndef ST_PUBLIC_ACTIVITY_H
#define ST_PUBLIC_ACTIVITY_H
static const char *const st_public_activity[]={
    "Absent","Minimal","Few","Some","Moderate","Many","Abundant","Swarms","Extreme"
};
#endif
