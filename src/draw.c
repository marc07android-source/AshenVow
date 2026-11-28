#include <math.h>
#include "paint.h"
#include "level.h"
#include "world.h"
#include "relics.h"

int ox, oy;                                      /* world-to-screen offset */

void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
    gfx_tri((int)x0 + ox, (int)y0 + oy, (int)x1 + ox, (int)y1 + oy, (int)x2 + ox, (int)y2 + oy, c);
}
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,uint32_t c) {
    tri(x0,y0,x1,y1,x2,y2,c); tri(x0,y0,x2,y2,x3,y3,c);
}
void rect(float x, float y, float w, float h, uint32_t c) { quad(x,y, x+w,y, x+w,y+h, x,y+h, c); }

/* 12-step unit circle from a table: no trig calls for round shapes */
const float CS[13] = { 1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0,.5f,.866f,1 };
const float SN[13] = { 0,.5f,.866f,1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0 };
void ellipse(float x, float y, float rx, float ry, uint32_t c) {
    for (int i = 0; i < 12; i++) tri(x, y, x+CS[i]*rx, y+SN[i]*ry, x+CS[i+1]*rx, y+SN[i+1]*ry, c);
}
void ring(float x, float y, float r, float th, uint32_t c) {
    float q = r - th;
    if (r <= 0 || q < 0) return;
    for (int i = 0; i < 12; i++)
        quad(x+CS[i]*r, y+SN[i]*r, x+CS[i+1]*r, y+SN[i+1]*r, x+CS[i+1]*q, y+SN[i+1]*q, x+CS[i]*q, y+SN[i]*q, c);
}
/* a tapered stroke from one point to another */
void limb(float x0, float y0, float x1, float y1, float w0, float w1, uint32_t c) {
    float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx*dx + dy*dy);
    if (d < 0.5f) return;
    float nx = -dy / d * 0.5f, ny = dx / d * 0.5f;
    quad(x0+nx*w0, y0+ny*w0, x1+nx*w1, y1+ny*w1, x1-nx*w1, y1-ny*w1, x0-nx*w0, y0-ny*w0, c);
}
float wave(int t) {
    static const float q[17] = { 0,.098f,.195f,.290f,.383f,.471f,.556f,.634f,.707f,.773f,.831f,.882f,.924f,.957f,.981f,.995f,1 };
    t &= 63;
    int h = t & 31;
    float v = h <= 16 ? q[h] : q[32 - h];
    return t < 32 ? v : -v;
}

/* ---- 5x7 font: one byte per row, low 5 bits ---- */
static const uint8_t FONT[][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},
 {31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},{31,16,16,30,16,16,31},
 {31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,17,10,4,4,4},
 {31,1,2,4,8,16,31}
};
static const uint8_t *glyph(char c) {
    static const uint8_t dot[7]={0,0,0,0,0,12,12}, colon[7]={0,12,12,0,12,12,0}, dash[7]={0,0,0,31,0,0,0},
        plus[7]={0,4,4,31,4,4,0}, slash[7]={1,1,2,4,8,16,16}, gt[7]={8,4,2,1,2,4,8}, comma[7]={0,0,0,0,12,4,8},
        apos[7]={4,4,8,0,0,0,0};
    if (c >= '0' && c <= '9') return FONT[c - '0'];
    if (c >= 'A' && c <= 'Z') return FONT[c - 'A' + 10];
    switch (c) { case '.': return dot; case ':': return colon; case '-': return dash; case '+': return plus;
                 case '/': return slash; case '\'': return apos; case '>': return gt; case ',': return comma; }
    return 0;
}
static int textw(const char *s, int k) { int n = 0; while (s[n]) n++; return n * 6 * k - k; }
void text(int x, int y, int k, uint32_t c, const char *s) {
    for (; *s; s++, x += 6 * k) {
        const uint8_t *g = glyph(*s);
        if (!g) continue;
        for (int r = 0; r < 7; r++)
            for (int col = 0; col < 5; ) {
                if (!(g[r] & (16 >> col))) { col++; continue; }
                int e = col; while (e < 5 && (g[r] & (16 >> e))) e++;   /* merge runs */
                rect(x + col * k, y + r * k, (e - col) * k, k, c);
                col = e;
            }
    }
}
void ctext(int y, int k, uint32_t c, const char *s) { text((SCREEN_W - textw(s, k)) / 2, y, k, c, s); }

char *put_int(char *o, int v, int width) {
    char t[12]; int n = 0;
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n < width) t[n++] = '0';
    while (n) *o++ = t[--n];
    return o;
}
static void time_str(char *o, int f) {
    o = put_int(o, f / 3600, 1); *o++ = ':'; o = put_int(o, (f / 60) % 60, 2); *o++ = '.';
    o = put_int(o, (f % 60) * 100 / 60, 2); *o = 0;
}

static const char *BOSS_NAME[] = {
    "THE RUST WARDEN", "THE GREAT BELLOWS", "VESPER, THREAD DUELIST", "MOTHER BRINE", "THE BLOOM MATRON",
    "RIMEHEART", "THE GRAVEWRIGHT", "THE PALE CANTOR", "THE FIRST EMBER", "TRAINING ROOM" };

