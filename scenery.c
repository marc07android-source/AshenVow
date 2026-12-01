/* Backdrops and terrain.

   A backdrop is built back to front: a gradient sky, one light source, a far
   and a near silhouette layer that scroll at different speeds, drifting light
   and fog. Boss rooms get their own set piece instead of the biome's layers.
   No textures: soft light comes from per-corner colours. */
#include <math.h>
#include "paint.h"
#include "level.h"
#include "world.h"
#include "scenery.h"

const Theme THEME[THEME_COUNT] = {
 /* sky                horizon             far                 back                rock                edge                    side                 mote                   rise */
 { RGB(24,18,30),   RGB(112,58,48),  RGB(62,38,44),   RGB(38,26,34),  RGB(16,12,16),  RGB(176,144,130), RGB(100,78,76),  RGBA(255,180,110,255),  1 },
 { RGB(20,9,10),    RGB(136,54,20),  RGB(64,28,20),   RGB(38,17,14),  RGB(17,9,8),    RGB(224,122,66),  RGB(130,70,44),  RGBA(255,140,40,255),   2 },
 { RGB(14,11,26),   RGB(70,42,74),   RGB(44,30,56),   RGB(28,20,40),  RGB(13,10,20),  RGB(196,128,170), RGB(108,72,106), RGBA(240,200,220,255),  0 },
 { RGB(4,16,24),    RGB(18,74,78),   RGB(14,52,60),   RGB(9,34,42),   RGB(5,14,18),   RGB(104,200,190), RGB(54,112,112), RGBA(160,230,230,255),  1 },
 { RGB(10,15,13),   RGB(52,78,44),   RGB(34,54,38),   RGB(22,36,26),  RGB(10,15,11),  RGB(164,200,104), RGB(92,114,62),  RGBA(220,250,140,255),  1 },
 { RGB(10,18,44),   RGB(66,108,146), RGB(48,80,118),  RGB(28,50,80),  RGB(12,22,38),  RGB(214,242,255), RGB(116,168,206),RGBA(235,248,255,255), -2 },
 { RGB(12,17,20),   RGB(70,82,64),   RGB(40,50,42),   RGB(24,31,27),  RGB(13,15,13),  RGB(196,190,156), RGB(112,112,88), RGBA(180,220,140,255), -1 },
 { RGB(20,16,40),   RGB(84,70,132),  RGB(54,44,92),   RGB(34,28,60),  RGB(15,12,28),  RGB(208,194,250), RGB(122,108,172),RGBA(255,236,180,255),  1 },
 { RGB(18,5,10),    RGB(124,40,20),  RGB(70,22,20),   RGB(40,13,14),  RGB(18,8,9),    RGB(255,194,88),  RGB(158,104,50), RGBA(255,170,60,255),   2 },
 /* Act II */
 { RGB(6,8,22),     RGB(30,40,86),   RGB(22,28,62),   RGB(14,18,40),  RGB(8,9,20),    RGB(168,186,240), RGB(86,98,152),  RGBA(160,190,255,255),  0 },
 { RGB(44,74,92),   RGB(168,190,176),RGB(104,130,130),RGB(66,88,92),  RGB(22,32,36),  RGB(226,238,206), RGB(130,152,130),RGBA(240,255,236,255),  0 },
 { RGB(24,16,10),   RGB(112,78,34),  RGB(74,52,28),   RGB(46,32,20),  RGB(20,14,9),   RGB(240,198,104), RGB(148,108,54), RGBA(255,214,130,255),  1 },
 { RGB(38,26,32),   RGB(146,108,108),RGB(100,74,80),  RGB(66,48,56),  RGB(30,22,28),  RGB(252,226,216), RGB(172,138,134),RGBA(255,236,228,255), -1 },
 { RGB(18,28,52),   RGB(122,148,180),RGB(82,104,140), RGB(48,64,96),  RGB(16,24,44),  RGB(232,250,255), RGB(142,176,204),RGBA(255,214,250,255),  1 },
 { RGB(2,1,6),      RGB(38,14,62),   RGB(28,10,46),   RGB(18,7,30),   RGB(7,3,12),    RGB(178,124,240), RGB(88,54,134),  RGBA(190,130,255,255),  2 },
 /* the training room */
 { RGB(14,18,26),   RGB(40,50,68),   RGB(32,40,54),   RGB(24,30,42),  RGB(10,12,18),  RGB(140,146,166), RGB(84,90,108),  RGBA(190,200,220,255),  1 },
};

int theme_index(void) {
    if (G.screen == SC_TITLE || G.screen == SC_HALL) return 0;
    if (G.adventure) return ROOMS[G.room].biome;
    return G.mode == BOSS_DUMMY ? THEME_COUNT - 1 : G.mode < BOSS_COUNT ? boss_biome(G.mode) : 0;
}

/* cheap repeatable noise: the same place always looks the same */
static int hashi(int a, int b) {
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (int)((h ^ (h >> 16)) & 0x7fffffffu);
}
static float sway(int speed, int phase) { return wave(G.frame * speed / 8 + phase); }

/* One horizontal layer that repeats forever. Calls draw(x, index) for every
   copy that could be on screen. */
typedef void (*Piece)(float x, float base, int i, const Theme *t, uint32_t c);
static void layer(Piece p, float par, float spacing, float base, const Theme *t, uint32_t c) {
    float cam = G.screen == SC_TITLE ? G.frame * 0.35f : G.cam;
    float camy = G.screen == SC_TITLE ? 0 : G.camy;
    float scroll = cam * par;
    int first = (int)(scroll / spacing) - 2;
    for (int i = first; i < first + (int)(SCREEN_W / spacing) + 4; i++) {
        float x = i * spacing - scroll;
        if (x > SCREEN_W + 90 || x < -150) continue;
        p(x, base - camy * par * 0.45f, i, t, c);
    }
}
static void hills(float par, float base, float amp, float step, uint32_t c) {
    float cam = G.screen == SC_TITLE ? G.frame * 0.35f : G.cam;
    float scroll = cam * par, camy = G.screen == SC_TITLE ? 0 : G.camy * par * 0.45f;
    int first = (int)(scroll / step) - 1;
    for (int i = first; i < first + (int)(SCREEN_W / step) + 3; i++) {
        float x = i * step - scroll;
        float y0 = base - camy - (float)(hashi(i, 7) % 100) * amp / 100.0f;
        float y1 = base - camy - (float)(hashi(i + 1, 7) % 100) * amp / 100.0f;
        quad(x, y0, x + step, y1, x + step, SCREEN_H, x, SCREEN_H, c);
    }
}
static void shaft(float x, float lean, float w, uint32_t c) {   /* a slanted beam of light */
    uint32_t e = c & 0x00ffffffu;
    tri3(x, -4, c, x + w, -4, c, x + lean + w * 1.8f, SCREEN_H, e);
    tri3(x, -4, c, x + lean + w * 1.8f, SCREEN_H, e, x + lean, SCREEN_H, e);
}
static void fog(float y, float h, uint32_t c, int a) {
    vgrad(0, y, SCREEN_W, h / 2, fade_to(c, 0), fade_to(c, a));
    vgrad(0, y + h / 2, SCREEN_W, h / 2, fade_to(c, a), fade_to(c, 0));
}
static void arch(float x, float y, float w, float h, uint32_t c) {
    rect(x - w / 2, y - h, w, h, c);
    ellipse(x, y - h, w / 2, w / 2, c);
}
static void chain(float x, float len, int phase, uint32_t c) {
    float s = sway(3, phase) * len * 0.04f;
    for (int k = 0; k * 11 < (int)len; k++) {
        float f = k * 11 / len;
        ring(x + s * f, k * 11 + 5.0f, 5, 2, c);
    }
}
static void gear(float x, float y, float r, int spin, uint32_t c, uint32_t hub) {
    ring(x, y, r, r * 0.22f, c);
    for (int k = 0; k < 8; k++) {
        int a = spin + k * 8;
        float cs = wave(a + 16), sn = wave(a);
        limb(x + cs * r * 0.9f, y + sn * r * 0.9f, x + cs * r * 1.22f, y + sn * r * 1.22f, r * 0.24f, r * 0.18f, c);
        if (k & 1) limb(x, y, x + cs * r * 0.85f, y + sn * r * 0.85f, r * 0.1f, r * 0.1f, c);
    }
    ellipse(x, y, r * 0.25f, r * 0.25f, hub);
}

static void rays(float x, float y, float len, int n, int spin, uint32_t c);

