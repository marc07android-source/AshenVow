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
void tri3(float x0, float y0, uint32_t c0, float x1, float y1, uint32_t c1, float x2, float y2, uint32_t c2);
void vgrad(float x, float y, float w, float h, uint32_t top, uint32_t bottom);
void hgrad(float x, float y, float w, float h, uint32_t left, uint32_t right);
void glow(float x, float y, float rx, float ry, uint32_t c);   /* bright middle, fades to nothing */
static inline uint32_t fade_to(uint32_t c, int a) { return (c & 0x00ffffffu) | ((uint32_t)a << 24); }
static inline uint32_t mixc(uint32_t a, uint32_t b, int k) {  /* k: 0 = a, 256 = b */
    uint32_t rb = (((a & 0x00ff00ffu) * (uint32_t)(256 - k) + (b & 0x00ff00ffu) * (uint32_t)k) >> 8) & 0x00ff00ffu;
    uint32_t g  = (((a & 0x0000ff00u) * (uint32_t)(256 - k) + (b & 0x0000ff00u) * (uint32_t)k) >> 8) & 0x0000ff00u;
    return 0xff000000u | rb | g;
}
void ellipse(float x, float y, float rx, float ry, uint32_t c);
void ring(float x, float y, float r, float th, uint32_t c);
void limb(float x0, float y0, float x1, float y1, float w0, float w1, uint32_t c);
float wave(int t);                    /* table sine, period 64 frames */
void text(int x, int y, int k, uint32_t c, const char *s);
void ctext(int y, int k, uint32_t c, const char *s);
char *put_int(char *o, int v, int width);
void draw_player(void);
void draw_title_art(void);
void draw_boss(void);
void draw_foes(void);
#endif