/* one look per biome (and one for training) */
typedef struct { uint32_t sky, back, edge, side, mote; int motif, rise; } Theme;
static const Theme THEME[BIOME_COUNT + 1] = {
 { RGB(30,22,24), RGB(46,32,32), RGB(150,122,112), RGB(96,76,74),  RGBA(255,180,110,255), 0,  1 },
 { RGB(32,16,12), RGB(56,28,20), RGB(190,104,62),  RGB(120,66,44), RGBA(255,140,40,255),  1,  2 },
 { RGB(18,15,28), RGB(36,25,46), RGB(170,110,150), RGB(104,70,100),RGBA(240,200,220,255), 2,  0 },
 { RGB(7,24,30),  RGB(14,44,50), RGB(86,170,164),  RGB(52,104,104),RGBA(160,230,230,255), 3,  1 },
 { RGB(16,22,16), RGB(30,44,28), RGB(140,170,90),  RGB(90,108,62), RGBA(220,250,140,255), 4,  1 },
 { RGB(16,28,46), RGB(32,54,80), RGB(190,228,250), RGB(112,160,196),RGBA(235,248,255,255),5, -2 },
 { RGB(20,22,18), RGB(36,40,30), RGB(180,174,142), RGB(112,110,90),RGBA(180,220,140,255), 6, -1 },
 { RGB(24,20,40), RGB(40,34,64), RGB(190,176,236), RGB(120,108,166),RGBA(255,236,180,255),7,  1 },
 { RGB(26,8,12),  RGB(54,18,18), RGB(240,180,80),  RGB(150,100,50),RGBA(255,170,60,255),  8,  2 },
 { RGB(18,22,30), RGB(28,35,46), RGB(112,116,130), RGB(80,84,98),  RGBA(190,200,220,255), 0,  1 },
};
static int theme_index(void) {
    if (G.screen == SC_TITLE || G.screen == SC_HALL) return 0;
    if (G.adventure) return ROOMS[G.room].biome;
    return G.b.kind == BOSS_DUMMY || G.mode == BOSS_DUMMY ? BIOME_COUNT : G.mode < BOSS_COUNT ? G.mode : 0;
}

static void motif(int kind, float x, float y, int i, uint32_t c) {
    switch (kind) {
    case 1:                                              /* chimneys and pipes */
        rect(x + 6, y - 20, 26, 190, c); rect(x, y - 20, 38, 8, c); rect(x, y + 60, 96, 7, c);
        ellipse(x + 62, y + 63, 11, 11, c); break;
    case 2:                                              /* looms and hanging thread */
        rect(x, y - 80, 2, 120 + (i % 3) * 40, c); rect(x + 30, y - 80, 1, 90 + (i % 2) * 70, c);
        quad(x - 10, y + 40, x + 1, y + 24, x + 12, y + 40, x + 1, y + 70, c);
        rect(x + 48, y + 20, 32, 46, c); rect(x + 44, y + 16, 40, 4, c); break;
    case 3:                                              /* drowned pillars and ripples */
        rect(x, y, 22, 170, c); rect(x - 6, y, 34, 6, c);
        for (int k = 0; k < 3; k++) rect(x + 30 + wave(G.frame / 2 + k * 20 + i * 9) * 6, y + 90 + k * 22, 40, 2, c);
        break;
    case 4:                                              /* giant mushrooms */
        rect(x + 22, y + 30, 10 + (i % 2) * 6, 150, c);
        ellipse(x + 28, y + 30, 38 - (i % 3) * 6, 19, c); ellipse(x + 62, y + 118, 18, 9, c); rect(x + 59, y + 118, 6, 60, c);
        break;
    case 5:                                              /* crystal spires */
        tri(x, y + 170, x + 22, y - 30 + (i % 3) * 30, x + 44, y + 170, c);
        tri(x + 34, y + 170, x + 62, y + 40, x + 80, y + 170, c); break;
    case 6:                                              /* bare trees and headstones */
        limb(x + 20, y + 175, x + 24, y + 40, 14, 6, c); limb(x + 23, y + 80, x - 8, y + 36, 6, 1, c);
        limb(x + 24, y + 56, x + 60, y + 6, 6, 1, c); limb(x + 44, y + 30, x + 40, y - 4, 3, 1, c);
        rect(x + 56, y + 130, 18, 40, c); ellipse(x + 65, y + 130, 9, 9, c); break;
    case 7:                                              /* organ pipes */
        for (int k = 0; k < 5; k++) { rect(x + k * 11, y + 20 + ((k * 37 + i * 13) % 50), 7, 150, c); ellipse(x + k * 11 + 3.5f, y + 20 + ((k * 37 + i * 13) % 50), 3.5f, 3, c); }
        break;
    case 8:                                              /* throne columns and banners */
        rect(x, y - 40, 18, 220, c); rect(x - 5, y - 40, 28, 7, c);
        quad(x + 40, y - 10, x + 70, y - 10, x + 70, y + 80, x + 40, y + 80, c);
        tri(x + 40, y + 80, x + 55, y + 62, x + 40, y + 62, c); tri(x + 40, y + 80, x + 55, y + 100, x + 70, y + 80, c);
        break;
    default:                                             /* ruined arches */
        rect(x, y, 34, 160, c); ellipse(x + 17, y, 17, 24, c); break;
    }
}

static void background(void) {
    const Theme *t = &THEME[theme_index()];
    ox = 0; oy = 0;
    rect(0, 0, SCREEN_W, SCREEN_H, t->sky);
    int par = G.screen == SC_TITLE ? G.frame / 4 : (int)(G.cam * 0.4f);
    int pary = G.screen == SC_TITLE ? 0 : (int)(G.camy * 0.35f);
    for (int i = 0; i < 7; i++) {                        /* parallax scenery */
        float x = (float)(((i * 96 - par) % 672 + 672) % 672 - 96);
        for (int row = 0; row < 2; row++) {
            float y = 80.0f + row * 230 - pary;
            if (y > SCREEN_H + 90 || y + 190 < 0) continue;
            motif(t->motif, x, y, i, t->back);
        }
    }
    for (int i = 0; i < 18; i++) {                       /* embers, snow or spores */
        int speed = 1 + (i % 3);
        int travel = (G.frame * speed * (t->rise ? (t->rise < 0 ? -t->rise : t->rise) : 1) / 4 + i * 67 + pary) % SCREEN_H;
        float y = (float)(t->rise > 0 ? SCREEN_H - travel : travel);
        float x = (float)(((i * 149 - par * 2) % SCREEN_W + SCREEN_W) % SCREEN_W) + wave(G.frame / 2 + i * 7) * 8;
        rect(x, y, 2, 2, (t->mote & 0x00ffffffu) | ((uint32_t)(45 + (i % 3) * 40) << 24));
    }
}