/* ------------------------------ biome layers ---------------------------- */
static void p_ruin(float x, float b, int i, const Theme *t, uint32_t c) {      /* broken towers */
    float h = 60 + hashi(i, 1) % 80, w = 26 + hashi(i, 2) % 24;
    rect(x, b - h, w, h + 100, c);
    tri(x, b - h, x + w * 0.35f, b - h - 18, x + w * 0.5f, b - h, c);
    tri(x + w * 0.65f, b - h, x + w, b - h - 8, x + w, b - h, c);
    if (hashi(i, 3) % 3 == 0) rect(x + w * 0.4f, b - h + 14, 4, 8, fade_to(RGB(255,170,90), 90));
}
static void p_arches(float x, float b, int i, const Theme *t, uint32_t c) {    /* arcade */
    rect(x, b - 110, 16, 210, c); rect(x - 4, b - 110, 24, 6, c);
    quad(x + 8, b - 110, x + 40, b - 138 - (i & 1) * 8, x + 48, b - 130, x + 16, b - 104, c);
    if (hashi(i, 4) % 2) quad(x + 80, b - 112, x + 48, b - 138, x + 40, b - 130, x + 72, b - 104, c);
    rect(x + 40, b - 6 - hashi(i, 5) % 30, 5, 60, c);
}
static void p_furnace(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 70 + hashi(i, 1) % 50;
    quad(x + 8, b - h, x + 52, b - h, x + 70, b + 90, x - 10, b + 90, c);
    rect(x + 20, b - h - 40, 12, 44, c);
    int flick = 120 + (int)(wave(G.frame * 3 + i * 17) * 50);
    arch(x + 30, b - 6, 18, 18, fade_to(RGB(255,120,30), flick));
    glow(x + 30, b - 14, 34, 26, fade_to(RGB(255,130,40), flick / 3));
    for (int k = 0; k < 3; k++) {                           /* smoke */
        int a = (G.frame / 3 + k * 30 + i * 11) % 90;
        glow(x + 26 + wave(a + k * 9) * 8, b - h - 44 - a * 0.7f, 8 + a * 0.18f, 6 + a * 0.12f, RGBA(60,40,40,110 - a));
    }
}
static void p_pipes(float x, float b, int i, const Theme *t, uint32_t c) {
    rect(x, -10, 12, SCREEN_H + 20, c);
    rect(x - 3, 40 + hashi(i, 2) % 60, 18, 6, c); rect(x - 3, 160 + hashi(i, 3) % 60, 18, 6, c);
    if (i & 1) { rect(x, b - 60, 120, 9, c); gear(x + 70, b - 55, 20 + hashi(i, 4) % 10, G.frame / 6 + i * 5, c, fade_to(t->horizon, 255)); }
    else chain(x + 56, 70 + hashi(i, 5) % 80, i * 13, c);
}
static void p_window(float x, float b, int i, const Theme *t, uint32_t c) {    /* tall gallery window */
    float h = 90 + hashi(i, 1) % 30;
    arch(x + 28, b + 6, 40, h, c);
    arch(x + 28, b, 30, h - 8, fade_to(mixc(t->horizon, RGB(190,150,220), 100), 150));
    rect(x + 27, b - h - 6, 2, h + 6, c); rect(x + 13, b - h * 0.5f, 30, 2, c);
    float s = sway(2, i * 19) * 4;
    tri(x - 2, b - h - 26, x + 20, b - h - 26, x + 2 + s, b + 30, c);
    tri(x + 58, b - h - 26, x + 36, b - h - 26, x + 54 + s, b + 30, c);
}
static void p_threads(float x, float b, int i, const Theme *t, uint32_t c) {
    for (int k = 0; k < 4; k++) {
        float len = 50 + hashi(i, k) % 150, s = sway(2, i * 9 + k * 15) * 6;
        limb(x + k * 22, -4, x + k * 22 + s, len, 1.6f, 1.0f, c);
        if (k == 1) quad(x + k*22+s-5, len, x + k*22+s+5, len, x + k*22+s+8, len + 16, x + k*22+s-8, len + 16, c);
        if (k == 3 && (i & 1)) ellipse(x + k*22 + s, len + 4, 5, 6, c);
    }
}
static void p_aqueduct(float x, float b, int i, const Theme *t, uint32_t c) {
    rect(x, b - 100, 150, 14, c);
    rect(x, b - 90, 20, 190, c); rect(x + 130, b - 90, 20, 190, c);
    tri(x + 20, b - 86, x + 52, b - 86, x + 20, b - 46, c);
    tri(x + 130, b - 86, x + 98, b - 86, x + 130, b - 46, c);
    int fall = (G.frame * 3 + i * 31) % 40;                 /* falling water */
    if (hashi(i, 2) % 3 == 0) {
        vgrad(x + 70, b - 86, 5, 160, fade_to(t->edge, 110), fade_to(t->edge, 0));
        for (int k = 0; k < 4; k++) rect(x + 71, b - 86 + fall + k * 40, 2, 10, fade_to(RGB(210,255,250), 90));
    }
}
static void p_pillar(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 120 + hashi(i, 1) % 90;
    rect(x, b - h, 24, h + 120, c); rect(x - 6, b - h, 36, 8, c); rect(x - 3, b - h + 8, 30, 4, c);
    tri(x, b - h + 40, x + 14, b - h + 52, x, b - h + 66, fade_to(t->sky, 255));
    rect(x + 6, b - h + 12, 3, h + 100, fade_to(t->edge, 24));
}
static void p_shroom_far(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 60 + hashi(i, 1) % 90, r = 22 + hashi(i, 2) % 34;
    limb(x + 30, b + 90, x + 34, b - h, 14, 8, c);
    ellipse(x + 34, b - h, r, r * 0.45f, c); ellipse(x + 34, b - h - r * 0.2f, r * 0.7f, r * 0.38f, c);
}
static void p_shroom(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 40 + hashi(i, 3) % 70, r = 16 + hashi(i, 4) % 22, s = sway(1, i * 21) * 3;
    limb(x + 20, b + 90, x + 24 + s, b - h, 11, 6, c);
    glow(x + 24 + s, b - h + 6, r * 1.7f, r, fade_to(RGB(190,240,110), 40 + (int)(wave(G.frame + i * 23) * 18)));
    ellipse(x + 24 + s, b - h, r, r * 0.5f, c);
    rect(x + 24 + s - r * 0.8f, b - h + r * 0.28f, r * 1.6f, 2, fade_to(RGB(200,250,130), 120));
    for (int k = 0; k < 3; k++) ellipse(x + 24 + s - r * 0.5f + k * r * 0.45f, b - h - r * 0.14f - (k == 1) * 3, 2.5f, 2, fade_to(t->mote, 100));
    if (i & 1) { float len = 40 + hashi(i, 5) % 90; limb(x + 70, -4, x + 70 + sway(2, i) * 8, len, 3, 1, c); ellipse(x + 70 + sway(2, i) * 8, len, 3, 4, fade_to(t->mote, 90)); }
}
static void p_mountain(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 90 + hashi(i, 1) % 80;
    tri(x - 70, b + 20, x + 40, b - h, x + 150, b + 20, c);
    tri(x + 22, b - h + 20, x + 40, b - h, x + 60, b - h + 22, fade_to(RGB(190,224,246), 150));
    tri(x + 30, b - h + 18, x + 36, b - h + 36, x + 46, b - h + 20, fade_to(RGB(190,224,246), 150));
    rect(x - 70, b + 20, 220, 100, c);
}
static void p_crystal(float x, float b, int i, const Theme *t, uint32_t c) {
    for (int k = 0; k < 3; k++) {
        float h = 40 + hashi(i, k) % 90, cx = x + k * 20;
        tri3(cx - 9, b + 60, c, cx + (k - 1) * 8, b - h, mixc(c, t->edge, 110), cx + 9, b + 60, c);
        tri(cx - 2, b + 60, cx + (k - 1) * 8, b - h, cx + 4, b + 60, fade_to(t->edge, 46));
    }
    int g = (G.frame + i * 37) % 150;
    if (g < 30) { float k = g < 15 ? g / 15.0f : (30 - g) / 15.0f;
        rect(x + 20 - 7 * k, b - 40, 14 * k, 1, RGB(235,250,255)); rect(x + 20, b - 40 - 7 * k, 1, 14 * k, RGB(235,250,255)); }
}
static void p_graves(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 18 + hashi(i, 1) % 22, lean = (hashi(i, 2) % 9) - 4.0f;
    if (hashi(i, 3) % 3) { quad(x, b + 30, x + 16, b + 30, x + 16 + lean, b - h, x + lean, b - h, c); ellipse(x + 8 + lean, b - h, 8, 8, c); }
    else { limb(x + 8, b + 30, x + 8 + lean, b - h - 8, 5, 5, c); rect(x + lean, b - h, 18, 5, c); }
}
static void p_tree(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 90 + hashi(i, 1) % 60, s = sway(1, i * 11) * 2;
    limb(x + 20, b + 80, x + 25, b - h * 0.4f, 17, 8, c);
    limb(x + 25, b - h * 0.4f, x + 20 + s, b - h, 8, 3, c);
    limb(x + 24, b - h * 0.25f, x - 16 + s, b - h * 0.65f, 7, 1, c);
    limb(x + 24, b - h * 0.45f, x + 66 + s, b - h * 0.8f, 7, 1, c);
    limb(x - 2 + s, b - h * 0.55f, x - 4 + s, b - h * 0.85f, 3, 1, c);
    limb(x + 46, b - h * 0.62f, x + 50 + s, b - h * 0.98f, 3, 1, c);
    if (hashi(i, 6) % 3 == 0) { limb(x + 56, b - h * 0.72f, x + 56 + s * 3, b - h * 0.4f, 1, 1, c); ellipse(x + 56 + s * 3, b - h * 0.37f, 4, 6, c); }
}
static void p_stained(float x, float b, int i, const Theme *t, uint32_t c) {
    static const uint32_t PANE[4] = { RGB(130,110,230), RGB(220,120,180), RGB(240,200,120), RGB(110,180,230) };
    arch(x + 30, b + 10, 48, 130, c);
    for (int row = 0; row < 5; row++)
        for (int col = 0; col < 3; col++)
            rect(x + 12 + col * 13, b - 112 + row * 22, 11, 20, fade_to(PANE[hashi(i * 5 + row, col) % 4], 70 + (int)(wave(G.frame / 2 + row * 9 + col * 21 + i * 7) * 22)));
    ellipse(x + 30, b - 128, 14, 14, fade_to(PANE[(i & 3)], 90)); ring(x + 30, b - 128, 14, 2, c);
}
static void p_organ(float x, float b, int i, const Theme *t, uint32_t c) {
    for (int k = 0; k < 6; k++) {
        float top = b - 60 - (hashi(i, k) % 20) - (k < 3 ? k : 5 - k) * 22;
        rect(x + k * 11, top, 8, SCREEN_H - top + 40, c);
        ellipse(x + k * 11 + 4, top, 4, 3, mixc(c, t->edge, 60));
        rect(x + k * 11 + 1, top + 4, 2, 120, fade_to(t->edge, 22));
    }
    float s = sway(3, i * 25) * 9;                           /* swinging censer */
    limb(x + 100, -4, x + 100 + s, 54, 1, 1, mixc(c, t->edge, 40));
    glow(x + 100 + s, 60, 16, 16, RGBA(255,214,140,70)); ellipse(x + 100 + s, 60, 4, 5, RGB(255,222,150));
}
static void p_colonnade(float x, float b, int i, const Theme *t, uint32_t c) {
    rect(x + 4, b - 170, 20, 290, c); rect(x - 3, b - 170, 34, 8, c); rect(x, b - 40, 28, 6, c);
    rect(x + 9, b - 162, 3, 270, fade_to(t->edge, 30)); rect(x - 3, b - 164, 34, 2, fade_to(t->edge, 90));
}
static void p_banner(float x, float b, int i, const Theme *t, uint32_t c) {
    float s = sway(3, i * 17) * 4, top = b - 150;
    rect(x - 6, top - 4, 40, 4, fade_to(t->side, 255));
    quad(x, top, x + 28, top, x + 28 + s, top + 86, x + s, top + 86, RGB(96,24,24));
    tri(x + s, top + 86, x + 14 + s, top + 86, x + s, top + 102, RGB(96,24,24));
    tri(x + 28 + s, top + 86, x + 14 + s, top + 86, x + 28 + s, top + 102, RGB(96,24,24));
    ring(x + 14 + s * 0.5f, top + 38, 8, 2, fade_to(t->edge, 150)); rect(x + 13 + s * 0.5f, top + 24, 2, 28, fade_to(t->edge, 150));
}

