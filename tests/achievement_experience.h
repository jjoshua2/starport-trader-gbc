/* Host-only presentation and optional legacy quest prototype. */
#ifndef ST_ACHIEVEMENT_EXPERIENCE_H
#define ST_ACHIEVEMENT_EXPERIENCE_H
#include "save_codec.h"
#include "achievement_ui.h"
#define ST_ACH_CATEGORIES 7u
#define ST_ACH_COLUMNS 20u
#define ST_ACH_PAGE_ROWS 8u
#define ST_LEGACY_REWARD 600u
typedef struct {
    uint8_t earned,total,count,ids[ST_ACH_PAGE_ROWS];
    char rows[ST_ACH_PAGE_ROWS][ST_ACH_COLUMNS+1u];
} STAchievementPage;
void st_ach_page(const STAchievementState *s,uint8_t category,unsigned page,STAchievementPage *out);
unsigned st_ach_progress(const STAchievementState *s,const STGame *g,unsigned id,unsigned *goal);
void st_ach_view(STAchView *out,const STAchievementState *s,const STGame *g,uint16_t moon_wins,uint8_t slot);
uint8_t st_ach_notice_safe(const STGame *g);
uint8_t st_legacy_offer(STAchievementState *s,const STGame *g,const volatile uint8_t *ram);
uint8_t st_legacy_headline(const STAchievementState *s,char out[96]);
uint8_t st_legacy_read(STAchievementState *s,const STGame *g);
uint8_t st_legacy_accept(STAchievementState *s,const STGame *g);
uint8_t st_legacy_advance(STAchievementState *s,STGame *g);
#endif