static void draw_level(void) {
    const Theme *t = &THEME[theme_index()];
    for (int i = 0; i < level_count; i++) {
        const Solid *s = &level[i];
        float x0 = s->x0, x1 = s->x1, y0 = s->y0 < -40 ? -40 : s->y0, y1 = s->y1;
        if (x1 < G.cam - 4 || x0 > G.cam + SCREEN_W + 4 || y1 < G.camy - 4 || y0 > G.camy + SCREEN_H + 4) continue;
        int gate = G.fighting && (x1 <= WALL_L || x0 >= G.room_w - WALL_L) && y0 == 168 && y1 == 232;
        if (gate) {                                      /* seal gate drops into place */
            float h = 64 * G.gate_t / 16.0f;
            rect(x0, y0, x1 - x0, h, RGB(54,46,50));
            for (float gx = x0 + 6; gx < x1; gx += 10) rect(gx, y0, 3, h, t->side);
            continue;
        }
        rect(x0, y0, x1 - x0, y1 - y0, RGB(8,9,13));
        if (y0 > 0) rect(x0, y0, x1 - x0, 2, t->edge);
        if (s->grip) { rect(x0, y0, 2, y1 - y0, t->side); rect(x1 - 2, y0, 2, y1 - y0, t->side); }
        else if (y0 > 0 && y1 - y0 < 100) rect(x0, y1 - 2, x1 - x0, 2, t->back);
    }
    for (int i = 0; i < spike_count; i++)
        for (float x = spikes[i].x0; x < spikes[i].x1 - 5; x += 11) {
            if (x < G.cam - 12 || x > G.cam + SCREEN_W + 12) continue;
            tri(x, spikes[i].y1, x + 5.5f, spikes[i].y0, x + 11, spikes[i].y1, t->edge);
        }
}

static void prompt(float x, float y, const char *s) {
    int n = 0; while (s[n]) n++;
    rect(x - n * 3 - 3, y - 3, n * 6 + 5, 13, RGBA(0,0,0,170));
    text((int)x - n * 3 + ox, (int)y + oy, 1, RGB(240,236,228), s);
}
static int near_x(float x) { return G.screen == SC_PLAY && G.p.state != PS_SIT && fabsf(G.p.x - x) < 20 && G.p.y > G.room_h - 48; }

static void draw_props(void) {
    if (!G.adventure) return;
    const Room *r = &ROOMS[G.room];
    float floor_y = (float)(G.room_h - 40);
    if (r->gate_to >= 0) {                               /* a doorway to another area */
        float x = (float)r->gate_x, y = floor_y;
        int to = ROOMS[r->gate_to].biome, open = gate_open(r->gate_lock);
        const Theme *t = &THEME[to];
        rect(x - 22, y - 46, 44, 46, RGB(60,60,72)); ellipse(x, y - 46, 22, 18, RGB(60,60,72));
        rect(x - 16, y - 42, 32, 42, open ? t->back : RGB(20,20,26)); ellipse(x, y - 42, 16, 13, open ? t->back : RGB(20,20,26));
        if (open) for (int i = 0; i < 5; i++) {
            int a = (G.frame / 2 + i * 13) % 40;
            rect(x - 12 + i * 6, y - 6 - a, 2, 3, (t->mote & 0x00ffffffu) | ((uint32_t)(220 - a * 5) << 24));
        } else { rect(x - 16, y - 30, 32, 3, t->side); rect(x - 16, y - 16, 32, 3, t->side); ring(x, y - 40, 6, 2, t->edge); }
        if (near_x(x)) { prompt(x, y - 84, BIOME_NAME[to]); prompt(x, y - 72, open ? "UP: ENTER" : "UP: SEALED"); }
    }
    if (r->bench_x) {
        float x = (float)r->bench_x, y = floor_y;
        rect(x - 16, y - 7, 32, 3, RGB(150,112,76));
        rect(x - 13, y - 4, 3, 4, RGB(90,70,52)); rect(x + 10, y - 4, 3, 4, RGB(90,70,52));
        rect(x + 22, y - 38, 2, 38, RGB(90,92,104));
        ellipse(x + 23, y - 40, 11 + wave(G.frame * 3), 11 + wave(G.frame * 3), RGBA(255,200,110,50));
        ellipse(x + 23, y - 40, 4, 5, RGB(255,214,140));
        if (near_x(x)) prompt(x, y - 66, "UP: REST");
        if (G.p.state == PS_SIT && G.p.t > 8) prompt(x, y - 66, "TRIANGLE: RELICS");
    }
    if (r->npc != NPC_NONE) {
        float x = (float)r->npc_x, y = floor_y, br = wave(G.frame);
        int smith = r->npc == NPC_SMITH, f = G.p.x < x ? -1 : 1;
        if (smith) {                                     /* the smith and an anvil */
            tri(x - 14, y, x, y - 30 - br, x + 14, y, RGB(96,72,64));
            ellipse(x + f * 2, y - 32 - br, 8, 8, RGB(150,128,112));
            rect(x + f * 3 - 4, y - 34 - br, 9, 3, RGB(40,30,30));
            float lift = (G.frame % 90) < 20 ? -14.0f : 0;
            limb(x + f * 5, y - 20, x + f * 18, y - 18 + lift, 4, 3, RGB(150,128,112));
            rect(x + f * 18 - 4, y - 23 + lift, 8, 7, RGB(180,180,192));
            rect(x + f * 28 - 9, y - 12, 18, 5, RGB(90,92,104)); rect(x + f * 28 - 4, y - 7, 8, 7, RGB(70,72,84));
            if ((G.frame % 90) >= 20 && (G.frame % 90) < 26) ellipse(x + f * 22, y - 13, 5, 4, RGBA(255,200,90,200));
        } else {                                         /* the pedlar under a huge pack */
            ellipse(x - f * 10, y - 22 + br, 13, 17, RGB(112,92,62));
            rect(x - f * 22, y - 30 + br, 20, 3, RGB(190,160,100));
            tri(x - 11, y, x + f * 3, y - 24 + br, x + 11, y, RGB(70,100,92));
            ellipse(x + f * 6, y - 22 + br, 7, 7, RGB(200,184,160));
            tri(x + f * 6 - 10, y - 26 + br, x + f * 6, y - 36 + br, x + f * 6 + 10, y - 26 + br, RGB(70,100,92));
            rect(x + f * 8 - 1, y - 23 + br, 3, 2, RGB(30,20,20));
            ellipse(x + f * 17, y - 16 + br, 3, 4, RGB(255,214,140));
        }
        if (near_x(x)) prompt(x, y - 62, smith ? "UP: THE COLD FORGE" : "UP: TRADE");
    }
    if (r->item_kind && !((G.save.items[r->item_id >> 5] >> (r->item_id & 31)) & 1)) {
        float x = (float)r->item_x, y = (float)r->item_y - 18 + wave(G.frame) * 3;
        uint32_t c = r->item_kind == IT_ABILITY ? RGB(255,224,150) : r->item_kind == IT_RELIC ? RGB(150,255,200)
                   : r->item_kind == IT_SHARD ? RGB(244,244,250) : r->item_kind == IT_VESSEL ? RGB(150,210,255)
                   : r->item_kind == IT_ORE ? RGB(180,180,255) : RGB(255,190,90);
        ellipse(x, y, 14 + wave(G.frame * 2) * 2, 14 + wave(G.frame * 2) * 2, (c & 0x00ffffffu) | 0x2c000000u);
        if (r->item_kind == IT_RELIC) { ring(x, y, 8, 3, c); rect(x - 2, y - 2, 4, 4, c); }
        else if (r->item_kind == IT_SHARD) { quad(x - 6, y - 3, x - 1, y - 9, x + 1, y + 8, x - 4, y + 1, c); }
        else if (r->item_kind == IT_VESSEL) { ellipse(x, y + 2, 6, 6, c); rect(x - 2, y - 9, 4, 6, c); }
        else if (r->item_kind == IT_WICK) { rect(x - 1, y - 4, 2, 12, RGB(190,150,100)); tri(x - 4, y - 4, x, y - 13, x + 4, y - 4, RGB(255,190,80)); }
        else { quad(x - 6, y, x, y - 9, x + 6, y, x, y + 8, c); quad(x - 2, y, x, y - 4, x + 2, y, x, y + 4, RGB(255,255,240)); }
        for (int i = 0; i < 3; i++) {
            int a = G.frame + i * 21;
            rect(x + wave(a + 16) * 16, y + wave(a) * 7, 2, 2, c);
        }
        rect(x - 10, (float)r->item_y - 3, 20, 3, RGB(120,116,130));
    }
    if (G.save.drop_amt && G.save.drop_room == G.room) {
        float x = (float)G.save.drop_x, y = (float)G.save.drop_y - 16 + wave(G.frame) * 4;
        ellipse(x, y, 8, 10, RGBA(255,150,50,120)); ellipse(x, y + 2, 4, 5, RGB(255,220,140));
    }
}