static void p_shelves(float x, float b, int i, const Theme *t, uint32_t c) {   /* stacks of books */
    float h = 120 + hashi(i, 1) % 80;
    rect(x, b - h, 52, h + 100, c);
    for (int row = 0; row < 6; row++) {
        float y = b - h + 8 + row * 22;
        rect(x + 3, y, 46, 17, mixc(c, t->sky, 150));
        float bx = x + 5;
        for (int k = 0; k < 6 && bx < x + 45; k++) {
            int v = hashi(i * 11 + row, k); float w = 4 + v % 4, bh = 10 + (v >> 4) % 7;
            if (v % 7) rect(bx, y + 17 - bh, w, bh, mixc(c, (v & 32) ? RGB(120,90,80) : t->edge, 24 + v % 30));
            bx += w + 1;
        }
    }
    if (i & 1) { float s = sway(2, i * 7) * 5; limb(x + 76, -4, x + 76 + s, 60 + hashi(i, 3) % 60, 1, 1, c);
        glow(x + 76 + s, 64 + hashi(i, 3) % 60, 20, 20, RGBA(120,160,255,60)); ellipse(x + 76 + s, 64 + hashi(i, 3) % 60, 3, 4, RGB(176,200,255)); }
}
static void p_cliff(float x, float b, int i, const Theme *t, uint32_t c) {     /* sheer pillars of rock */
    float h = 70 + hashi(i, 1) % 110, w = 40 + hashi(i, 2) % 34;
    quad(x, b - h, x + w, b - h + 10, x + w + 12, b + 100, x - 14, b + 100, c);
    for (int k = 0; k < 4; k++) rect(x - 4 + k, b - h + 24 + k * 30 + hashi(i, k) % 10, w + 4, 2, mixc(c, t->edge, 38));
    tri(x, b - h, x + w * 0.4f, b - h - 14, x + w, b - h + 10, c);
    if (hashi(i, 5) % 3 == 0) {                                 /* a torn banner in the gale */
        float s = sway(9, i * 13) * 6;
        rect(x + w * 0.5f, b - h - 40, 2, 40, c);
        tri(x + w * 0.5f, b - h - 40, x + w * 0.5f + 30 + s, b - h - 32 + s * 0.5f, x + w * 0.5f, b - h - 24, fade_to(RGB(170,90,70), 220));
    }
}
static void p_clockwork(float x, float b, int i, const Theme *t, uint32_t c) {
    float r = 22 + hashi(i, 1) % 26, y = b - 30 - hashi(i, 2) % 110;
    gear(x + 30, y, r, (i & 1 ? 1 : -1) * G.frame / (3 + i % 4 + 3) + i * 5, c, fade_to(t->horizon, 255));
    gear(x + 30 + r * 1.35f, y + r * 0.8f, r * 0.55f, (i & 1 ? -1 : 1) * G.frame / 4, c, fade_to(t->horizon, 255));
    rect(x + 28, y, 4, 300, c);
}
static void p_pendulum(float x, float b, int i, const Theme *t, uint32_t c) {
    float s = sway(3, i * 23) * 34, len = 90 + hashi(i, 4) % 80;
    limb(x, -6, x + s, len, 3, 3, c); ellipse(x + s, len, 13, 13, c); ring(x + s, len, 8, 2, mixc(c, t->edge, 70));
    rect(x + 66, -4, 14, SCREEN_H, c); for (int k = 0; k < 6; k++) rect(x + 62, 18 + k * 48, 22, 5, c);
}
static void p_saltcol(float x, float b, int i, const Theme *t, uint32_t c) {   /* columns of salt */
    float w = 18 + hashi(i, 1) % 18, waist = w * 0.35f, mid = 90 + hashi(i, 2) % 70;
    quad(x - w, -4, x + w, -4, x + waist, mid, x - waist, mid, c);
    quad(x - waist, mid, x + waist, mid, x + w * 1.3f, b + 80, x - w * 1.3f, b + 80, c);
    tri(x - w * 0.5f, -4, x - w * 0.2f, mid, x, -4, fade_to(t->edge, 28));
    for (int k = 0; k < 3; k++) { float px = x + 36 + k * 15, h = 8 + hashi(i, k + 4) % 24;
        quad(px - 7, b + 40, px - 4, b + 24 - h, px + 3, b + 20 - h, px + 7, b + 40, mixc(c, t->edge, 40 + k * 22)); }
}
static void p_niches(float x, float b, int i, const Theme *t, uint32_t c) {
    rect(x, b - 130, 90, 240, c);
    for (int row = 0; row < 3; row++) for (int k = 0; k < 3; k++) {
        float nx = x + 18 + k * 27, ny = b - 92 + row * 40;
        arch(nx, ny, 17, 17, fade_to(t->sky, 210));
        if (hashi(i * 3 + row, k) % 3 == 0) { ellipse(nx, ny - 8, 5, 6, mixc(c, t->edge, 90)); rect(nx - 4, ny - 4, 8, 4, mixc(c, t->edge, 70)); }
        else if (hashi(i * 3 + row, k) % 7 == 1) { rect(nx - 1, ny - 8, 2, 8, t->edge); glow(nx, ny - 10, 10, 10, RGBA(255,200,170,90)); }
    }
}
static void p_mirrors(float x, float b, int i, const Theme *t, uint32_t c) {   /* standing glass */
    float h = 70 + hashi(i, 1) % 80, w = 24 + hashi(i, 2) % 16, y = b - h;
    quad(x, y + 14, x + w * 0.5f, y, x + w, y + 14, x + w, b + 60, c); tri(x, y + 14, x, b + 60, x + w, b + 60, c);
    vgrad(x + 4, y + 16, w - 8, h - 22, fade_to(mixc(t->horizon, RGB(220,190,255), 110), 150), fade_to(t->horizon, 40));
    int gl = (G.frame + i * 47) % 190;
    if (gl < 40) { float gy = y + 16 + gl * (h - 30) / 40.0f; tri(x + 4, gy + 10, x + w - 4, gy - 6, x + w - 4, gy - 1, RGBA(255,255,255,90)); }
}
static void p_topiary(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 34 + hashi(i, 3) % 50, s = sway(1, i * 17) * 2;
    rect(x + 14, b - h, 5, h + 90, c);
    if (hashi(i, 4) % 2) { ellipse(x + 16 + s, b - h, 17, 15, c); ellipse(x + 16 + s, b - h - 21, 11, 10, c); }
    else tri(x - 6, b - h + 14, x + 16 + s, b - h - 40, x + 38, b - h + 14, c);
    for (int k = 0; k < 3; k++) {                                /* glass blossoms */
        float fx = x + 56 + k * 14, fy = b + 6 - hashi(i, k + 8) % 26;
        limb(fx, b + 40, fx + s, fy, 2, 1, c);
        quad(fx + s - 4, fy, fx + s, fy - 6, fx + s + 4, fy, fx + s, fy + 3, fade_to((k & 1) ? RGB(255,190,240) : t->edge, 140));
    }
}
static void p_voidshard(float x, float b, int i, const Theme *t, uint32_t c) { /* broken things adrift */
    float y = 40 + hashi(i, 1) % 150 + sway(1, i * 29) * 9, r = 10 + hashi(i, 2) % 26, tilt = sway(1, i * 11) * 5;
    quad(x - r, y + tilt, x - r * 0.2f, y - r * 0.8f, x + r, y - tilt, x + r * 0.1f, y + r * 1.4f, c);
    quad(x - r * 0.5f, y + tilt * 0.5f, x - r * 0.2f, y - r * 0.55f, x + r * 0.2f, y - r * 0.2f, x, y + r * 0.5f, fade_to(t->edge, 34));
}
static void p_roots(float x, float b, int i, const Theme *t, uint32_t c) {
    float h = 80 + hashi(i, 1) % 110, s = sway(1, i * 19) * 7;
    limb(x, b + 70, x + 24 + s * 0.4f, b - h * 0.5f, 20, 9, c);
    limb(x + 24 + s * 0.4f, b - h * 0.5f, x - 4 + s, b - h, 9, 2, c);
    limb(x + 24 + s * 0.4f, b - h * 0.5f, x + 58 + s, b - h * 0.82f, 6, 1, c);
    if (hashi(i, 3) % 2) { float ey = b - h * 0.62f; int blink = (G.frame + i * 53) % 220 < 210;
        if (blink) { rect(x + 8 + s * 0.5f, ey, 4, 2, fade_to(t->mote, 200)); rect(x + 18 + s * 0.5f, ey, 4, 2, fade_to(t->mote, 200)); } }
    limb(x + 80, -6, x + 70 - s, 30 + hashi(i, 4) % 70, 9, 1, c);
}

static void biome_layers(int b, const Theme *t) {
    switch (b) {
    case 0:                                                 /* dusk over a burnt town */
        glow(352, 108, 150, 100, RGBA(255,130,70,90)); ellipse(352, 112, 30, 30, RGBA(255,176,110,190));
        hills(0.05f, 190, 26, 46, fade_to(mixc(t->horizon, t->far, 150), 255));
        layer(p_ruin, 0.12f, 74, 190, t, t->far);
        fog(150, 80, t->horizon, 80);
        layer(p_arches, 0.34f, 128, 214, t, t->back);
        break;
    case 1:
        layer(p_furnace, 0.15f, 138, 196, t, t->far);
        fog(160, 110, RGB(255,110,30), 60);
        layer(p_pipes, 0.40f, 164, 226, t, t->back);
        break;
    case 2:
        layer(p_window, 0.14f, 118, 204, t, t->far);
        shaft(70, 80, 26, RGBA(220,180,240,26)); shaft(300, 80, 40, RGBA(220,180,240,20));
        layer(p_threads, 0.42f, 130, 0, t, t->back);
        fog(176, 90, t->horizon, 90);
        break;
    case 3:
        layer(p_aqueduct, 0.12f, 150, 190, t, t->far);
        for (int i = 0; i < 4; i++) shaft(40 + i * 130 + sway(1, i * 17) * 16, 56, 16 + (i & 1) * 16, RGBA(120,230,220,28));
        layer(p_pillar, 0.38f, 142, 224, t, t->back);
        vgrad(0, 214, SCREEN_W, 58, fade_to(t->horizon, 0), fade_to(t->horizon, 130));
        for (int i = 0; i < 16; i++) rect((float)((i * 67 + G.frame / 2) % 520 - 20), 222 + (i * 13) % 44 + wave(G.frame + i * 9) * 2, 14 + i % 3 * 8, 1, fade_to(t->edge, 60));
        break;
    case 4:
        glow(150, 190, 220, 110, RGBA(140,200,80,50)); glow(430, 80, 140, 90, RGBA(190,110,200,40));
        layer(p_shroom_far, 0.12f, 82, 190, t, t->far);
        fog(160, 90, t->horizon, 90);
        layer(p_shroom, 0.38f, 112, 220, t, t->back);
        break;
    case 5:
        for (int i = 0; i < 28; i++) rect((float)(hashi(i, 1) % 480), (float)(hashi(i, 2) % 130), 1 + (i % 9 == 0), 1 + (i % 9 == 0), fade_to(RGB(230,244,255), 90 + (int)(wave(G.frame + i * 11) * 70)));
        for (int band = 0; band < 2; band++)                 /* aurora */
            for (int i = 0; i < 12; i++) {
                float x = i * 44.0f, y0 = 34 + band * 30 + wave(G.frame / 3 + i * 6 + band * 20) * 16;
                float y1 = 34 + band * 30 + wave(G.frame / 3 + i * 6 + 6 + band * 20) * 16;
                uint32_t c = band ? RGBA(150,120,255,70) : RGBA(90,240,190,80), e = c & 0x00ffffffu;
                tri3(x, y0, c, x + 44, y1, c, x + 44, y1 + 46, e); tri3(x, y0, c, x + 44, y1 + 46, e, x, y0 + 46, e);
                tri3(x, y0, c, x + 44, y1, c, x + 44, y1 - 10, e); tri3(x, y0, c, x + 44, y1 - 10, e, x, y0 - 10, e);
            }
        layer(p_mountain, 0.07f, 126, 196, t, t->far);
        fog(165, 70, t->horizon, 120);
        layer(p_crystal, 0.36f, 118, 222, t, t->back);
        break;
    case 6:
        glow(356, 70, 110, 90, RGBA(200,230,190,60)); ellipse(356, 70, 34, 34, RGB(206,216,186));
        ellipse(346, 62, 8, 7, RGB(184,196,166)); ellipse(368, 82, 5, 4, RGB(184,196,166));
        hills(0.08f, 188, 40, 60, t->far);
        layer(p_graves, 0.16f, 46, 168, t, fade_to(mixc(t->far, t->back, 100), 255));
        fog(140 + sway(1, 0) * 6, 90, RGB(150,176,130), 55);
        layer(p_tree, 0.36f, 122, 214, t, t->back);
        fog(200, 70, RGB(150,176,130), 40);
        break;
    case 7:
        layer(p_stained, 0.13f, 116, 190, t, t->far);
        for (int i = 0; i < 3; i++) shaft(60 + i * 170, -60, 34, RGBA(230,214,255,24));
        layer(p_organ, 0.38f, 168, 232, t, t->back);
        fog(185, 80, t->horizon, 80);
        break;
    case 8:
        glow(240, 140, 260, 150, RGBA(255,140,40,60));
        layer(p_colonnade, 0.12f, 86, 214, t, t->far);
        layer(p_banner, 0.28f, 154, 210, t, t->back);
        layer(p_colonnade, 0.45f, 220, 256, t, t->back);
        fog(180, 90, RGB(255,120,40), 50);
        break;
    case 9:                                                 /* the drowned library */
        glow(240, 30, 260, 130, RGBA(90,120,230,55));
        layer(p_shelves, 0.13f, 96, 192, t, t->far);
        for (int i = 0; i < 3; i++) shaft(50 + i * 170 + sway(1, i * 19) * 10, 40, 22, RGBA(140,170,255,22));
        layer(p_shelves, 0.36f, 176, 236, t, t->back);
        for (int i = 0; i < 12; i++) {                      /* pages adrift */
            float x = (float)((i * 97 + G.frame / 3) % 540) - 30, y = 36 + (i * 53) % 170 + wave(G.frame / 2 + i * 11) * 9;
            float f2 = wave(G.frame + i * 7) * 4;
            quad(x - 5, y - f2, x + 4, y - 3 + f2, x + 6, y + 3 - f2, x - 3, y + 5 + f2, RGBA(226,222,200,90));
        }
        fog(190, 80, t->horizon, 100);
        break;
    case 10:                                                /* high cliffs in a gale */
        glow(110, 66, 120, 90, RGBA(255,244,200,70)); ellipse(110, 66, 20, 20, RGBA(255,248,220,180));
        for (int i = 0; i < 7; i++) {
            float x = (float)((i * 131 + G.frame / (2 + i % 3)) % 660) - 90, y = 30 + (i * 37) % 100;
            ellipse(x, y, 44 + i % 3 * 12, 9, RGBA(226,236,230,52)); ellipse(x + 22, y - 6, 24, 9, RGBA(226,236,230,52));
        }
        layer(p_cliff, 0.10f, 92, 178, t, t->far);
        fog(150, 90, t->horizon, 130);
        layer(p_cliff, 0.34f, 150, 232, t, t->back);
        for (int i = 0; i < 14; i++) {                      /* streaks of wind */
            float x = (float)((i * 113 + G.frame * (4 + i % 3)) % 640) - 80, y = 20 + (i * 71) % 220;
            hgrad(x, y, 40 + i % 3 * 18, 1, RGBA(255,255,255,0), RGBA(255,255,255,80));
        }
        break;
    case 11:                                                /* inside the great clock */
        glow(300, 90, 190, 130, RGBA(255,180,60,60));
        ring(300, 96, 82, 6, fade_to(t->far, 255));
        for (int i = 0; i < 12; i++) limb(300 + CS[i] * 66, 96 + SN[i] * 66, 300 + CS[i] * 76, 96 + SN[i] * 76, 3, 3, fade_to(t->far, 255));
        { int a = G.frame / 24; limb(300, 96, 300 + wave(a + 16) * 62, 96 + wave(a) * 62, 4, 1, fade_to(t->far, 255));
          limb(300, 96, 300 + wave(a / 12 + 16) * 40, 96 + wave(a / 12) * 40, 6, 2, fade_to(t->far, 255)); }
        layer(p_clockwork, 0.16f, 118, 206, t, t->far);
        fog(170, 80, t->horizon, 90);
        layer(p_pendulum, 0.40f, 180, 230, t, t->back);
        break;
    case 12:                                                /* salt vaults of the dead */
        glow(240, 170, 280, 110, RGBA(255,180,170,50));
        layer(p_saltcol, 0.12f, 84, 196, t, t->far);
        fog(160, 90, t->horizon, 100);
        layer(p_niches, 0.34f, 168, 224, t, t->back);
        for (int i = 0; i < 24; i++) { int gl = (G.frame + i * 29) % 160; if (gl < 24) { float k = gl < 12 ? gl / 12.0f : (24 - gl) / 12.0f;
            float x = (float)(hashi(i, 31) % 480), y = (float)(hashi(i, 32) % 220);
            rect(x - 4 * k, y, 8 * k + 1, 1, RGBA(255,244,240,200)); rect(x, y - 4 * k, 1, 8 * k + 1, RGBA(255,244,240,200)); } }
        break;
    case 13:                                                /* the garden that repeats */
        glow(130, 76, 120, 90, RGBA(255,210,250,80)); ellipse(130, 76, 22, 22, RGBA(240,236,255,220));
        glow(350, 76, 120, 90, RGBA(190,240,255,80)); ellipse(350, 76, 22, 22, RGBA(226,248,255,220));
        layer(p_mirrors, 0.12f, 84, 184, t, t->far);
        fog(150, 70, t->horizon, 110);
        layer(p_topiary, 0.36f, 134, 222, t, t->back);
        vgrad(0, 226, SCREEN_W, 46, RGBA(200,230,255,60), RGBA(200,230,255,0));
        break;
    case 14:                                                /* below everything */
        glow(240, 300, 320, 150, RGBA(130,50,220,100));
        ellipse(240, 66, 44, 44, RGB(2,1,6)); ring(240, 66, 47 + wave(G.frame / 2) * 2, 2, RGBA(190,130,255,150));
        rays(240, 66, 190, 9, G.frame / 20, RGBA(160,90,240,24));
        layer(p_voidshard, 0.10f, 88, 0, t, t->far);
        layer(p_roots, 0.34f, 156, 232, t, t->back);
        fog(196, 76, RGB(120,60,200), 60);
        break;
    default:
        layer(p_arches, 0.2f, 128, 214, t, t->far);
        break;
    }
}

