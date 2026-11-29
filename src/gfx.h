#ifndef GFX_H
#define GFX_H
#include <stdint.h>
/* colour is 0xAABBGGRR, the PSP's native 8888 order */
#define RGBA(r,g,b,a) ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16) | ((uint32_t)(a) << 24))
#define RGB(r,g,b) RGBA(r,g,b,255)
/* the only drawing call a platform has to provide: a triangle with one colour
   per corner, blended across it by the graphics chip */
void gfx_tri3(int x0, int y0, uint32_t c0, int x1, int y1, uint32_t c1, int x2, int y2, uint32_t c2);
#endif
