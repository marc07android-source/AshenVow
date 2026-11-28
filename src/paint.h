/* shape helpers shared by draw.c and actors.c (world coordinates) */
#ifndef PAINT_H
#define PAINT_H
#include "game.h"
#include "gfx.h"
extern int ox, oy;
extern const float CS[13], SN[13];
void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c);
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,uint32_t c);
void rect(float x, float y, float w, float h, uint32_t c);
void ellipse(float x, float y, float rx, float ry, uint32_t c);
void ring(float x, float y, float r, float th, uint32_t c);
void limb(float x0, float y0, float x1, float y1, float w0, float w1, uint32_t c);
float wave(int t);                    /* table sine, period 64 frames */
void text(int x, int y, int k, uint32_t c, const char *s);
void ctext(int y, int k, uint32_t c, const char *s);
char *put_int(char *o, int v, int width);
void draw_player(void);
void draw_boss(void);
void draw_foes(void);
#endif
