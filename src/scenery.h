/* Backdrops and terrain. Everything is built from shapes each frame. */
#ifndef SCENERY_H
#define SCENERY_H
#include <stdint.h>
typedef struct { uint32_t sky, horizon, far, back, rock, edge, side, mote; int rise; } Theme;
#define THEME_COUNT 16                           /* fifteen biomes and the training room */
extern const Theme THEME[THEME_COUNT];
int  theme_index(void);
void draw_background(void);
void draw_terrain(void);
void draw_vignette(void);
void draw_features(void);   /* lanterns and rising air */
void draw_veils(void);      /* false walls, drawn over whatever walks behind them */
#endif
