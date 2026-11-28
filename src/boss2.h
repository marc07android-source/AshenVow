#ifndef BOSS2_H
#define BOSS2_H
#include "game.h"
enum { M_NONE, M_LEAP, M_DASH, M_FAN, M_LOB, M_RING, M_RAIN, M_CHASE, M_WAVE, M_BEAM, M_BOOMER,
       M_SUMMON, M_BLINK, M_BURROW, M_HOPS, M_BREATH, M_BUBBLE, M_COUNT };
void boss2_reset(void);
void boss2_update(void);
void boss2_draw(float x, float y, int flash, int tell);
#endif