static void draw_hazards(void) {
    for (int i = 0; i < MAX_HAZ; i++) {
        const Hazard *z = &G.hz[i];
        if (z->type == HZ_NONE) continue;
        float x = z->x, y = z->y;
        if (z->type == HZ_ORB) { ellipse(x - z->vx * 3, y - z->vy * 3, 3, 3, RGBA(196,110,255,90)); }
        int live = z->t >= z->warn;
        /* bright colour and soft glow for this biome's attacks */
        static const uint32_t HOT[9] = { RGB(255,150,60), RGB(255,120,30), RGB(255,110,150), RGB(90,220,200),
            RGB(200,236,90), RGB(160,220,255), RGB(150,230,130), RGB(206,150,255), RGB(255,196,70) };
        uint32_t hot = HOT[z->style], soft = (hot & 0x00ffffffu) | 0x78000000u, pale = RGB(255,250,228);
        switch (z->type) {
        case HZ_BOLT: ellipse(x - z->vx * 2, y - z->vy * 2, z->w * 0.35f, z->w * 0.35f, soft);
            ellipse(x, y, z->w * 0.6f, z->w * 0.6f, hot); ellipse(x, y, z->w * 0.28f, z->w * 0.28f, pale); break;
        case HZ_LOB: ellipse(x, y, z->w * 0.75f, z->w * 0.75f, soft); ellipse(x, y, z->w * 0.5f, z->w * 0.5f, hot);
            ellipse(x - 2, y - 2, 2, 2, pale); break;
        case HZ_DRIFT: ellipse(x, y, z->w * 0.65f + wave(z->t * 3) , z->w * 0.65f - wave(z->t * 3), soft);
            ring(x, y, z->w * 0.5f, 2, hot); rect(x - 3, y - 4, 3, 3, pale); break;
        case HZ_BEAM:
            if (!live) { rect(0, y - 1, ARENA_W, 2, soft);
                         for (int k = 0; k < 10; k++) rect(k * 68.0f + (z->t % 20), y - z->h / 2, 14, 2, soft);
                         rect(0, y + z->h / 2 - 2, ARENA_W * (float)z->t / (z->warn + 1), 2, hot); }
            else { rect(0, y - z->h / 2, ARENA_W, z->h, soft); rect(0, y - z->h / 4, ARENA_W, z->h / 2, hot); rect(0, y - 1, ARENA_W, 2, pale); }
            break;
        case HZ_BOOMER: {
            int a = z->t * 9;
            for (int k = 0; k < 3; k++) { int b = a + k * 21;
                tri(x, y, x + wave(b + 16) * 16, y + wave(b) * 11, x + wave(b + 24) * 9, y + wave(b + 8) * 7, k ? hot : pale); }
            ellipse(x, y, 4, 4, soft);
        } break;
        case HZ_ERUPT: {
            float base = y + z->h / 2;
            if (!live) { ellipse(x, base, z->w * 0.7f * (z->t + 6) / (z->warn + 6), 3, soft);
                         if (z->t & 4) { rect(x - 1, base - 9, 2, 6, hot); rect(x - 1, base - 1, 2, 2, hot); } }
            else { tri(x - z->w / 2, base, x - 3, base - z->h, x + 2, base, hot);
                   tri(x - 3, base, x + 4, base - z->h * 0.78f, x + z->w / 2, base, hot);
                   tri(x - 3, base, x, base - z->h * 0.5f, x + 3, base, pale); }
        } break;
        case HZ_SHOCK:
            tri(x-9, FLOOR_Y, x+(z->vx>0?5:-5), FLOOR_Y - z->h, x+9, FLOOR_Y, RGB(255,150,50));
            tri(x-4, FLOOR_Y, x, FLOOR_Y - z->h*0.5f, x+4, FLOOR_Y, RGB(255,232,160)); break;
        case HZ_ORB: ellipse(x, y, 7, 7, RGBA(196,110,255,150)); ellipse(x, y, 4, 4, RGB(255,232,255)); break;
        case HZ_NEEDLE:
            quad(x-17,y, x,y-3, x+17,y, x,y+3, RGB(235,240,250));
            rect(G.b.x < x ? G.b.x : x, y, fabsf(x - G.b.x), 1, RGBA(255,90,120,120)); break;
        case HZ_ROCK:
            if (!live) { if (z->t & 4) tri(x-6,8, x+6,8, x,22, RGB(255,196,60)); }
            else quad(x-8,y, x-2,y-9, x+9,y-2, x+2,y+8, RGB(150,128,112));
            break;
        case HZ_PILLAR:
            if (!live) { rect(x-1, 0, 2, FLOOR_Y, RGBA(255,200,255,90));
                         rect(x - z->w/2, FLOOR_Y-3, z->w * z->t / (z->warn+1), 3, RGB(255,200,255)); }
            else { rect(x - z->w/2, 0, z->w, FLOOR_Y, RGBA(190,120,255,150)); rect(x - z->w/5, 0, z->w*0.4f, FLOOR_Y, RGB(250,232,255)); }
            break;
        case HZ_BURST:
            if (G.b.kind == BOSS_NEEDLE && z->w == z->h) {
                if (!live) ring(x, y, z->w/2, 1.5f, RGBA(255,90,120, 60 + z->t * 4));
                else for (int k = 0; k < 12; k++) { int j = (k*5 + G.frame/2) % 12;
                    quad(x+CS[k]*z->w/2, y+SN[k]*z->w/2, x+CS[j]*z->w/2, y+SN[j]*z->w/2,
                         x+CS[j]*z->w/2+1, y+SN[j]*z->w/2+2, x+CS[k]*z->w/2+1, y+SN[k]*z->w/2+2, RGB(255,170,185)); }
            } else if (!live) ring(x, y, z->w / 3, 1.5f, soft);
            else ellipse(x, y, z->w/2, z->h/2, soft);
            break;
        case HZ_SPIRIT:
            ellipse(x, y, 14, 8, RGBA(255,196,110,220)); ellipse(x + (z->vx>0?5:-5), y, 6, 5, RGB(255,244,220));
            tri(x, y-7, x - z->vx*5, y, x, y+7, RGBA(255,150,70,130)); break;
        case HZ_DIVEWAVE: tri(x-18, y+12, x, y-14, x+18, y+12, RGBA(255,214,150, 200 - z->t*10)); break;
        }
    }
}

