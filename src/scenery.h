/* Backdrops and terrain. Everything is built from shapes each frame. */
#ifndef SCENERY_H
#define SCENERY_H
#include <stdint.h>
typedef struct { uint32_t sky, horizon, far, back, rock, edge, side, mote; int rise; } Theme;
#define THEME_COUNT 10                           /* nine biomes and the training room */
extern const Theme THEME[THEME_COUNT];
int  theme_index(void);
void draw_background(void);
void draw_terrain(void);
void draw_vignette(void);
#endif
