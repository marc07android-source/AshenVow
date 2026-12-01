#ifndef BOSS2_H
#define BOSS2_H
#include "game.h"
enum { M_NONE, M_LEAP, M_DASH, M_FAN, M_LOB, M_RING, M_RAIN, M_CHASE, M_WAVE, M_BEAM, M_BOOMER,
       M_SUMMON, M_BLINK, M_BURROW, M_HOPS, M_BREATH, M_BUBBLE,
       /* Act II */
       M_SPIRAL, M_CROSS, M_SEEK, M_GEYSER, M_PILLARS, M_ORBIT, M_ZIGZAG, M_MIRROR, M_PINCER, M_COUNT };
int  boss2_heavy(void);          /* is the boss itself hitting hard right now? */
void boss3_draw(float x, float y, int flash, int tell);
void boss2_reset(void);
void boss2_update(void);
void boss2_draw(float x, float y, int flash, int tell);
#endif