/* ------------------------------ boss arenas ------------------------------
   One set piece each, fixed near the middle of the room. rage grows when the
   boss enters its second phase. */
static void rays(float x, float y, float len, int n, int spin, uint32_t c) {
    uint32_t e = c & 0x00ffffffu;
    for (int k = 0; k < n; k++) {
        int a = spin + k * 64 / n;
        tri3(x, y, c, x + wave(a + 16) * len, y + wave(a) * len, e, x + wave(a + 19) * len, y + wave(a + 3) * len, e);
    }
}

static void boss_scene(int k, const Theme *t, float cx, float cy, int rage) {
    int f = G.frame;
    switch (k) {
    case 0: {                                  /* a vast broken gate against a burning sky */
        glow(cx, cy + 20, 250, 170, RGBA(255, rage ? 60 : 120, 40, 120));
        rays(cx, cy + 30, 300, 10, f / 14, RGBA(255,150,60,26));
        ellipse(cx, cy + 24, 58, 58, rage ? RGB(214,70,44) : RGB(238,134,70));
        uint32_t c = t->back;
        rect(cx - 150, cy - 84, 44, 260, c); rect(cx + 106, cy - 62, 44, 240, c);
        quad(cx - 150, cy - 84, cx - 20, cy - 124, cx - 8, cy - 100, cx - 106, cy - 64, c);
        quad(cx + 150, cy - 62, cx + 48, cy - 106, cx + 40, cy - 84, cx + 106, cy - 44, c);
        for (int i = -4; i <= 4; i++) { float h = 60 + (i * i * 13) % 50; rect(cx + i * 22 - 3, cy - 90 + i * i, 6, h, c); tri(cx + i*22 - 6, cy - 90 + i*i + h, cx + i*22 + 6, cy - 90 + i*i + h, cx + i*22, cy - 90 + i*i + h + 14, c); }
        chain(cx - 108, 130, 0, c); chain(cx + 100, 100, 30, c);
        for (int i = -1; i <= 1; i += 2) { float bx = cx + i * 196, s = sway(4, i * 9) * 5;
            rect(bx - 1, cy - 74, 3, 220, c); quad(bx, cy - 70, bx + i * 34, cy - 66 + s, bx + i * 26, cy - 20 + s, bx, cy - 26, RGB(120,36,30)); }
    } break;
    case 1: {                                  /* the heart of the foundry */
        int pump = (int)(wave(f * (rage ? 3 : 1)) * 10);
        glow(cx, cy + 40, 240, 160, RGBA(255,110,20, 110 + pump * 3));
        gear(cx - 160, cy - 30, 62, f / (rage ? 3 : 6), t->back, t->horizon);
        gear(cx + 164, cy - 6, 50, -f / (rage ? 3 : 6) + 4, t->back, t->horizon);
        gear(cx - 92, cy - 82, 28, -f / (rage ? 2 : 4), t->far, t->horizon);
        quad(cx - 76, cy - 46, cx + 76, cy - 46, cx + 104, cy + 150, cx - 104, cy + 150, t->back);
        for (int i = 0; i < 5; i++) { float y = cy - 54 - i * 10 - pump * (i / 4.0f); quad(cx - 62 + i * 6, y, cx + 62 - i * 6, y, cx + 56 - i * 6, y + 8, cx - 56 + i * 6, y + 8, i & 1 ? t->far : t->back); }
        arch(cx, cy + 96, 76, 62, RGB(150,46,10)); arch(cx, cy + 96, 58, 50, RGB(238,110,24));
        glow(cx, cy + 66, 60, 54, RGBA(255,220,110,150 + pump * 6));
        for (int i = -2; i <= 2; i++) rect(cx + i * 15 - 2, cy + 4, 4, 92, t->back);
        for (int i = -1; i <= 1; i += 2) {      /* pouring metal */
            float px = cx + i * 122;
            rect(px - 14, cy - 70, 28, 16, t->back);
            vgrad(px - 3, cy - 54, 7, 200, RGB(255,210,100), RGBA(230,80,10,60));
            glow(px, cy + 120, 30, 20, RGBA(255,160,40,130));
            for (int s = 0; s < 5; s++) { int a = (f * 2 + s * 17) % 40; rect(px - 10 + (s * 7) % 22, cy + 120 - a + (a * a) / 60, 2, 2, RGB(255,220,120)); }
        }
    } break;
    case 2: {                                  /* the great loom beneath a thread moon */
        glow(cx, cy - 10, 190, 150, RGBA(220,150,220,70));
        ellipse(cx, cy - 16, 66, 66, rage ? RGB(168,70,110) : RGB(150,118,170));
        ring(cx, cy - 16, 74, 3, t->edge);
        for (int i = 0; i < 12; i++) limb(cx + CS[i] * 72, cy - 16 + SN[i] * 72, cx + CS[(i * 5 + 2) % 12] * 72, cy - 16 + SN[(i * 5 + 2) % 12] * 72, 1, 1, RGBA(240,214,236,90));
        for (int i = 0; i < 24; i++) { float x = cx - 207 + i * 18; float s = sway(rage ? 12 : 3, i * 11) * (rage ? 5 : 2);
            limb(x, cy - 130, x + s, cy + 150, 1.2f, 1.2f, RGBA(210,170,210, i > 7 && i < 16 ? 40 : 90)); }
        rect(cx - 220, cy - 112, 440, 12, t->back); rect(cx - 220, cy + 74, 440, 10, t->back);
        for (int i = -1; i <= 1; i += 2) {      /* two hanging dress forms */
            float px = cx + i * 132, s = sway(2, i * 20) * 6;
            limb(px, cy - 100, px + s, cy - 48, 1, 1, t->edge);
            ellipse(px + s, cy - 42, 8, 9, t->back);
            quad(px + s - 15, cy - 30, px + s + 15, cy - 30, px + s + 5, cy + 6, px + s - 5, cy + 6, t->back);
            tri(px + s - 24, cy + 46, px + s, cy, px + s + 24, cy + 46, t->back);
        }
    } break;
    case 3: {                                  /* a drowned window onto the deep */
        arch(cx, cy + 120, 236, 156, t->back);
        arch(cx, cy + 112, 212, 144, rage ? RGB(10,46,56) : RGB(16,76,84));
        glow(cx, cy - 20, 150, 130, RGBA(100,230,214,90));
        float sx = cx + wave(f / 5) * 40, sy = cy - 8 + wave(f / 3) * 10;     /* something vast outside */
        glow(sx, sy, 100, 60, RGBA(4,16,24,200)); ellipse(sx, sy, 56, 28, RGBA(6,24,32,170));
        for (int i = -3; i <= 3; i++) limb(sx + i * 15, sy + 18, sx + i * 24 + wave(f / 2 + i * 9) * 14, sy + 96, 8, 1, RGBA(6,24,32,170));
        ellipse(sx - 16, sy - 2, 4, 3, fade_to(RGB(190,255,230), rage ? 230 : 110)); ellipse(sx + 16, sy - 2, 4, 3, fade_to(RGB(190,255,230), rage ? 230 : 110));
        for (int i = -2; i <= 2; i++) rect(cx + i * 42 - 3, cy - 120, 6, 232, t->back);
        rect(cx - 106, cy - 20, 212, 6, t->back);
        for (int i = 0; i < 5; i++) shaft(cx - 180 + i * 84 + sway(1, i * 13) * 20, 30, 16, RGBA(130,240,220,30));
        for (int i = 0; i < 20; i++) { int a = (f + i * 31) % 220; ring(cx - 200 + (hashi(i, 3) % 400) + wave(f + i * 7) * 4, cy + 130 - a, 2 + i % 3, 1, RGBA(190,255,245,110)); }
    } break;
    case 4: {                                  /* a giant bloom that breathes */
        float br = wave(f * (rage ? 2 : 1)) * 5;
        glow(cx, cy - 4, 210, 160, rage ? RGBA(230,110,190,90) : RGBA(160,220,90,80));
        limb(cx, cy + 160, cx, cy + 10, 36, 18, t->back);
        for (int i = 0; i < 6; i++) {
            int a = i * 64 / 6 + f / 20;
            float px = cx + wave(a + 16) * (76 + br), py = cy - 14 + wave(a) * (60 + br);
            limb(cx, cy - 14, px, py, 16, 44, t->back); ellipse(px, py, 22, 22, t->back);
            limb(cx, cy - 14, px, py, 4, 14, rage ? RGB(96,40,84) : RGB(74,60,76));
        }
        ellipse(cx, cy - 14, 36 + br, 36 + br, rage ? RGB(150,56,116) : RGB(98,104,50));
        glow(cx, cy - 14, 54 + br * 2, 54 + br * 2, RGBA(232,255,150,130));
        for (int i = 0; i < 10; i++) ellipse(cx + wave(i * 13 + f / 8 + 16) * 24, cy - 14 + wave(i * 13 + f / 8) * 24, 3, 3, RGB(224,248,140));
        for (int i = 0; i < 8; i++) { float px = cx - 224 + i * 64, len = 40 + (i * 47) % 86, s = sway(2, i * 17) * 8;
            limb(px, cy - 130, px + s, cy - 130 + len, 2, 1, t->back);
            glow(px + s, cy - 130 + len, 14, 14, RGBA(214,246,130,70)); ellipse(px + s, cy - 130 + len + 2, 4, 6, RGB(150,180,90)); }
    } break;
    case 5: {                                  /* the altar under a ring of ice */
        for (int i = 0; i < 14; i++) {         /* aurora curtain */
            float x = cx - 245 + i * 35, top = cy - 120 + wave(f / 2 + i * 7) * 14;
            uint32_t c = rage ? RGBA(180,130,255,90) : RGBA(100,244,200,80);
            vgrad(x, top, 22, 24, c & 0x00ffffffu, c); vgrad(x, top + 24, 22, 100, c, c & 0x00ffffffu);
        }
        glow(cx, cy - 10, 150, 130, RGBA(190,232,255,90));
        ring(cx, cy - 10, 74, 5, RGB(150,200,232)); ring(cx, cy - 10, 62, 2, RGBA(220,244,255,150));
        for (int i = 0; i < 12; i++) {
            int a = i * 64 / 12 + f / (rage ? 4 : 10);
            float px = cx + wave(a + 16) * 90, py = cy - 10 + wave(a) * 90;
            quad(px + wave(a + 16) * 16, py + wave(a) * 16, px + wave(a + 32) * 5, py + wave(a + 16) * 5,
                 px - wave(a + 16) * 8, py - wave(a) * 8, px - wave(a + 32) * 5, py - wave(a + 16) * 5, RGB(176,222,248));
        }
        for (int i = -1; i <= 1; i += 2) for (int j = 0; j < 3; j++) {
            float px = cx + i * (130 + j * 34), h = 150 - j * 36;
            tri3(px - 18, cy + 150, t->back, px - i * 12, cy + 120 - h, mixc(t->back, t->edge, 150), px + 18, cy + 150, t->back);
        }
        for (int i = 0; i < 3; i++) quad(cx - 100 + i * 20, cy + 96 - i * 14, cx + 100 - i * 20, cy + 96 - i * 14, cx + 108 - i * 20, cy + 112 - i * 14, cx - 108 + i * 20, cy + 112 - i * 14, i & 1 ? t->far : t->back);
    } break;
    case 6: {                                  /* a huge moon over the gravewright's plot */
        glow(cx, cy - 26, 200, 160, rage ? RGBA(230,110,90,80) : RGBA(190,230,180,80));
        ellipse(cx, cy - 26, 80, 80, rage ? RGB(176,110,90) : RGB(196,210,178));
        ellipse(cx - 24, cy - 50, 17, 14, rage ? RGB(150,90,76) : RGB(170,186,156)); ellipse(cx + 30, cy - 4, 11, 10, rage ? RGB(150,90,76) : RGB(170,186,156));
        uint32_t c = t->back;
        limb(cx - 6, cy + 160, cx + 4, cy + 20, 44, 20, c); limb(cx + 4, cy + 20, cx - 10, cy - 70, 20, 5, c);
        limb(cx + 2, cy + 36, cx - 96, cy - 34, 16, 2, c); limb(cx - 54, cy - 4, cx - 74, cy - 66, 7, 1, c);
        limb(cx + 4, cy + 4, cx + 104, cy - 58, 14, 2, c); limb(cx + 60, cy - 31, cx + 66, cy - 94, 6, 1, c);
        limb(cx - 6, cy - 42, cx + 34, cy - 104, 6, 1, c);
        for (int i = -1; i <= 1; i += 2) { float px = cx + i * 84, s = sway(2, i * 15) * 7;
            limb(px, cy - 42, px + s, cy + 8, 1, 1, c); rect(px + s - 7, cy + 8, 14, 26, c); ellipse(px + s, cy + 8, 7, 5, c); }
        for (int i = -7; i <= 7; i++) p_graves(cx + i * 33 - 8, cy + 108 + (i * i % 5) * 4, i + 20, t, i & 1 ? t->back : t->far);
        for (int i = 0; i < 9; i++) { float wx = cx - 180 + i * 45 + wave(f / 2 + i * 13) * 16, wy = cy + 60 + wave(f + i * 19) * 24;
            glow(wx, wy, 11, 11, RGBA(170,255,170,100)); rect(wx - 1, wy - 1, 3, 3, RGB(220,255,210)); }
        fog(cy + 70, 90, RGB(160,190,140), 70);
    } break;
    case 7: {                                  /* the rose window */
        static const uint32_t PANE[4] = { RGB(142,112,238), RGB(228,118,184), RGB(246,204,120), RGB(108,184,236) };
        glow(cx, cy - 20, 200, 160, RGBA(200,170,255,80));
        ellipse(cx, cy - 20, 94, 94, t->back);
        for (int i = 0; i < 12; i++) {
            uint32_t c = PANE[(i + (rage ? f / 12 : 0)) % 4];
            int lit = 150 + (int)(wave(f / 2 + i * 11) * 60);
            tri(cx, cy - 20, cx + CS[i] * 84, cy - 20 + SN[i] * 84, cx + CS[i+1] * 84, cy - 20 + SN[i+1] * 84, fade_to(c, lit));
            ellipse(cx + CS[i] * 66, cy - 20 + SN[i] * 66, 11, 11, fade_to(PANE[(i + 2) % 4], lit));
            ring(cx + CS[i] * 66, cy - 20 + SN[i] * 66, 12, 2, t->back);
            limb(cx, cy - 20, cx + CS[i] * 86, cy - 20 + SN[i] * 86, 4, 4, t->back);
        }
        ring(cx, cy - 20, 46, 4, t->back); ring(cx, cy - 20, 88, 6, t->back); ellipse(cx, cy - 20, 18, 18, RGB(255,236,190)); ring(cx, cy - 20, 20, 3, t->back);
        for (int i = 0; i < 4; i++) shaft(cx - 90 + i * 52, -90 + i * 56, 18, fade_to(PANE[i], 26));
        for (int i = -1; i <= 1; i += 2) { p_organ(cx + i * 168 - 30, cy + 120, 3 + i, t, t->back);
            float s = sway(rage ? 14 : 4, i * 21) * 12; limb(cx + i * 122, cy - 130, cx + i * 122 + s, cy - 56, 2, 2, t->back);
            quad(cx + i*122 + s - 9, cy - 58, cx + i*122 + s + 9, cy - 58, cx + i*122 + s + 17, cy - 30, cx + i*122 + s - 17, cy - 30, RGB(150,124,86)); ellipse(cx + i*122 + s, cy - 28, 4, 4, RGB(100,80,56)); }
    } break;
    case 8: {                                  /* the first hearth */
        float br = wave(f * (rage ? 3 : 1)) * 6;
        rays(cx, cy - 4, 330, 14, f / (rage ? 5 : 12), RGBA(255,170,50, rage ? 52 : 30));
        glow(cx, cy - 4, 220, 170, RGBA(255,130,30,130));
        ring(cx, cy - 4, 92, 9, RGB(110,66,32)); ring(cx, cy - 4, 84, 3, t->edge);
        for (int i = 0; i < 12; i++) { int a = i * 64 / 12 - f / 9; ellipse(cx + wave(a + 16) * 88, cy - 4 + wave(a) * 88, 4, 4, RGB(255,214,120)); }
        for (int i = -4; i <= 4; i++) {        /* tongues of the eternal flame */
            float bx = cx + i * 13, h = 84 - (i * i) * 3.4f + wave(f * 4 + i * 23) * 14 + br + (rage ? 18 : 0);
            tri3(bx - 17, cy + 52, RGBA(210,50,14,230), bx + wave(f * 2 + i * 11) * 9, cy + 52 - h, RGBA(255,130,30,0), bx + 17, cy + 52, RGBA(210,50,14,230));
            tri3(bx - 9, cy + 52, RGB(255,170,50), bx + wave(f * 3 + i * 17) * 6, cy + 52 - h * 0.66f, RGBA(255,214,110,60), bx + 9, cy + 52, RGB(255,170,50));
        }
        glow(cx, cy + 34, 62, 46, RGBA(255,244,200,200));
        quad(cx - 82, cy + 52, cx + 82, cy + 52, cx + 62, cy + 74, cx - 62, cy + 74, t->back);
        rect(cx - 88, cy + 48, 176, 6, RGB(140,90,40));
        quad(cx - 30, cy + 74, cx + 30, cy + 74, cx + 54, cy + 150, cx - 54, cy + 150, t->back);
        for (int i = -1; i <= 1; i += 2) { p_colonnade(cx + i * 150 - 14, cy + 100, i, t, t->back); p_colonnade(cx + i * 212 - 14, cy + 124, i, t, t->back); p_banner(cx + i * 180 - 14, cy + 110, i + 2, t, t->back); }
        for (int i = 0; i < 24; i++) { int a = (f * (1 + i % 3) + i * 41) % 240; rect(cx - 210 + hashi(i, 5) % 420 + wave(f + i * 9) * 7, cy + 130 - a, 2, 2, fade_to(RGB(255,196,90), 230 - a * 230 / 240)); }
    } break;
    case 9: {                                  /* THE CATALOGUE: a wheel of drawers */
        glow(cx, cy - 16, 210, 160, rage ? RGBA(150,90,255,90) : RGBA(90,130,255,80));
        for (int i = -1; i <= 1; i += 2) { p_shelves(cx + i * 176 - 26, cy + 100, 3 + i, t, t->back); p_shelves(cx + i * 118 - 26, cy + 122, 8 + i, t, t->back); }
        ellipse(cx, cy - 16, 82, 82, t->back); ring(cx, cy - 16, 88, 5, t->edge);
        for (int ringi = 0; ringi < 3; ringi++) for (int i = 0; i < 12; i++) {
            int a = i * 64 / 12 + (ringi & 1 ? -1 : 1) * f / (rage ? 3 : 9);
            float r = 24 + ringi * 22, px = cx + wave(a + 16) * r, py = cy - 16 + wave(a) * r;
            rect(px - 5, py - 4, 10, 8, mixc(t->far, t->edge, 30 + ringi * 24)); rect(px - 1, py - 1, 3, 2, RGB(230,220,180));
        }
        ellipse(cx, cy - 16, 13, 13, RGB(8,10,30)); ellipse(cx + wave(f / 3 + 16) * 4, cy - 16 + wave(f / 2) * 3, 5, 5, rage ? RGB(210,140,255) : RGB(140,180,255));
        for (int i = 0; i < 16; i++) { int a = (f * (1 + (i & 1)) + i * 37) % 240; float px = cx - 190 + hashi(i, 8) % 380 + wave(f + i * 9) * 12, py = cy + 130 - a;
            quad(px - 5, py, px + 4, py - 3, px + 6, py + 4, px - 3, py + 6, RGBA(232,226,200, rage ? 190 : 120)); }
    } break;
    case 10: {                                 /* THE EYRIE: a nest above the storm */
        glow(cx, cy - 20, 230, 160, rage ? RGBA(255,220,170,80) : RGBA(220,255,240,70));
        for (int i = 0; i < 9; i++) { float x = cx - 250 + (float)((i * 71 + f / (1 + i % 3)) % 500); float y = cy - 84 + (i * 29) % 76;
            ellipse(x, y, 52, 13, fade_to(rage ? RGB(70,70,90) : RGB(120,140,140), 150)); ellipse(x + 20, y - 8, 28, 12, fade_to(rage ? RGB(70,70,90) : RGB(120,140,140), 150)); }
        if (rage && f % 90 < 8) { float x = cx - 120 + (f / 90 * 97) % 240; limb(x, cy - 80, x - 14, cy - 30, 3, 2, RGB(255,255,230)); limb(x - 14, cy - 30, x + 4, cy - 16, 2, 2, RGB(255,255,230)); limb(x + 4, cy - 16, x - 10, cy + 40, 2, 1, RGB(255,255,230)); }
        uint32_t c = t->back;
        quad(cx - 40, cy + 44, cx + 40, cy + 44, cx + 66, cy + 160, cx - 66, cy + 160, c);
        for (int i = 0; i < 22; i++) { float x = cx - 100 + i * 9.5f; int h = hashi(i, 12);
            limb(x - 24, cy + 40 + h % 22, x + 30, cy + 20 + (h >> 4) % 34, 4, 1.5f, i & 1 ? c : t->far); }
        for (int i = -1; i <= 1; i += 2) { ellipse(cx + i * 24, cy + 28, 15, 19, mixc(c, t->edge, 96)); p_cliff(cx + i * 196 - 20, cy + 40, i + 5, t, c); }
        for (int i = 0; i < 16; i++) { float x = cx + 240 - (float)((f * (3 + i % 3) + i * 83) % 480), y = cy - 70 + (i * 47) % 190 + wave(f + i * 11) * 8;
            tri(x - 7, y, x + 6, y - 3, x + 2, y + 2, RGBA(240,250,236,150)); }
    } break;
    case 11: {                                 /* THE ESCAPE WHEEL */
        int spin = f / (rage ? 2 : 5);
        glow(cx, cy - 6, 220, 170, RGBA(255, rage ? 130 : 190, 60, 90));
        gear(cx, cy - 8, 92, spin, t->back, t->horizon);
        gear(cx, cy - 8, 60, -spin * 2, t->far, t->horizon);
        gear(cx - 158, cy + 30, 48, -spin * 2, t->back, t->horizon); gear(cx + 160, cy - 40, 56, -spin, t->back, t->horizon);
        for (int i = 0; i < 12; i++) ellipse(cx + CS[i] * 76, cy - 8 + SN[i] * 76, 4, 4, RGB(250,214,126));
        limb(cx, cy - 8, cx + wave(spin / 3 + 16) * 66, cy - 8 + wave(spin / 3) * 66, 7, 1, t->edge);
        limb(cx, cy - 8, cx + wave(spin + 16) * 46, cy - 8 + wave(spin) * 46, 5, 1, RGB(255,236,176));
        ellipse(cx, cy - 8, 10, 10, t->edge);
        float s = sway(rage ? 8 : 4, 0) * 66;                /* the great pendulum */
        limb(cx, cy - 112, cx + s, cy + 74, 5, 5, t->back); ellipse(cx + s, cy + 76, 22, 22, t->back); ring(cx + s, cy + 76, 14, 3, t->edge);
        for (int i = -1; i <= 1; i += 2) { rect(cx + i * 208 - 12, cy - 140, 24, 300, t->back); for (int k = 0; k < 7; k++) rect(cx + i * 208 - 17, cy - 100 + k * 38, 34, 6, t->far); }
    } break;
    case 12: {                                 /* THE PICKLED THRONE */
        glow(cx, cy + 10, 220, 170, rage ? RGBA(255,130,120,110) : RGBA(255,214,204,70));
        for (int i = -3; i <= 3; i++) {        /* a crown of crystal behind the seat */
            float h = 150 - i * i * 11 + (rage ? wave(f * 2 + i * 17) * 8 : 0), x = cx + i * 28;
            tri3(x - 18, cy + 60, t->back, x + i * 9, cy + 60 - h, mixc(t->back, t->edge, 160), x + 18, cy + 60, t->back);
            tri(x - 4, cy + 60, x + i * 9, cy + 60 - h, x + 6, cy + 60, fade_to(t->edge, 50));
        }
        rect(cx - 52, cy + 10, 104, 150, t->back); rect(cx - 66, cy + 52, 132, 12, t->far);
        for (int i = -1; i <= 1; i += 2) { rect(cx + i * 62 - 9, cy + 16, 18, 140, t->back); ellipse(cx + i * 62, cy + 14, 12, 12, t->far);
            p_niches(cx + i * 168 - 45, cy + 106, 4 + i, t, t->back); p_saltcol(cx + i * 108, cy + 90, 7 + i, t, t->far); }
        for (int i = 0; i < 26; i++) { int a = (f * (1 + i % 2) + i * 31) % 230; rect(cx - 220 + hashi(i, 15) % 440 + wave(f / 2 + i * 7) * 3, cy - 110 + a, 2, 2, fade_to(RGB(255,244,238), 200)); }
    } break;
    case 13: {                                 /* THE LOOKING GLASS */
        glow(cx, cy - 16, 200, 170, rage ? RGBA(255,150,230,90) : RGBA(190,236,255,80));
        ellipse(cx, cy - 8, 82, 112, t->back);
        ellipse(cx, cy - 8, 72, 102, rage ? RGB(90,52,104) : RGB(70,106,150));
        for (int i = 0; i < 5; i++) { float y = cy - 80 + (float)((f / 2 + i * 38) % 160);
            tri(cx - 56, y + 20, cx + 56, y - 14, cx + 56, y - 6, RGBA(255,255,255,26)); }
        { float s = sway(2, 0) * 10;                    /* two figures that never quite match */
          for (int i = -1; i <= 1; i += 2) { float px = cx + i * 28 + i * s; ellipse(px, cy - 30 + i * wave(f / 2) * 4, 9, 11, RGBA(214,236,255,70)); tri(px - 18, cy + 66, px, cy - 20, px + 18, cy + 66, RGBA(214,236,255,56)); } }
        ring(cx, cy - 8, 78, 2, t->edge);
        if (rage) for (int i = 0; i < 7; i++) limb(cx + 6, cy - 22, cx + CS[(i * 5) % 12] * 66, cy - 22 + SN[(i * 5) % 12] * 84, 1.6f, 0.4f, RGBA(255,255,255,170));
        for (int i = 0; i < 12; i++) ellipse(cx + CS[i] * 80, cy - 8 + SN[i] * 108, 5, 5, mixc(t->far, t->edge, 90));
        for (int i = -1; i <= 1; i += 2) { p_mirrors(cx + i * 140 - 16, cy + 96, 6, t, t->back); p_mirrors(cx + i * 196 - 16, cy + 108, 9, t, t->far); p_topiary(cx + i * 108 - 16, cy + 108, 2, t, t->back); }
    } break;
    case 14: {                                 /* THE BOTTOM OF IT: every broken vow looks up */
        int open = rage ? 34 : 20;
        glow(cx, cy - 24, 260, 180, RGBA(130,50,230,120));
        rays(cx, cy - 24, 330, 11, -f / (rage ? 4 : 11), RGBA(180,100,255, rage ? 50 : 28));
        for (int i = 0; i < 3; i++) ring(cx, cy - 24, 104 + i * 24 + wave(f / 2 + i * 21) * 5, 2, RGBA(150,90,230,120 - i * 30));
        tri(cx - 104, cy - 24, cx, cy - 24 - open * 2, cx + 104, cy - 24, RGB(216,196,240)); tri(cx - 104, cy - 24, cx, cy - 24 + open * 2, cx + 104, cy - 24, RGB(216,196,240));
        ellipse(cx + wave(f / 4) * 14, cy - 24, open, open, rage ? RGB(230,70,200) : RGB(140,70,220));
        ellipse(cx + wave(f / 4) * 14, cy - 24, 6, open * 0.8f, RGB(4,1,10));
        for (int i = -5; i <= 5; i++) { float sw = sway(2, i * 13) * 8; limb(cx + i * 34, cy + 160, cx + i * 40 + sw, cy + 56 + (i * i) % 22, 22, 2, t->back); }
        for (int i = -1; i <= 1; i += 2) { limb(cx + i * 230, cy - 150, cx + i * 130, cy - 20, 34, 3, t->back); chain(cx + i * 150, 140, 20 + i, t->back); }
        for (int i = 0; i < 14; i++) p_voidshard(cx - 220 + i * 34, 0, i + 3, t, t->far);
    } break;
    case 15: {                                 /* THE LAST MARGIN: one lamp over an endless page */
        glow(cx, cy - 30, 190, 150, rage ? RGBA(120,140,255,100) : RGBA(255,224,170,70));
        for (int i = -1; i <= 1; i += 2) { p_shelves(cx + i * 190 - 26, cy + 100, 12 + i, t, t->back); p_shelves(cx + i * 136 - 26, cy + 118, 15 + i, t, t->back); }
        float roll = sway(2, 0) * 4;
        quad(cx - 92, cy - 96, cx + 92, cy - 96, cx + 80 + roll, cy + 90, cx - 80 + roll, cy + 90, RGB(150,144,126));
        ellipse(cx, cy - 96, 98, 9, t->far); ellipse(cx + roll, cy + 90, 88, 9, t->far);
        int lines = (f / (rage ? 3 : 8)) % 120;              /* the page writes itself */
        for (int i = 0; i < 12 && i * 10 <= lines; i++) { float w = (float)(70 + hashi(i, 3) % 70); if (i == lines / 10) w = w * (lines % 10) / 10;
            rect(cx - 70, cy - 80 + i * 13, w, 3, rage ? RGB(40,50,150) : RGB(54,44,66)); }
        limb(cx + 120, cy - 120, cx + 60 + sway(6, 0) * 20, cy - 20, 7, 2, t->back);
        for (int i = 0; i < 5; i++) tri(cx + 114 - i * 9, cy - 112 + i * 13, cx + 146 - i * 8, cy - 112 + i * 13, cx + 108 - i * 9, cy - 99 + i * 13, t->back);
    } break;
    case 16: {                                 /* THE ROOKERY: the old king's perch */
        glow(cx, cy, 240, 170, rage ? RGBA(255,90,60,100) : RGBA(255,170,110,80));
        ellipse(cx, cy - 20, 62, 62, rage ? RGB(196,80,60) : RGB(226,160,110));
        for (int i = 0; i < 11; i++) { int a = f * (rage ? 2 : 1) / 3 + i * 6; float x = cx + wave(a + 16 + i * 5) * (90 + i * 11), y = cy - 40 + wave(a + i * 5) * (26 + i * 3);
            float fl = wave(f * 4 + i * 13) * 5; limb(x - 9, y - fl, x, y, 1, 3, t->back); limb(x + 9, y - fl, x, y, 1, 3, t->back); }
        uint32_t c = t->back;
        rect(cx - 9, cy + 10, 18, 150, c); rect(cx - 96, cy + 14, 192, 9, c);
        for (int i = -1; i <= 1; i += 2) { rect(cx + i * 88 - 4, cy - 28, 8, 46, c); tri(cx + i * 88 - 12, cy - 28, cx + i * 88, cy - 48, cx + i * 88 + 12, cy - 28, c);
            p_cliff(cx + i * 170 - 20, cy + 30, i + 9, t, c); chain(cx + i * 58, 118, i * 9, c); }
        for (int i = -4; i <= 4; i++) { ellipse(cx + i * 20, cy + 112 + (i & 1) * 6, 7, 7, mixc(c, t->edge, 80)); limb(cx + i * 20 - 14, cy + 126, cx + i * 20 + 14, cy + 118, 3, 3, mixc(c, t->edge, 60)); }
    } break;
    }
}