/* ------------------------------- map ----------------------------------- */
static int doors_meet(int a) {              /* next to a room you have been in */
    const Room *r = &ROOMS[a];
    for (int j = 0; j < ROOM_COUNT; j++) {
        const Room *q = &ROOMS[j];
        if (q->biome != r->biome || !room_visited(j)) continue;
        if (q->gy < r->gy + r->gh && r->gy < q->gy + q->gh && (q->gx + q->gw == r->gx || r->gx + r->gw == q->gx))
            return 1;
    }
    return 0;
}

/* draws one biome's explored rooms; (mx,my) is the screen position of cell 0,0 */
static void map_rooms(int biome, float mx, float my, float cw, float ch, int full) {
    float vx0 = 0, vx1 = SCREEN_W, vy0 = 0, vy1 = SCREEN_H;
    if (!full) { vx0 = 398; vx1 = 472; vy0 = 8; vy1 = 48; }
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != biome) continue;
        int seen = room_visited(i);
        if (!seen && !doors_meet(i)) continue;
        float x = mx + r->gx * cw, y = my + r->gy * ch, w = r->gw * cw, h = r->gh * ch;
        float cx0 = clampf(x + 1, vx0, vx1), cx1 = clampf(x + w - 1, vx0, vx1);
        float cy0 = clampf(y + 1, vy0, vy1), cy1 = clampf(y + h - 1, vy0, vy1);
        if (cx1 <= cx0 || cy1 <= cy0) continue;
        uint32_t fill = !seen ? RGBA(90,96,120,50) : i == G.room ? RGB(86,104,150) : (THEME[biome].back);
        rect(cx0, cy0, cx1 - cx0, cy1 - cy0, fill);
        if (!seen) { if (full) text((int)(x + w/2) - 2, (int)(y + h/2) - 3, 1, RGB(130,136,160), "-"); continue; }
        if (!full) continue;
        uint32_t edge = THEME[biome].edge;
        rect(x+1, y+1, w-2, 1, edge); rect(x+1, y+h-2, w-2, 1, edge);
        rect(x+1, y+1, 1, h-2, edge); rect(x+w-2, y+1, 1, h-2, edge);
        for (int row = 0; row < r->gh; row++) {         /* doorways */
            if (r->door_l & (1 << row)) rect(x - 1, y + row * ch + ch * 0.55f, 3, 7, RGB(255,255,255));
            if (r->door_r & (1 << row)) rect(x + w - 2, y + row * ch + ch * 0.55f, 3, 7, RGB(255,255,255));
        }
        float ix = x + w / 2, iy = y + h - 10;
        if (r->bench_x) { rect(ix - 17, iy, 9, 2, RGB(255,255,255)); rect(ix - 16, iy + 2, 1, 3, RGB(255,255,255)); rect(ix - 10, iy + 2, 1, 3, RGB(255,255,255)); }
        if (r->gate_to >= 0) { rect(ix - 4, y + h - 20, 8, 8, RGB(120,220,255)); rect(ix - 2, y + h - 18, 4, 6, RGB(20,30,50)); }
        if (r->npc != NPC_NONE) text((int)ix + 8, (int)y + 5, 1, RGB(120,255,170), r->npc == NPC_SMITH ? "S" : "P");
        if (r->boss != BOSS_NONE) {
            int dead = (G.save.bosses >> r->boss) & 1;
            quad(ix - 6, y + 12, ix, y + 6, ix + 6, y + 12, ix, y + 18, dead ? RGB(110,116,136) : RGB(236,80,70));
        }
        if (r->item_kind && !((G.save.items[r->item_id >> 5] >> (r->item_id & 31)) & 1))
            quad(ix + 9, iy + 1, ix + 13, iy - 4, ix + 17, iy + 1, ix + 13, iy + 6, RGB(255,214,120));
    }
    /* you are here */
    if ((G.frame & 24) != 0 && ROOMS[G.room].biome == biome) {
        const Room *r = &ROOMS[G.room];
        float px = mx + (r->gx + G.p.x / CELL_W) * cw, py = my + (r->gy + (G.p.y - 10) / CELL_H) * ch;
        if (px >= vx0 && px <= vx1 - 2) rect(px - 2, py - 2, 4, 4, RGB(255,196,100));
    }
}

