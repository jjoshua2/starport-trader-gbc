/* Emulator-only stage markers. Never enabled in a shipping build. */
#ifndef ST_INTERACTION_PROFILE_H
#define ST_INTERACTION_PROFILE_H
#ifdef ST_INTERACTION_PROFILE
#define ST_PROFILE_POINT(name) void st_profile_##name(void){__asm nop __endasm;}
#define ST_PROFILE_MARK(name) st_profile_##name()
#else
#define ST_PROFILE_POINT(name)
#define ST_PROFILE_MARK(name) ((void)0)
#endif
#endif