/* ---------------------------- the Colosseum ------------------------------ */
static void colosseum(int boss, const Theme *t) {
    float shift = (G.cam - 80) * 0.18f;
    glow(240 - shift * 0.4f, 6, 210, 110, fade_to(t->edge, 80));
    for (int i = 0; i < 30; i++) rect((float)(hashi(i, 21) % 480), (float)(hashi(i, 22) % 48), 1, 1, fade_to(RGB(240,236,220), 90 + (int)(wave(G.frame + i * 9) * 70)));
    for (int tier = 0; tier < 3; tier++) {
        float y = 74 + tier * 50.0f, par = shift * (1.0f + tier * 0.25f);
        uint32_t wall = mixc(t->far, t->back, tier * 128), hole = mixc(t->sky, wall, 90);
        rect(0, y - 34, SCREEN_W, 52, wall);
        rect(0, y - 36, SCREEN_W, 3, fade_to(t->side, 255));
        for (int i = -2; i < 13; i++) {
            float x = i * 54 - par + (tier & 1) * 27;
            x = x - 540.0f * (int)(x / 540.0f); if (x < -40) x += 540;
            arch(x, y + 8, 30, 20, hole);
            rect(x + 24, y - 32, 6, 48, mixc(wall, t->edge, 28));
            for (int k = 0; k < 3; k++) {       /* the crowd */
                int id = tier * 97 + i * 7 + k;
                float cheer = G.fighting || G.mode < BOSS_COUNT ? fabsf(wave(G.frame * 3 + hashi(id, 1) % 64)) * (G.b.state == BS_STAGGER || G.b.state == BS_DEAD ? 6 : 1.6f) : 0;
                float hx = x - 10 + k * 10, hy = y + 6 - hashi(id, 2) % 4 - cheer;
                uint32_t body = mixc(wall, t->edge, 62 + hashi(id, 5) % 50);
                ellipse(hx, hy - 4, 3, 3, body); tri(hx - 5, y + 9, hx, hy - 3, hx + 5, y + 9, body);
                if (G.b.state == BS_DEAD && (hashi(id, 3) & 1)) limb(hx - 3, hy, hx - 7, hy - 9, 2, 1, body);
                if (hashi(id, 4) % 11 == 0) rect(hx - 1, hy - 5, 2, 2, fade_to(t->mote, 200));
            }
        }
        rect(0, y + 9, SCREEN_W, 6, mixc(wall, t->edge, 46));
    }
    rect(0, 198, SCREEN_W, 74, t->back);
    for (int i = 0; i < 4; i++) {                /* banners and braziers */
        float x = 66 + i * 120 - shift * 1.7f, s = sway(3, i * 17) * 4;
        quad(x, 36, x + 26, 36, x + 26 + s, 112, x + s, 112, mixc(t->side, t->sky, 90));
        tri(x + s, 112, x + 13 + s, 112, x + s, 126, mixc(t->side, t->sky, 90)); tri(x + 26 + s, 112, x + 13 + s, 112, x + 26 + s, 126, mixc(t->side, t->sky, 90));
        ring(x + 13 + s * 0.6f, 70, 8, 2, t->edge); rect(x - 4, 33, 34, 4, t->edge);
        float bx = x + 66, flame = 11 + wave(G.frame * 5 + i * 19) * 4;
        rect(bx - 3, 168, 6, 70, RGB(46,40,48)); quad(bx - 10, 160, bx + 10, 160, bx + 6, 170, bx - 6, 170, RGB(90,80,86));
        glow(bx, 152, 34, 32, fade_to(t->mote, 100));
        tri(bx - 7, 160, bx + wave(G.frame * 4 + i) * 3, 160 - flame * 2, bx + 7, 160, RGB(255,150,50));
        tri(bx - 3, 160, bx, 160 - flame, bx + 3, 160, RGB(255,236,170));
    }
    (void)boss;
}

