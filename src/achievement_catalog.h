/* Shared achievement IDs. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_CATALOG_H
#define ST_ACHIEVEMENT_CATALOG_H
#define ST_ACH_MASK_BYTES 8u
#define ST_ACH_COUNT 64u
#define ST_ACH_MOONSHOT_DAYS 200u
enum {
#define ST_ACH(id,symbol,title,requirement,hidden,story) ST_ACH_##symbol=id,
#include "achievement_catalog.def"
#undef ST_ACH
};
#endif