static void draw_map_screen(void) {
    ox = oy = 0;
    rect(0, 0, SCREEN_W, SCREEN_H, RGB(11,13,21));
    int b = G.map_biome, x0 = 99, x1 = -99, y0 = 99, y1 = -99, seen = 0, total = 0;
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != b) continue;
        total++; seen += room_visited(i);
        if (r->gx < x0) x0 = r->gx;
        if (r->gy < y0) y0 = r->gy;
        if (r->gx + r->gw > x1) x1 = r->gx + r->gw;
        if (r->gy + r->gh > y1) y1 = r->gy + r->gh;
    }
    ctext(8, 2, THEME[b].edge, BIOME_NAME[b]);
    ctext(28, 1, RGB(255,214,150), ROOMS[G.room].biome == b ? ROOMS[G.room].name : "ELSEWHERE");
    text(16, 28, 1, RGB(150,156,180), "< L");
    text(446, 28, 1, RGB(150,156,180), "R >");
    float cw = clampf(440.0f / (x1 - x0), 30, 52), ch = 40;
    map_rooms(b, 240 - (x0 + x1) * cw / 2, 108 - (y0 + y1) * ch / 2, cw, ch, 1);
    /* where this area's doors lead (only ones you have found) */
    int line = 0;
    for (int i = 0; i < ROOM_COUNT && line < 3; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != b || r->gate_to < 0 || !room_visited(i)) continue;
        char s[64], *o = s; const char *a = r->name, *c;
        while (*a) *o++ = *a++;
        c = " > "; while (*c) *o++ = *c++;
        c = room_visited(r->gate_to) ? BIOME_NAME[ROOMS[r->gate_to].biome] : "UNKNOWN"; while (*c) *o++ = *c++;
        *o = 0; ctext(178 + line++ * 11, 1, RGB(130,210,245), s);
    }
    char s[48], *o = put_int(s, seen, 1); const char *a = " OF "; while (*a) *o++ = *a++;
    o = put_int(o, total, 1); a = " ROOMS HERE"; while (*a) *o++ = *a++; *o = 0;
    ctext(214, 1, RGB(170,176,196), s);
    rect(34, 232, 8, 8, RGB(236,80,70));    text(46, 233, 1, RGB(170,176,196), "BOSS");
    rect(88, 232, 8, 8, RGB(255,214,120));  text(100, 233, 1, RGB(170,176,196), "ITEM");
    rect(142, 236, 9, 2, RGB(255,255,255)); text(156, 233, 1, RGB(170,176,196), "BENCH");
    rect(204, 232, 8, 8, RGB(120,220,255)); text(216, 233, 1, RGB(170,176,196), "DOOR");
    text(262, 233, 1, RGB(120,255,170), "P S"); text(284, 233, 1, RGB(170,176,196), "TRADERS");
    rect(346, 234, 4, 4, RGB(255,196,100)); text(354, 233, 1, RGB(170,176,196), "YOU");
    ctext(254, 1, RGB(130,136,160), "L/R: OTHER AREAS     SELECT: CLOSE");
}