static void motes(const Theme *t, int par, int pary) {
    int speed_mul = t->rise ? (t->rise < 0 ? -t->rise : t->rise) : 1;
    for (int i = 0; i < 22; i++) {                        /* embers, snow or spores */
        int speed = 1 + (i % 3);
        int travel = ((G.frame * speed * speed_mul / 4 + i * 67 + pary) % SCREEN_H + SCREEN_H) % SCREEN_H;
        float y = (float)(t->rise > 0 ? SCREEN_H - travel : travel);
        float x = (float)(((i * 149 - par) % SCREEN_W + SCREEN_W) % SCREEN_W) + wave(G.frame / 2 + i * 7) * 8;
        if (i % 7 == 0) glow(x, y, 6, 6, fade_to(t->mote, 70));
        rect(x, y, 2, 2, fade_to(t->mote, 45 + (i % 3) * 45));
    }
}

void draw_background(void) {
    int ti = theme_index();
    const Theme *t = &THEME[ti];
    ox = 0; oy = 0;
    vgrad(0, 0, SCREEN_W, 190, t->sky, t->horizon);
    vgrad(0, 190, SCREEN_W, SCREEN_H - 190, t->horizon, t->back);
    int boss = -1;
    if (G.screen != SC_TITLE && G.screen != SC_HALL) {
        if (G.adventure && ROOMS[G.room].boss < BOSS_COUNT) boss = ROOMS[G.room].boss;
        else if (!G.adventure && G.mode < BOSS_COUNT) boss = G.mode;
    }
    if (G.screen == SC_HALL) colosseum(0, t);
    else if (boss >= 0 && !G.adventure) colosseum(boss, t);
    else if (boss >= 0) {
        int rage = G.b.kind == boss && G.b.phase == 2 && G.b.state != BS_DEAD;
        boss_scene(boss, t, 240 - (G.cam - 80) * 0.3f, 118, rage);
    } else biome_layers(ti, t);
    motes(t, G.screen == SC_TITLE ? G.frame / 2 : (int)(G.cam * 0.8f), G.screen == SC_TITLE ? 0 : (int)(G.camy * 0.5f));
}

