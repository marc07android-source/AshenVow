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
 { RGB(14,18,26),   RGB(40,50,68),   RGB(32,40,54),   RGB(24,30,42),  RGB(10,12,18),  RGB(140,146,166), RGB(84,90,108),  RGBA(190,200,220,255),  1 },
};

int theme_index(void) {
    if (G.screen == SC_TITLE || G.screen == SC_HALL) return 0;
    if (G.adventure) return ROOMS[G.room].biome;
    return G.mode == BOSS_DUMMY ? THEME_COUNT - 1 : G.mode < BOSS_COUNT ? G.mode : 0;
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
    default: {                                 /* the first hearth */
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