static void draw_item_screen(void) {
    if (G.item_kind == IT_NONE) {                       /* a sigil from a late boss */
        ctext(70, 1, RGB(170,176,196), "BOSS DEFEATED");
        ctext(90, 3, RGB(200,230,255), "SIGIL CLAIMED");
        char s[48], *o = put_int(s, sigil_count(), 1); const char *a = " OF 3 SIGILS"; while (*a) *o++ = *a++; *o = 0;
        ctext(134, 2, RGB(236,236,244), s);
        ctext(164, 1, RGB(190,196,216), "THE SEALED DOOR IN THE PALE CHOIR NEEDS ALL THREE.");
        if (G.endt >= 45) ctext(212, 1, RGB(150,154,170), "CROSS: CONTINUE");
        return;
    }
    if (G.item_kind != IT_ABILITY) {
        draw_found_screen();
        if (G.endt >= 45) ctext(212, 1, RGB(150,154,170), "CROSS: CONTINUE");
        return;
    }
    char how[64] = "";
    const char *line1 = "", *line2 = ""; int act = -1;
    switch (G.item) {
    case AB_DASH:  line1 = "DASH ON THE GROUND OR ONCE IN THE AIR."; act = AC_DASH; break;
    case AB_WALL:  line1 = "HOLD TOWARD A WALL TO SLIDE, THEN JUMP."; line2 = "RAISED EDGES CAN BE CLIMBED."; break;
    case AB_SPELL: line1 = "CAST A SPIRIT. WITH UP: SCREAM. WITH DOWN: DIVE."; line2 = "COSTS 33 SOUL."; act = AC_CAST; break;
    case AB_DJUMP: line1 = "PRESS JUMP AGAIN IN THE AIR."; act = AC_JUMP; break;
    case AB_SHADE: line1 = "WHEN THE PURPLE BAR IS FULL, YOUR DASH"; line2 = "PASSES THROUGH ENEMIES AND ATTACKS."; break;
    case AB_SUPER: line1 = "HOLD ON THE GROUND OR A WALL, THEN RELEASE."; line2 = "JUMP TO STOP."; act = AC_SUPER; break;
    }
    ctext(70, 1, RGB(170,176,196), "NEW ABILITY");
    ctext(88, 3, RGB(255,214,140), ability_name(G.item));
    ctext(130, 1, RGB(236,236,244), line1);
    ctext(145, 1, RGB(236,236,244), line2);
    if (act >= 0) {
        char *o = how; const char *a = "BUTTON: ", *b = button_name(G.save.bind[act]);
        while (*a) *o++ = *a++;
        while (*b) *o++ = *b++;
        *o = 0; ctext(170, 2, RGB(255,198,112), how);
    }
    if (G.endt >= 45) ctext(212, 1, RGB(150,154,170), "CROSS: CONTINUE");
}

static void draw_hud(void) {
    ox = 0; oy = 0;
    const Player *p = &G.p;
    ellipse(24, 24, 15, 15, RGB(40,44,58));
    {   /* soul lamp fills from the bottom */
        int top = 37 - p->soul * 26 / p->maxsoul;
        for (int yy = top; yy < 37; yy += 2) {
            float d = yy + 1 - 24.0f, w = sqrtf(13*13 - d*d > 0 ? 13*13 - d*d : 0);
            rect(24 - w, yy, w * 2, 2, p->soul >= stat_soulcost() ? RGB(255,226,170) : RGB(150,130,110));
        }
    }
    ring(24, 24, 16, 2, RGB(220,224,236));
    for (int i = 0; i < p->maxhp; i++) {
        float x = 50 + i * 13;
        uint32_t c = i < p->hp ? RGB(244,244,250) : RGB(66,70,84);
        quad(x, 18, x+5, 11, x+10, 18, x+5, 27, c);
    }
    if (p->abil & AB_SHADE) {
        if (p->shadecd == 0) rect(50, 32, 20, 3, RGB(170,120,255));
        else rect(50, 32, 20 * (SHADE_CD - p->shadecd) / SHADE_CD, 3, RGB(80,66,110));
    }
    if (G.adventure) {                                  /* minimap, centred on this room */
        const Room *r = &ROOMS[G.room];
        rect(398, 8, 74, 40, RGBA(0,0,0,140));
        map_rooms(r->biome, 435 - (r->gx + p->x / CELL_W) * 24, 28 - (r->gy + (p->y - 10) / CELL_H) * 16, 24, 16, 0);
        char cs[16]; *put_int(cs, G.save.cinders, 1) = 0;
        ellipse(52, 45, 3, 4, RGB(255,170,60)); text(60, 42, 1, RGB(255,214,150), cs);
        if (p->maxsoul > SOUL_MAX) ring(24, 24, 20, 1, RGB(150,210,255));
        if (G.biome_t && G.screen == SC_PLAY && G.mode == BOSS_NONE) {          /* arriving in a new area */
            int a = G.biome_t > 40 ? 255 : G.biome_t * 6;
            rect(0, 60, SCREEN_W, 42, RGBA(0,0,0, a / 2));
            ctext(68, 3, (THEME[r->biome].edge & 0x00ffffffu) | ((uint32_t)a << 24), BIOME_NAME[r->biome]);
            ctext(92, 1, RGBA(230,230,236,a), r->name);
        } else if (G.name_t && G.mode == BOSS_NONE && G.screen == SC_PLAY)
            ctext(58, 1, RGBA(240,236,228, G.name_t > 40 ? 255 : G.name_t * 6), r->name);
        if (G.msg_t && G.screen == SC_PLAY) ctext(120, 1, RGB(255,210,170), G.msg);
    }

    if (G.mode < BOSS_DUMMY && G.b.state != BS_DEAD && (!G.adventure || G.fighting)) {
        if (G.b.state == BS_INTRO) ctext(70, 2, RGB(240,236,228), BOSS_NAME[G.mode]);
        rect(90, 254, 300, 6, RGBA(0,0,0,180));
        rect(90, 254, 300 * G.b.hp / G.b.hpmax, 6, RGB(214,76,62));
        rect(239, 253, 2, 8, RGB(240,236,228));
        ctext(243, 1, RGB(200,196,190), BOSS_NAME[G.mode]);
    }
    if (G.mode == BOSS_DUMMY) {
        ctext(42, 1, RGB(200,204,216), "TRAINING  SELECT: RESET  START: MENU");
        ctext(244, 1, RGB(160,166,182), "UP/DOWN + ATTACK   HOLD ATTACK: CHARGE   POGO THE SPIKES");
        ctext(256, 1, RGB(160,166,182), "CAST + UP/DOWN   HOLD FOCUS: HEAL   HOLD SUPER, RELEASE");
    }
}

static void menu_list(int y, const char **items, int n) {
    for (int i = 0; i < n; i++) {
        int sel = i == G.menu;
        ctext(y + i * 18 - (n > 6 ? i : 0), 2, sel ? RGB(255,198,112) : RGB(150,154,170), items[i]);
        if (sel) text((SCREEN_W - textw(items[i], 2)) / 2 - 20, y + i * 18 - (n > 6 ? i : 0), 2, RGB(255,198,112), ">");
    }
}