void draw_vignette(void) {
    ox = oy = 0;
    uint32_t k = RGBA(0,0,0,110), n = RGBA(0,0,0,0);
    vgrad(0, 0, SCREEN_W, 34, k, n);
    hgrad(0, 0, 40, SCREEN_H, k, n);
    hgrad(SCREEN_W - 40, 0, 40, SCREEN_H, n, k);
}

/* -------------------------------- terrain -------------------------------- */
/* a breakable wall or floor: pale seams that anyone paying attention can read */
static void crack_marks(const Solid *s, const Theme *t) {
    float w = s->x1 - s->x0, h = s->y1 - s->y0, cx = (s->x0 + s->x1) / 2, cy = (s->y0 + s->y1) / 2;
    uint32_t seam = fade_to(t->edge, 190);
    rect(s->x0, s->y0, w, h, fade_to(t->side, 80));
    if (h > w) {
        float y = s->y0 + 3;
        for (int k = 0; k < 5; k++) { float nx = cx + ((k & 1) ? w * 0.28f : -w * 0.22f), ny = y + (h - 6) / 5;
            limb(k ? cx + ((k & 1) ? -w * 0.22f : w * 0.28f) : cx, y, nx, ny, 1.6f, 1.2f, seam);
            if (k & 1) limb(nx, ny, s->x0 + 1, ny + 6, 1.2f, 0.4f, seam);
            else limb(nx, ny, s->x1 - 1, ny - 5, 1.2f, 0.4f, seam);
            y = ny; }
    } else {
        float x = s->x0 + 3;
        for (int k = 0; k < 6; k++) { float ny = cy + ((k & 1) ? h * 0.24f : -h * 0.24f), nx = x + (w - 6) / 6;
            limb(x, k ? cy + ((k & 1) ? -h * 0.24f : h * 0.24f) : cy, nx, ny, 1.6f, 1.2f, seam);
            if (k % 3 == 1) limb(nx, ny, nx + 7, s->y1 - 1, 1.0f, 0.4f, seam);
            x = nx; }
    }
}

void draw_features(void) {
    for (int i = 0; i < updraft_count; i++) {       /* rising air: faint columns and flecks */
        const Solid *u = &updrafts[i];
        float w = u->x1 - u->x0, h = u->y1 - u->y0;
        if (u->x1 < G.cam || u->x0 > G.cam + SCREEN_W || u->y1 < G.camy || u->y0 > G.camy + SCREEN_H) continue;
        vgrad(u->x0, u->y0, w, h, RGBA(190,250,255,20), RGBA(190,250,255,90));
        rect(u->x0, u->y0, 1, h, RGBA(214,252,255,70)); rect(u->x1 - 1, u->y0, 1, h, RGBA(214,252,255,70));
        for (int k = 0; k < (int)h / 44; k++) {        /* arrows climbing the column */
            float y = u->y1 - 10 - (float)((G.frame * 2 + k * 44) % (int)(h - 16)), x = u->x0 + w / 2;
            limb(x - 9, y + 6, x, y, 2, 2, RGBA(240,255,255,170)); limb(x, y, x + 9, y + 6, 2, 2, RGBA(240,255,255,170));
        }
        for (int k = 0; k < (int)w; k += 8) rect(u->x0 + k + 1, u->y1 - 3, 5, 3, RGB(70,92,100));
        for (int k = 0; k < 18; k++) {
            float y = u->y1 - (float)((G.frame * (3 + k % 3) + k * 61) % (int)h);
            float x = u->x0 + 5 + (float)(hashi(k, i + 40) % (int)(w - 10)) + wave(G.frame + k * 9) * 3;
            rect(x, y, 1, 7 + k % 3 * 3, RGBA(240,255,255,180));
        }
    }
    for (int i = 0; i < lantern_count; i++) {
        float x = lanterns[i].x, y = lanterns[i].y;
        if (x < G.cam - 40 || x > G.cam + SCREEN_W + 40 || y < G.camy - 40 || y > G.camy + SCREEN_H + 40) continue;
        float dx = x - G.p.x, dy = y - (G.p.y - 10);
        int ready = (G.p.abil & AB_HOOK) && dy <= -18 && dx * dx + dy * dy < HOOK_RANGE * HOOK_RANGE;
        float pulse = wave(G.frame * 2 + i * 21);
        glow(x, y, 20 + pulse * 3, 20 + pulse * 3, ready ? RGBA(120,230,255,130) : RGBA(255,196,110,80));
        limb(x, y - 20, x, y - 6, 1, 1, RGB(150,130,110));
        quad(x - 5, y - 3, x, y - 7, x + 5, y - 3, x, y - 1, RGB(110,86,66));
        quad(x - 5, y - 3, x + 5, y - 3, x + 3, y + 6, x - 3, y + 6, ready ? RGB(190,248,255) : RGB(255,214,140));
        rect(x - 4, y + 6, 8, 2, RGB(110,86,66));
        if (ready) ring(x, y + 1, 10 + pulse * 2, 1.2f, RGBA(180,246,255,200));
    }
}

void draw_veils(void) {
    if (!G.adventure) return;
    const Room *r = &ROOMS[G.room];
    const Theme *t = &THEME[theme_index()];
    for (int i = 0; i < r->nsec; i++) {
        const Secret *s = &r->sec[i];
        if (s->type != SEC_VEIL || secret_open(s->id)) continue;
        float x0 = s->x0 <= 16 ? s->x0 - 2 : s->x0, x1 = s->x1 >= G.room_w - 16 ? s->x1 + 2 : s->x1;
        rect(x0, s->y0, x1 - x0, s->y1 - s->y0, t->rock);
        rect(x0, s->y0, x1 - x0, 1, fade_to(t->side, 120));
        for (int k = 0; k < 4; k++) {                    /* the same boulders as real rock */
            int h = hashi(s->id * 7 + k, 91);
            float x = s->x0 + 12 + h % (int)(s->x1 - s->x0 - 24), y = s->y0 + 10 + (h >> 7) % (int)(s->y1 - s->y0 - 20), rr = 5 + (h >> 13) % 6;
            quad(x - rr, y + 1, x - rr * 0.4f, y - rr * 0.55f, x + rr * 0.7f, y - rr * 0.35f, x + rr * 0.35f, y + rr * 0.5f, mixc(t->rock, t->side, 40));
        }
        if ((G.frame + s->id * 37) % 200 < 20) rect((s->x0 + s->x1) / 2, s->y0 + 12 + (G.frame + s->id * 37) % 200 * 2, 2, 2, fade_to(t->mote, 220));   /* a tell */
    }
}

static int covered(float x, float y, int self) {
    for (int i = 0; i < level_count; i++)
        if (i != self && x > level[i].x0 && x < level[i].x1 && y > level[i].y0 && y < level[i].y1) return 1;
    return 0;
}

