#ifndef RELICS_H
#define RELICS_H
#include "game.h"
enum { RL_QUILL, RL_TINDER, RL_DEEPLAMP, RL_KNOT, RL_HUSK, RL_MAGNET, RL_SKIP, RL_ANVIL, RL_COIL,
       RL_BRIGHT, RL_FRUGAL, RL_LASTLIGHT, RL_GLEANER, RL_STEADY, RL_RESOLVE, RL_MOTH, RL_WISP, RL_TWIN, RELIC_COUNT };
typedef struct { const char *name, *line; int cost; } Relic;
extern const Relic RELICS[RELIC_COUNT];

int  has(int relic);                 /* equipped (Adventure only) */
int  notch_total(void);
int  notch_used(void);
int  stat_maxhp(void);
int  stat_maxsoul(void);
int  stat_nail(void);                /* damage of one ordinary slash */
int  stat_soulcost(void);
int  stat_soulgain(void);
int  stat_spell(int base);
void stats_apply(void);
void give_cinders(int n, float x, float y);
void pickup(int kind, int arg);      /* shows the "found" popup */

void relics_update(void);            /* SC_RELICS */
void shop_update(void);              /* SC_SHOP and SC_SMITH */
void draw_relics_screen(void);
void draw_shop_screen(void);
void draw_found_screen(void);
#endif