static const char *ACTION_NAME[AC_COUNT] = { "JUMP", "ATTACK", "DASH", "FOCUS / CAST", "QUICK CAST", "SUPER DASH" };

void game_draw(void) {
    if (G.screen == SC_TITLE) {
        background();
        ctext(24, 5, RGB(244,238,226), "ASHEN VOW");
        const char *m[] = { G.save.started ? "CONTINUE" : "ADVENTURE", "NEW GAME", "BOSS HALL", "TRAINING ROOM", "CONTROLS", "QUIT" };
        menu_list(96, m, 6);
        if (G.new_arm) ctext(224, 1, RGB(236,110,90), "THIS ERASES YOUR JOURNEY. PRESS CROSS AGAIN.");
        ctext(252, 1, RGB(120,124,140), "CROSS: SELECT");
        return;
    }
    if (G.screen == SC_CONTROLS) {
        ox = oy = 0; rect(0, 0, SCREEN_W, SCREEN_H, RGB(16,18,28));
        ctext(14, 3, RGB(244,238,226), "CONTROLS");
        for (int i = 0; i < AC_COUNT; i++) {
            uint32_t c = i == G.menu ? RGB(255,198,112) : RGB(170,174,190);
            text(90, 54 + i * 20, 2, c, ACTION_NAME[i]);
            text(290, 54 + i * 20, 2, c, button_name(G.save.bind[i]));
        }
        ctext(180, 2, G.menu == AC_COUNT ? RGB(255,198,112) : RGB(170,174,190), "DONE");
        ctext(212, 1, RGB(200,204,216), "PICK AN ACTION, THEN PRESS THE BUTTON YOU WANT");
        ctext(226, 1, RGB(140,144,160), "SELECT: DEFAULTS    START: BACK");
        ctext(244, 1, RGB(140,144,160), "MOVE WITH D-PAD OR ANALOG NUB");
        return;
    }

    if (G.screen == SC_HALL) {
        background();
        ctext(14, 3, RGB(244,238,226), "BOSS HALL");
        for (int i = 0; i <= BOSS_COUNT; i++) {
            const char *n = i < BOSS_COUNT ? BOSS_NAME[i] : "BACK";
            uint32_t c = i == G.menu ? RGB(255,198,112) : RGB(160,164,180);
            text(110, 50 + i * 18, 2, c, n);
            if (i == G.menu) text(92, 50 + i * 18, 2, c, ">");
        }
        if (G.menu < BOSS_COUNT && G.save.best[G.menu]) {
            char t[24] = "BEST "; time_str(t + 5, G.save.best[G.menu]); ctext(238, 1, RGB(190,194,208), t);
        }
        ctext(256, 1, RGB(120,124,140), "CROSS: FIGHT    CIRCLE: BACK");
        return;
    }
    if (G.screen == SC_RELICS) { draw_relics_screen(); return; }
    if (G.screen == SC_SHOP || G.screen == SC_SMITH) { draw_shop_screen(); return; }
    if (G.screen == SC_MAP) { draw_map_screen(); return; }

    background();
    ox = -(int)G.cam; oy = -(int)G.camy;
    if (G.shake) { ox += (G.frame & 1) ? 2 : -2; oy += (G.frame & 2) ? 1 : -1; }
    draw_level();
    draw_props();
    draw_foes();
    draw_boss();
    draw_player();
    draw_hazards();
    for (int i = 0; i < MAX_PART; i++)
        if (G.part[i].life) rect(G.part[i].x - 1, G.part[i].y - 1, 3, 3, G.part[i].col);
    ox = oy = 0;
    if (G.fade) rect(0, 0, SCREEN_W, SCREEN_H, RGBA(0,0,0, G.fade > 16 ? 255 : G.fade * 15));
    draw_hud();

    if (G.screen == SC_ITEM) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,225));
        draw_item_screen();
    } else if (G.screen == SC_ENDING) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,225));
        ctext(64, 3, RGB(255,210,130), "THE VOW IS KEPT");
        char t[40] = "JOURNEY TIME "; time_str(t + 13, G.save.play_f); ctext(112, 2, RGB(220,224,236), t);
        ctext(146, 1, RGB(180,184,200), "THE LAMP BURNS ON.");
        if (G.endt >= 90) ctext(200, 1, RGB(150,154,170), "CROSS: MAIN MENU");
    } else if (G.screen == SC_PAUSE) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,200));
        ctext(62, 3, RGB(244,238,226), "PAUSED");
        const char *m[] = { "RESUME", G.adventure ? "MAP" : "RESTART", "CONTROLS", "MAIN MENU" };
        menu_list(116, m, 4);
    } else if (G.screen == SC_WIN || G.screen == SC_LOSE) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,205));
        ctext(56, 3, G.screen == SC_WIN ? RGB(255,210,130) : RGB(224,96,88), G.screen == SC_WIN ? "VOW KEPT" : "EMBER OUT");
        if (G.screen == SC_WIN) {
            char s[40] = "TIME "; time_str(s + 5, G.fight_f); ctext(98, 2, RGB(220,224,236), s);
            char h[32] = "HITS TAKEN "; *put_int(h + 11, G.hits_taken, 1) = 0; ctext(120, 1, RGB(180,184,200), h);
            if (G.newbest) ctext(134, 1, RGB(255,198,112), "NEW BEST");
        } else {
            char s[40] = "BOSS HEALTH LEFT "; char *o = put_int(s + 17, G.b.hp * 100 / G.b.hpmax, 1);
            *o++ = ' '; *o++ = '/'; *o++ = ' '; o = put_int(o, 100, 1); *o = 0;
            ctext(104, 1, RGB(200,204,216), s);
        }
        const char *m[] = { "FIGHT AGAIN", "MAIN MENU" };
        menu_list(166, m, 2);
    }
}