/* small growths on the exposed top of a surface */
static void top_deco(int b, float x, float y, int h, const Theme *t) {
    switch (b) {
    case 0: if (h % 3 == 0) { limb(x, y, x - 2 + sway(3, h) * 1.5f, y - 4 - h % 5, 2, 0.5f, RGB(122,100,84)); limb(x + 3, y, x + 5, y - 3 - h % 4, 2, 0.5f, RGB(100,82,72)); }
            else if (h % 7 == 0) tri(x - 4, y, x - 1, y - 3, x + 4, y, t->side); break;
    case 1: if (h % 4 == 0) rect(x, y + 4, 2, 2, t->edge);
            if (h % 6 == 0) { rect(x - 6, y + 9, 13, 1, fade_to(RGB(255,130,30), 130 + (int)(wave(G.frame + h % 64) * 90))); rect(x + 1, y + 10, 1, 4, fade_to(RGB(255,130,30), 100)); } break;
    case 2: if (h % 4 == 0) { rect(x - 3, y + 3, 8, 1, t->side); rect(x, y + 6, 8, 1, fade_to(t->side, 130)); } break;
    case 3: if (h % 2 == 0) ellipse(x, y + 1, 5 + h % 4, 2, RGB(46,116,98));
            if (h % 7 == 0) limb(x, y, x + sway(5, h) * 3, y - 8 - h % 6, 1.6f, 0.5f, RGB(80,150,110)); break;
    case 4: if (h % 5 == 0) { rect(x, y - 5, 2, 5, RGB(190,180,150)); ellipse(x + 1, y - 5, 4, 2.5f, h & 8 ? RGB(214,120,170) : RGB(186,228,110)); glow(x + 1, y - 5, 9, 7, RGBA(210,250,140,60)); }
            else if (h % 2) ellipse(x, y + 1, 6, 2, RGB(66,100,48)); break;
    case 5: ellipse(x, y + 0.5f, 7, 2.5f + h % 2, RGB(222,242,255)); if (h % 9 == 0) tri(x - 3, y, x + 1, y - 7, x + 3, y, RGBA(200,236,255,200)); break;
    case 6: if (h % 4 == 0) { limb(x, y, x - 2, y - 4 - h % 4, 1.6f, 0.5f, RGB(120,140,90)); }
            else if (h % 11 == 0) { limb(x - 5, y - 1, x + 5, y - 2, 2, 2, RGB(196,188,160)); ellipse(x - 5, y - 1, 2, 2, RGB(196,188,160)); ellipse(x + 5, y - 2, 2, 2, RGB(196,188,160)); } break;
    case 7: if (h % 9 == 0) { rect(x, y - 6 - h % 3, 2, 6 + h % 3, RGB(226,216,200)); rect(x, y - 9 - h % 3, 2, 3, RGB(255,200,100)); glow(x + 1, y - 8 - h % 3, 10, 10, RGBA(255,206,130,70)); }
            if (h % 2 == 0) rect(x - 6, y + 4, 11, 1, fade_to(t->side, 120)); break;
    case 8: rect(x - 6, y + 4, 12, 1, fade_to(t->edge, 150)); if (h % 3 == 0) quad(x - 3, y + 9, x, y + 6, x + 3, y + 9, x, y + 12, fade_to(t->edge, 120)); break;
    case 9: rect(x - 6, y + 5, 11, 1, fade_to(t->side, 150));
            if (h % 6 == 0) { int n = 1 + h % 3; for (int k = 0; k < n; k++) rect(x - 5 + (k & 1) * 2, y - 3 - k * 3, 10, 3, k & 1 ? RGB(120,84,70) : RGB(196,188,164)); }
            else if (h % 13 == 0) ellipse(x, y + 1, 7, 2, RGBA(60,80,200,200)); break;
    case 10: if (h % 2 == 0) { float s = 2.5f + sway(11, h) * 2.5f; limb(x, y, x + s + 3, y - 4 - h % 4, 1.6f, 0.5f, RGB(166,178,116)); limb(x + 4, y, x + s + 6, y - 3 - h % 3, 1.4f, 0.5f, RGB(140,156,104)); }
            if (h % 11 == 0) ellipse(x - 2, y, 4, 2, t->side); break;
    case 11: rect(x - 6, y + 4, 12, 1, fade_to(t->edge, 120)); rect(x - 1, y + 6, 2, 2, t->edge);
            if (h % 9 == 0) gear(x, y - 3, 5, G.frame / 5 + h % 64, t->side, t->rock); break;
    case 12: ellipse(x, y + 0.5f, 7, 2, fade_to(t->edge, 190));
            if (h % 5 == 0) { quad(x - 3, y, x - 2, y - 5 - h % 4, x + 2, y - 6 - h % 4, x + 3, y, RGBA(252,232,228,220)); }
            else if (h % 17 == 0) { ellipse(x, y - 3, 3, 3, RGB(214,200,186)); rect(x - 2, y - 2, 4, 2, RGB(214,200,186)); } break;
    case 13: rect(x - 6, y + 3, 12, 1, RGBA(255,255,255,70));
            if (h % 5 == 0) { float s = sway(2, h) * 1.5f; limb(x, y, x + s, y - 6 - h % 5, 1.4f, 0.6f, RGB(130,170,180));
                quad(x + s - 3, y - 7 - h % 5, x + s, y - 11 - h % 5, x + s + 3, y - 7 - h % 5, x + s, y - 4 - h % 5, h & 8 ? RGB(255,190,240) : RGB(200,244,255)); } break;
    case 14: if (h % 4 == 0) { limb(x, y, x + sway(3, h) * 3, y - 5 - h % 8, 2, 0.4f, RGB(76,44,116)); }
            if (h % 7 == 0) { int a = (G.frame + h % 80) % 80; rect(x, y - 3 - a * 0.4f, 2, 2, fade_to(t->mote, 190 - a * 2)); } break;
    default: if (h % 5 == 0) rect(x, y + 4, 6, 1, t->side); break;
    }
}

/* what hangs from the underside of a ceiling */
static void under_deco(int b, float x, float y, int h, const Theme *t) {
    if (h % 5 == 0) {
        float len = 5 + h % 9;
        switch (b) {
        case 1: if (h % 10 == 0) chain(x, 0, 0, t->side); rect(x - 1, y, 2, len, t->side); rect(x - 2, y + len, 4, 3, RGB(255,140,50)); return;
        case 2: limb(x, y, x + sway(3, h) * 3, y + len * 2.2f, 1, 1, fade_to(t->edge, 170)); return;
        case 3: case 4: limb(x, y, x + sway(2, h) * 2.5f, y + len * 1.6f, 2.5f, 0.5f, b == 3 ? RGB(40,100,86) : RGB(92,124,58));
            if (h % 10 == 0) { int a = (G.frame + h % 90) % 90; rect(x, y + len * 1.6f + a * a / 90.0f, 2, 2, fade_to(t->mote, 200 - a * 2)); } return;
        case 5: tri(x - 3, y, x, y + len * 1.7f, x + 3, y, RGBA(200,234,255,220)); return;
        case 6: limb(x, y, x + 3, y + len, 2, 0.5f, RGB(96,90,66)); limb(x + 3, y + len, x + 1, y + len + 6, 1, 0.5f, RGB(96,90,66)); return;
        case 7: rect(x, y, 1, len, t->side); ellipse(x + 0.5f, y + len + 2, 2, 3, RGB(255,220,150)); return;
        case 8: tri(x - 3, y, x, y + 5, x + 3, y, t->edge); return;
        case 9: { float s = sway(2, h) * 1.5f; limb(x, y, x + s, y + len, 1, 1, t->side);
            quad(x + s - 4, y + len, x + s + 4, y + len - 1, x + s + 5, y + len + 7, x + s - 3, y + len + 8, RGBA(222,214,190,220)); } return;
        case 10: limb(x, y, x + 3 + sway(9, h) * 3, y + len * 1.5f, 1.6f, 0.4f, RGB(110,130,90)); return;
        case 11: if (h % 10 == 0) { gear(x, y + len * 0.5f, 6, -G.frame / 6, t->side, t->rock); } else { rect(x, y, 1, len + 4, t->side); ellipse(x + 0.5f, y + len + 6, 3, 3, t->edge); } return;
        case 12: tri(x - 4, y, x - 1, y + len * 1.4f, x + 1, y, RGBA(250,228,222,230)); tri(x + 1, y, x + 3, y + len * 0.8f, x + 5, y, RGBA(230,196,192,230)); return;
        case 13: quad(x - 3, y, x + 3, y, x + 1, y + len + 7, x - 2, y + len + 3, RGBA(214,244,255,190)); return;
        case 14: limb(x, y, x + sway(2, h) * 4, y + len * 2.0f, 3, 0.4f, RGB(60,34,96)); return;
        default: break;
        }
    }
    float len = 2 + h % 7;
    tri(x - 6, y - 1, x - 1 + h % 3, y + len, x + 6, y - 1, THEME[b].rock);
}

void draw_terrain(void) {
    int ti = theme_index();
    const Theme *t = &THEME[ti];
    float vx0 = G.cam - 8, vx1 = G.cam + SCREEN_W + 8, vy0 = G.camy - 8, vy1 = G.camy + SCREEN_H + 8;
    uint8_t vis[MAX_SOLID];
    for (int i = 0; i < level_count; i++) {
        const Solid *s = &level[i];
        vis[i] = !(s->x1 < vx0 || s->x0 > vx1 || s->y1 < vy0 || s->y0 > vy1);
        if (vis[i] && G.fighting && (s->x1 <= WALL_L || s->x0 >= G.room_w - WALL_L) && s->y0 == 168 && s->y1 == 232) {
            float h = 64 * G.gate_t / 16.0f;             /* the seal drops into place */
            rect(s->x0, s->y0, s->x1 - s->x0, h, RGB(54,46,50));
            for (float gx = s->x0 + 6; gx < s->x1; gx += 10) rect(gx, s->y0, 3, h, t->side);
            vis[i] = 0;
        }
    }
    /* first every rim, then every rock on top: where two blocks meet, no seam */
    for (int i = 0; i < level_count; i++) {
        if (!vis[i]) continue;
        const Solid *s = &level[i];
        float y0 = s->y0 < -40 ? -40 : s->y0;
        rect(s->x0 - 2, y0 - 2, s->x1 - s->x0 + 4, s->y1 - y0 + 4, t->side);
    }
    for (int i = 0; i < level_count; i++) {
        if (!vis[i]) continue;
        const Solid *s = &level[i];
        float y0 = s->y0 < -40 ? -40 : s->y0;
        rect(s->x0, y0, s->x1 - s->x0, s->y1 - y0, t->rock);
    }
    /* texture, light and growths, drawn only inside the visible span */
    for (int i = 0; i < level_count; i++) {
        if (!vis[i]) continue;
        const Solid *s = &level[i];
        float y0 = s->y0 < -40 ? -40 : s->y0;
        int thin = s->y1 - y0 <= 16;
        int cx0 = (int)(s->x0 > vx0 ? s->x0 : vx0), cx1 = (int)(s->x1 < vx1 ? s->x1 : vx1);
        if (!thin)                                        /* faint boulders inside big masses */
            for (int gx = cx0 / 46; gx <= cx1 / 46; gx++)
                for (int gy = (int)(y0 + 8) / 34; gy * 34 < (int)s->y1 - 14 && gy * 34 < (int)vy1; gy++) {
                    int h = hashi(gx, gy);
                    float x = gx * 46 + 8 + h % 26, y = gy * 34 + 6 + (h >> 5) % 18, r = 5 + (h >> 9) % 9;
                    if (h % 3 || x - r < s->x0 + 2 || x + r > s->x1 - 2 || y - r < y0 + 5 || y + r > s->y1 - 3) continue;
                    quad(x - r, y + 1, x - r * 0.4f, y - r * 0.55f, x + r * 0.7f, y - r * 0.35f, x + r * 0.35f, y + r * 0.5f,
                         mixc(t->rock, t->side, 26 + (h >> 13) % 22));
                }
        if (s->tag) crack_marks(s, t);
        /* walls that can be climbed keep a bright face */
        if (s->grip && s->x1 - s->x0 < 80 && s->x0 > 0 && s->x1 < G.room_w) {
            rect(s->x0, y0, 2, s->y1 - y0, t->edge); rect(s->x1 - 2, y0, 2, s->y1 - y0, t->edge);
            for (float y = y0 + 10; y < s->y1 - 6; y += 14) { rect(s->x0 + 2, y, 5, 2, t->side); rect(s->x1 - 7, y + 7, 5, 2, t->side); }
        }
        if (s->y0 > 0) {                                  /* the top surface, where you stand */
            for (int x = (cx0 / 12) * 12 + 6; x < cx1; x += 12) {
                if (x - 6 < s->x0 || x + 6 > s->x1 || covered((float)x, s->y0 - 3, i)) continue;
                float depth = thin ? s->y1 - s->y0 : 13;
                vgrad((float)x - 6, s->y0, 12, depth, mixc(t->rock, t->side, 190), mixc(t->rock, t->side, thin ? 60 : 0));
                rect((float)x - 6, s->y0, 12, 2, t->edge);
                top_deco(ti, (float)x, s->y0, hashi(x, (int)s->y0), t);
            }
        }
        if (s->y1 < G.room_h) {                           /* the underside */
            for (int x = (cx0 / 12) * 12 + 6; x < cx1; x += 12) {
                if (x - 6 < s->x0 || x + 6 > s->x1 || covered((float)x, s->y1 + 3, i)) continue;
                if (thin) { if (hashi(x, 3) % 3 == 0) tri((float)x - 5, s->y1, (float)x, s->y1 + 3 + hashi(x, 4) % 4, (float)x + 5, s->y1, t->rock); continue; }
                vgrad((float)x - 6, s->y1 - 10, 12, 10, t->rock, mixc(t->rock, t->side, 110));
                under_deco(ti, (float)x, s->y1, hashi(x, (int)s->y1), t);
            }
        }
    }
    for (int i = 0; i < spike_count; i++) {
        glow((spikes[i].x0 + spikes[i].x1) / 2, spikes[i].y1, (spikes[i].x1 - spikes[i].x0) * 0.7f, 20, fade_to(t->edge, 50));
        for (float x = spikes[i].x0; x < spikes[i].x1 - 5; x += 11) {
            if (x < vx0 - 12 || x > vx1 + 12) continue;
            tri3(x, spikes[i].y1, t->side, x + 5.5f, spikes[i].y0 - 2, RGB(250,246,236), x + 11, spikes[i].y1, t->side);
        }
    }
}
