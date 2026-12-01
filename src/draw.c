#include <math.h>
#include "paint.h"
#include "level.h"
#include "world.h"
#include "relics.h"
#include "scenery.h"

int ox, oy;                                      /* world-to-screen offset */

void tri3(float x0, float y0, uint32_t c0, float x1, float y1, uint32_t c1, float x2, float y2, uint32_t c2) {
    gfx_tri3((int)x0 + ox, (int)y0 + oy, c0, (int)x1 + ox, (int)y1 + oy, c1, (int)x2 + ox, (int)y2 + oy, c2);
}
void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
    tri3(x0, y0, c, x1, y1, c, x2, y2, c);
}
/* colour k/256 of the way from a to b, alpha included */
static uint32_t blend_c(uint32_t a, uint32_t b, int k) {
    uint32_t rb = (((a & 0x00ff00ffu) * (uint32_t)(256 - k) + (b & 0x00ff00ffu) * (uint32_t)k) >> 8) & 0x00ff00ffu;
    uint32_t ag = (((a >> 8) & 0x00ff00ffu) * (uint32_t)(256 - k) + ((b >> 8) & 0x00ff00ffu) * (uint32_t)k) & 0xff00ff00u;
    return rb | ag;
}
/* Every upright rectangle goes through here. It is trimmed to the screen and
   cut into tiles of at most TILE pixels, so the graphics chip never gets a big
   or far off-screen triangle from a panel, a wall or the sky. */
#define TILE 64
static void panel(float x, float y, float w, float h, uint32_t a, uint32_t b, int across) {
    if (w <= 0 || h <= 0) return;
    float x0 = x, x1 = x + w, y0 = y, y1 = y + h;
    if (x0 < -ox) x0 = (float)-ox;
    if (y0 < -oy) y0 = (float)-oy;
    if (x1 > SCREEN_W - ox) x1 = (float)(SCREEN_W - ox);
    if (y1 > SCREEN_H - oy) y1 = (float)(SCREEN_H - oy);
    for (float ty = y0; ty < y1; ty += TILE) {
        float by = ty + TILE < y1 ? ty + TILE : y1;
        for (float lx = x0; lx < x1; lx += TILE) {
            float rx = lx + TILE < x1 ? lx + TILE : x1;
            uint32_t tl = a, tr = a, bl = a, br = a;
            if (a != b) {                       /* shade by place in the whole rectangle */
                if (across) { tl = bl = blend_c(a, b, (int)((lx - x) * 256 / w)); tr = br = blend_c(a, b, (int)((rx - x) * 256 / w)); }
                else { tl = tr = blend_c(a, b, (int)((ty - y) * 256 / h)); bl = br = blend_c(a, b, (int)((by - y) * 256 / h)); }
            }
            tri3(lx, ty, tl, rx, ty, tr, rx, by, br); tri3(lx, ty, tl, rx, by, br, lx, by, bl);
        }
    }
}
void vgrad(float x, float y, float w, float h, uint32_t a, uint32_t b) { panel(x, y, w, h, a, b, 0); }
void hgrad(float x, float y, float w, float h, uint32_t a, uint32_t b) { panel(x, y, w, h, a, b, 1); }
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,uint32_t c) {
    tri(x0,y0,x1,y1,x2,y2,c); tri(x0,y0,x2,y2,x3,y3,c);
}
void rect(float x, float y, float w, float h, uint32_t c) {
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    vgrad(x, y, w, h, c, c);
}

/* 12-step unit circle from a table: no trig calls for round shapes */
const float CS[13] = { 1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0,.5f,.866f,1 };
const float SN[13] = { 0,.5f,.866f,1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0 };
float wave(int t) {
    static const float q[17] = { 0,.098f,.195f,.290f,.383f,.471f,.556f,.634f,.707f,.773f,.831f,.882f,.924f,.957f,.981f,.995f,1 };
    t &= 63;
    int h = t & 31;
    float v = h <= 16 ? q[h] : q[32 - h];
    return t < 32 ? v : -v;
}
/* big circles get 32 sides so they stay round */
#define SIDES(r) ((r) > 26 ? 32 : 12)
#define PX(i, n) ((n) == 12 ? CS[i] : wave((i) * 2 + 16))
#define PY(i, n) ((n) == 12 ? SN[i] : wave((i) * 2))
void ellipse(float x, float y, float rx, float ry, uint32_t c) {
    int n = SIDES(rx);
    for (int i = 0; i < n; i++) tri(x, y, x+PX(i,n)*rx, y+PY(i,n)*ry, x+PX(i+1,n)*rx, y+PY(i+1,n)*ry, c);
}
void ring(float x, float y, float r, float th, uint32_t c) {
    float q = r - th;
    if (r <= 0 || q < 0) return;
    int n = SIDES(r);
    for (int i = 0; i < n; i++)
        quad(x+PX(i,n)*r, y+PY(i,n)*r, x+PX(i+1,n)*r, y+PY(i+1,n)*r, x+PX(i+1,n)*q, y+PY(i+1,n)*q, x+PX(i,n)*q, y+PY(i,n)*q, c);
}
void glow(float x, float y, float rx, float ry, uint32_t c) {
    uint32_t e = c & 0x00ffffffu;
    int n = rx > 60 ? 32 : 12;
    for (int i = 0; i < n; i++) tri3(x, y, c, x+PX(i,n)*rx, y+PY(i,n)*ry, e, x+PX(i+1,n)*rx, y+PY(i+1,n)*ry, e);
}
/* a tapered stroke from one point to another */
void limb(float x0, float y0, float x1, float y1, float w0, float w1, uint32_t c) {
    float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx*dx + dy*dy);
    if (d < 0.5f) return;
    float nx = -dy / d * 0.5f, ny = dx / d * 0.5f;
    quad(x0+nx*w0, y0+ny*w0, x1+nx*w1, y1+ny*w1, x1-nx*w1, y1-ny*w1, x0-nx*w0, y0-ny*w0, c);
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
    "RIMEHEART", "THE GRAVEWRIGHT", "THE PALE CANTOR", "THE FIRST EMBER",
    "THE INDEX", "THE GALE ROC", "THE ORRERY", "THE SALT KING", "THE GLASS TWINS", "THE UNDERVOW",
    "THE MARGIN SCRIBE", "THE ROOK TYRANT", "TRAINING ROOM" };

static void prompt(float x, float y, const char *s) {
    int n = 0; while (s[n]) n++;
    rect(x - n * 3 - 3, y - 3, n * 6 + 5, 13, RGBA(0,0,0,170));
    text((int)x - n * 3, (int)y, 1, RGB(240,236,228), s);
}
static int near_x(float x) { return G.screen == SC_PLAY && G.p.state != PS_SIT && fabsf(G.p.x - x) < 20 && G.p.y > G.room_h - 48; }

static void draw_props(void) {
    if (!G.adventure) return;
    const Room *r = &ROOMS[G.room];
    float floor_y = (float)(G.room_h - 40);
    if (r->gate_to >= 0) {                               /* a doorway to another area */
        float x = (float)r->gate_x, y = floor_y;
        int to = ROOMS[r->gate_to].biome, open = gate_usable(r);
        const Theme *t = &THEME[to];
        rect(x - 22, y - 46, 44, 46, RGB(60,60,72)); ellipse(x, y - 46, 22, 18, RGB(60,60,72));
        if (open) glow(x, y - 24, 52, 46, fade_to(t->edge, 80));
        rect(x - 16, y - 42, 32, 42, open ? t->back : RGB(20,20,26)); ellipse(x, y - 42, 16, 13, open ? t->back : RGB(20,20,26));
        if (open) for (int i = 0; i < 5; i++) {
            int a = (G.frame / 2 + i * 13) % 40;
            rect(x - 12 + i * 6, y - 6 - a, 2, 3, (t->mote & 0x00ffffffu) | ((uint32_t)(220 - a * 5) << 24));
        } else { rect(x - 16, y - 30, 32, 3, t->side); rect(x - 16, y - 16, 32, 3, t->side); ring(x, y - 40, 6, 2, t->edge); }
        if (near_x(x)) { prompt(x, y - 84, BIOME_NAME[to]); prompt(x, y - 72, open ? "UP: ENTER" : "UP: SEALED"); }
    }
    if (r->bench_x) {
        float x = (float)r->bench_x, y = floor_y;
        int rest = G.p.state == PS_SIT;
        float lit = rest ? clampf(G.p.t / 20.0f, 0, 1) : 0;
        if (rest) {                                      /* the lamp flares and lights you up */
            glow(x + 2, y - 18, 40 + 52 * lit, 34 + 32 * lit, RGBA(255,196,110, (int)(40 + 90 * lit)));
            tri3(x + 27, y - 44, RGBA(255,224,160,(int)(110 * lit)), x - 30, y, RGBA(255,200,120,0), x + 24, y, RGBA(255,200,120,0));
        }
        /* a high-backed iron and timber bench */
        for (int side = -1; side <= 1; side += 2) {
            limb(x + side * 19, y, x + side * 18, y - 27, 3, 3, RGB(120,124,140));
            ellipse(x + side * 18, y - 29, 3, 3, RGB(170,174,190));
            limb(x + side * 15, y - 8, x + side * 19, y, 3, 3, RGB(100,104,120));
        }
        rect(x - 18, y - 26, 36, 4, RGB(150,106,70)); rect(x - 18, y - 26, 36, 1, RGB(214,166,112));
        rect(x - 18, y - 19, 36, 3, RGB(128,90,60));
        rect(x - 21, y - 10, 42, 4, RGB(176,128,84)); rect(x - 21, y - 10, 42, 1, RGB(244,200,140));
        rect(x + 27, y - 44, 3, 44, RGB(110,114,130)); limb(x + 28, y - 44, x + 28, y - 50, 2, 2, RGB(110,114,130));
        float fl = 11 + wave(G.frame * 3) * (rest ? 2 : 1);
        glow(x + 28.5f, y - 44, fl + 8 * lit + 6, fl + 8 * lit + 6, RGBA(255,200,110, (int)(80 + 90 * lit)));
        ellipse(x + 28.5f, y - 44, 4 + lit, 6 + lit, RGB(255,220,150)); ellipse(x + 28.5f, y - 43, 2, 3, RGB(255,250,224));
        rect(x + 24, y - 52, 10, 2, RGB(110,114,130));
        if (near_x(x)) prompt(x, y - 68, "UP: REST");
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
            rect(x - f * 10 - 10, y - 30 + br, 20, 3, RGB(190,160,100));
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
        glow(x, y, 26 + wave(G.frame * 2) * 3, 26 + wave(G.frame * 2) * 3, fade_to(c, 120));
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
        glow(x, y, 20, 22, RGBA(255,150,50,180)); ellipse(x, y + 2, 4, 5, RGB(255,220,140));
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
        static const uint32_t HOT[ST_COUNT] = {
            RGB(255,150,60), RGB(255,120,30), RGB(255,110,150), RGB(90,220,200),
            RGB(200,236,90), RGB(160,220,255), RGB(150,230,130), RGB(206,150,255), RGB(255,196,70),
            RGB(110,150,255), RGB(170,244,226), RGB(255,206,90), RGB(255,168,148), RGB(176,244,255), RGB(178,96,255) };
        uint32_t hot = HOT[z->style], soft = (hot & 0x00ffffffu) | 0x78000000u, pale = RGB(255,250,228);
        if (z->type == HZ_BOLT || z->type == HZ_LOB) glow(x, y, z->w * 1.5f, z->w * 1.5f, fade_to(hot, 90));
        else if (z->type == HZ_ORB) glow(x, y, 16, 16, RGBA(196,110,255,100));
        else if (z->type == HZ_SPIRIT) glow(x, y, 28, 20, RGBA(255,180,100,110));
        else if (z->type == HZ_SHOCK) glow(x, FLOOR_Y - 4, 18, z->h, RGBA(255,150,50,100));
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
        case HZ_SEEK: {                              /* a hunting mote with a tail */
            tri(x - z->vx * 7, y - z->vy * 7, x + z->vy * 2, y - z->vx * 2, x - z->vy * 2, y + z->vx * 2, soft);
            ellipse(x, y, 6 + wave(z->t * 5), 6 + wave(z->t * 5), live ? hot : soft);
            ellipse(x, y, 2.5f, 2.5f, RGB(20,14,26));
        } break;
        case HZ_BLADE: {
            int a = (z->t * 7) & 63;
            for (int j = 0; j < 3; j++) {
                int q = (a + j * 21) & 63, q2 = (q + 8) & 63;
                tri(x, y, x + wave(q + 16) * 12, y + wave(q) * 12, x + wave(q2 + 16) * 6, y + wave(q2) * 6, j ? hot : pale);
            }
            ellipse(x, y, 3, 3, pale);
        } break;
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

typedef struct { float x0, y0, x1, y1; } Clip;
static void crect(const Clip *k, float x0, float y0, float x1, float y1, uint32_t c) {
    x0 = clampf(x0, k->x0, k->x1); x1 = clampf(x1, k->x0, k->x1);
    y0 = clampf(y0, k->y0, k->y1); y1 = clampf(y1, k->y0, k->y1);
    if (x1 > x0 && y1 > y0) rect(x0, y0, x1 - x0, y1 - y0, c);
}
/* fills each run of set bits; lo/hi pick the part of the tile row to cover:
   0 = whole row, -1 = its top pixel, +1 = its bottom pixel */
static void map_runs(const Clip *k, unsigned bits, float x, float tw, float y0, float y1, uint32_t c) {
    for (int a = 0; bits >> a; ) {
        if (!((bits >> a) & 1)) { a++; continue; }
        int e = a; while ((bits >> e) & 1) e++;
        crect(k, (float)(int)(x + a * tw), y0, (float)(int)(x + e * tw), y1, c);
        a = e;
    }
}
/* the room's true outline, from its 80x68 tile mask */
static void map_shape(const Clip *k, const Room *r, float x, float y, float cw, float ch, uint32_t fill, uint32_t edge) {
    float tw = cw / 8.0f, th = ch / 4.0f;
    int rows = r->gh * 4;
    for (int j = 0; j < rows; j++) {
        unsigned b = r->shape[j], up = j ? r->shape[j - 1] : 0, dn = j + 1 < rows ? r->shape[j + 1] : 0;
        float y0 = (float)(int)(y + j * th), y1 = (float)(int)(y + (j + 1) * th);
        if (fill) map_runs(k, b, x, tw, y0, y1, fill);
        map_runs(k, b & ~up, x, tw, y0, y0 + 1, edge);
        map_runs(k, b & ~dn, x, tw, y1 - 1, y1, edge);
        for (unsigned m = b & ~(b << 1), c = 0; m; m >>= 1, c++)
            if (m & 1) crect(k, (float)(int)(x + c * tw), y0, (float)(int)(x + c * tw) + 1, y1, edge);
        for (unsigned m = b & ~(b >> 1), c = 0; m; m >>= 1, c++)
            if (m & 1) crect(k, (float)(int)(x + (c + 1) * tw) - 1, y0, (float)(int)(x + (c + 1) * tw), y1, edge);
    }
}
static int inside(const Clip *k, float x, float y, float m) {
    return x > k->x0 + m && x < k->x1 - m && y > k->y0 + m && y < k->y1 - m;
}

/* draws one biome's explored rooms; (mx,my) is the screen position of cell 0,0 */
static void map_rooms(int biome, float mx, float my, float cw, float ch, const Clip *k, int full) {
    const Theme *t = &THEME[biome];
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != biome) continue;
        float x = mx + r->gx * cw, y = my + r->gy * ch;
        if (x > k->x1 || y > k->y1 || x + r->gw * cw < k->x0 || y + r->gh * ch < k->y0) continue;
        int seen = room_visited(i);
        if (!seen) {                                     /* glimpsed through a doorway */
            if (doors_meet(i)) map_shape(k, r, x, y, cw, ch, RGBA(90,96,128,34), RGBA(130,138,170,110));
            continue;
        }
        uint32_t fill = i == G.room ? mixc(t->far, t->edge, 100) : mixc(t->far, t->edge, 34);
        map_shape(k, r, x, y, cw, ch, fill, i == G.room ? RGB(255,255,255) : t->edge);
    }
    /* doorways and landmarks go on top, at their real places */
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != biome || !room_visited(i)) continue;
        float x = mx + r->gx * cw, y = my + r->gy * ch, w = r->gw * cw;
        float sx = cw / CELL_W, sy = ch / CELL_H;
        for (int row = 0; row < r->gh; row++) {
            float top = y + (row * CELL_H + 150) * sy, bot = y + (row * CELL_H + 234) * sy;
            if (r->door_l & (1 << row)) crect(k, (float)(int)x - 2, top, (float)(int)x + 2, bot, RGB(255,244,214));
            if (r->door_r & (1 << row)) crect(k, (float)(int)(x + w) - 2, top, (float)(int)(x + w) + 2, bot, RGB(255,244,214));
        }
        float floor_y = y + (r->gh * CELL_H - 52) * sy;
        int icon = full ? 2 : 1;
        if (r->bench_x) {
            float ix = x + r->bench_x * sx;
            if (inside(k, ix, floor_y, 5)) {
                rect(ix - 2.5f * icon, floor_y - icon, 5.0f * icon, (float)icon, RGB(255,255,255));
                rect(ix - 2.5f * icon, floor_y, (float)icon, (float)icon + 1, RGB(255,255,255));
                rect(ix + 1.5f * icon, floor_y, (float)icon, (float)icon + 1, RGB(255,255,255));
            }
        }
        if (r->gate_to >= 0) {
            float ix = x + r->gate_x * sx;
            if (inside(k, ix, floor_y, 6)) {
                uint32_t c = THEME[ROOMS[r->gate_to].biome].edge;
                rect(ix - 2.0f * icon, floor_y - 3.0f * icon, 4.0f * icon, 4.0f * icon + 1, c);
                rect(ix - icon, floor_y - 2.0f * icon, 2.0f * icon, 3.0f * icon + 1, RGB(10,14,26));
            }
        }
        if (r->npc != NPC_NONE) {
            float ix = x + r->npc_x * sx;
            if (inside(k, ix, floor_y, 5)) {
                if (full) text((int)ix - 2, (int)floor_y - 6, 1, RGB(120,255,170), r->npc == NPC_SMITH ? "S" : "P");
                else rect(ix - 1.5f, floor_y - 3, 3, 3, RGB(120,255,170));
            }
        }
        if (r->boss != BOSS_NONE) {
            float ix = x + w / 2, iy = y + r->gh * ch * 0.45f, q = 3.0f * icon;
            int dead = (G.save.bosses >> r->boss) & 1;
            if (inside(k, ix, iy, q)) {
                quad(ix - q, iy, ix, iy - q, ix + q, iy, ix, iy + q, dead ? RGB(130,136,156) : RGB(244,80,68));
                if (!dead) quad(ix - q/2.5f, iy, ix, iy - q/2.5f, ix + q/2.5f, iy, ix, iy + q/2.5f, RGB(255,220,200));
            }
        }
        if (r->item_kind && !((G.save.items[r->item_id >> 5] >> (r->item_id & 31)) & 1)) {
            float ix = x + r->item_x * sx, iy = y + (r->item_y - 24) * sy, q = 2.0f * icon;
            if (inside(k, ix, iy, q)) quad(ix - q, iy, ix, iy - q, ix + q, iy, ix, iy + q, RGB(255,214,110));
        }
    }
    /* you are here */
    if (ROOMS[G.room].biome == biome) {
        const Room *r = &ROOMS[G.room];
        float px = mx + (r->gx + G.p.x / CELL_W) * cw, py = my + (r->gy + (G.p.y - 10) / CELL_H) * ch;
        if (inside(k, px, py, 3) && (G.frame & 32)) glow(px, py, 9, 9, RGBA(255,200,100,180));
        if (inside(k, px, py, 3)) { rect(px - 2, py - 2, 5, 5, RGB(40,20,10)); rect(px - 1, py - 1, 3, 3, RGB(255,214,120)); }
    }
}

static void map_bounds(int b, int *x0, int *y0, int *x1, int *y1) {
    *x0 = *y0 = 99; *x1 = *y1 = -99;
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != b) continue;
        if (r->gx < *x0) *x0 = r->gx;
        if (r->gy < *y0) *y0 = r->gy;
        if (r->gx + r->gw > *x1) *x1 = r->gx + r->gw;
        if (r->gy + r->gh > *y1) *y1 = r->gy + r->gh;
    }
}

static void draw_map_screen(void) {
    ox = oy = 0;
    int b = G.map_biome, x0, y0, x1, y1, seen = 0, total = 0;
    vgrad(0, 0, SCREEN_W, SCREEN_H, mixc(THEME[b].sky, RGB(0,0,0), 90), mixc(THEME[b].back, RGB(0,0,0), 120));
    for (int x = 12; x < SCREEN_W; x += 24) rect((float)x, 40, 1, 184, RGBA(255,255,255,12));
    for (int y = 52; y < 224; y += 24) rect(0, (float)y, SCREEN_W, 1, RGBA(255,255,255,12));
    for (int i = 0; i < ROOM_COUNT; i++) if (ROOMS[i].biome == b) { total++; seen += room_visited(i); }
    map_bounds(b, &x0, &y0, &x1, &y1);

    Clip k = { 8, 40, SCREEN_W - 8, 224 };
    float cw, ch, cx, cy;                        /* cell size, and the cell point held at centre */
    if (G.map_wide) {                            /* the whole area at once */
        cw = clampf(440.0f / (x1 - x0), 24, 72); ch = cw * 0.46f;
        cx = (x0 + x1) / 2.0f; cy = (y0 + y1) / 2.0f;
    } else {                                     /* close up, scrollable */
        cw = 72; ch = 33;
        if (ROOMS[G.room].biome == b) {
            cx = ROOMS[G.room].gx + G.p.x / CELL_W; cy = ROOMS[G.room].gy + G.p.y / CELL_H;
        } else { cx = (x0 + x1) / 2.0f; cy = (y0 + y1) / 2.0f; }
        cx = clampf(cx + G.map_px / cw, (float)x0, (float)x1);
        cy = clampf(cy + G.map_py / ch, (float)y0, (float)y1);
    }
    float mx = (float)(int)(240 - cx * cw), my = (float)(int)(132 - cy * ch);
    map_rooms(b, mx, my, cw, ch, &k, !G.map_wide);
    /* say where each area door you have found leads */
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome != b || r->gate_to < 0 || !room_visited(i)) continue;
        float ix = mx + (r->gx + (float)r->gate_x / CELL_W) * cw, iy = my + (r->gy + r->gh) * ch + 2;
        const char *n = room_visited(r->gate_to) ? BIOME_NAME[ROOMS[r->gate_to].biome] : "UNKNOWN";
        int half = textw(n, 1) / 2;
        if (!inside(&k, ix, iy + 4, 6)) continue;
        float tx = clampf(ix, k.x0 + half + 2, k.x1 - half - 2);
        rect(tx - half - 2, iy - 1, (float)half * 2 + 4, 10, RGBA(0,0,0,190));
        text((int)tx - half, (int)iy, 1, THEME[ROOMS[r->gate_to].biome].edge, n);
    }
    vgrad(0, 0, SCREEN_W, 40, RGBA(0,0,0,200), RGBA(0,0,0,60));
    ctext(7, 2, THEME[b].edge, BIOME_NAME[b]);
    ctext(27, 1, RGB(255,224,170), ROOMS[G.room].biome == b ? ROOMS[G.room].name : "ELSEWHERE");
    text(14, 12, 1, RGB(170,176,200), "< L");
    text(448, 12, 1, RGB(170,176,200), "R >");
    char s[48], *o = put_int(s, seen, 1); *o++ = '/'; o = put_int(o, total, 1); const char *a = " ROOMS"; while (*a) *o++ = *a++; *o = 0;
    text(14, 27, 1, RGB(170,176,196), s);
    {   /* how many hidden places this area still keeps */
        int found = 0, all = 0;
        for (int i = 0; i < ROOM_COUNT; i++) {
            if (ROOMS[i].biome != b) continue;
            for (int j = 0; j < ROOMS[i].nsec; j++) { all++; found += secret_open(ROOMS[i].sec[j].id); }
        }
        if (all) {
            o = put_int(s, found, 1); *o++ = '/'; o = put_int(o, all, 1); a = " SECRETS"; while (*a) *o++ = *a++; *o = 0;
            text(466 - textw(s, 1), 27, 1, RGB(170,220,200), s);
        }
    }
    quad(30, 236, 35, 231, 40, 236, 35, 241, RGB(244,80,68));      text(44, 233, 1, RGB(170,176,196), "BOSS");
    quad(88, 236, 92, 232, 96, 236, 92, 240, RGB(255,214,110));    text(100, 233, 1, RGB(170,176,196), "ITEM");
    rect(142, 234, 10, 2, RGB(255,255,255)); rect(142, 236, 2, 3, RGB(255,255,255)); rect(150, 236, 2, 3, RGB(255,255,255)); text(156, 233, 1, RGB(170,176,196), "BENCH");
    rect(206, 232, 8, 9, RGB(120,220,255)); rect(208, 234, 4, 7, RGB(10,14,26)); text(218, 233, 1, RGB(170,176,196), "AREA DOOR");
    text(288, 233, 1, RGB(120,255,170), "P S"); text(310, 233, 1, RGB(170,176,196), "TRADERS");
    rect(370, 234, 5, 5, RGB(255,214,120)); text(379, 233, 1, RGB(170,176,196), "YOU");
    ctext(254, 1, RGB(150,156,180), G.map_wide ? "SQUARE: CLOSE UP    L/R: AREAS    SELECT: CLOSE"
                                                : "D-PAD: SCROLL   SQUARE: WHOLE AREA   L/R: AREAS   SELECT: CLOSE");
}

static void draw_item_screen(void) {
    if (G.item_kind == IT_NONE && (G.item == BOSS_SALTKING || G.item == BOSS_TWINS)) {
        ctext(70, 1, RGB(170,176,196), "BOSS DEFEATED");
        ctext(90, 3, RGB(200,244,255), "DEEP SEAL CLAIMED");
        char s[48], *o = put_int(s, seal_count(), 1); const char *a = " OF 2 SEALS"; while (*a) *o++ = *a++; *o = 0;
        ctext(134, 2, RGB(236,236,244), s);
        ctext(164, 1, RGB(190,196,216), "THE SEALED WELL IN THE MIRROR GARDENS NEEDS BOTH.");
        if (G.endt >= 45) ctext(212, 1, RGB(150,154,170), "CROSS: CONTINUE");
        return;
    }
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
    case AB_GLIDE: line1 = "WITH NO JUMPS LEFT, HOLD JUMP TO GLIDE."; line2 = "RISING AIR WILL CARRY YOU UP."; act = AC_JUMP; break;
    case AB_HOOK:  line1 = "DASH NEAR A HANGING LANTERN TO PULL YOURSELF TO IT."; line2 = "IT GLOWS BLUE WHEN IN REACH."; act = AC_DASH; break;
    case AB_QUAKE: line1 = "IN THE AIR, HOLD DOWN AND CAST TO DROP. IT IS FREE."; line2 = "IT BREAKS CRACKED FLOORS."; act = AC_CAST; break;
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
        Clip k = { 368, 9, 471, 67 };
        rect(366, 7, 107, 62, RGBA(200,206,230,90)); rect(367, 8, 105, 60, RGB(10,12,20));
        map_rooms(r->biome, (float)(int)(420 - (r->gx + p->x / CELL_W) * 56), (float)(int)(38 - (r->gy + (p->y - 10) / CELL_H) * 26), 56, 26, &k, 0);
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

    if (G.adventure && p->state == PS_SIT && G.screen == SC_PLAY) {
        int a = p->t > 25 ? 255 : p->t * 10;
        vgrad(0, 200, SCREEN_W, 72, RGBA(0,0,0,0), RGBA(0,0,0, a * 3 / 4));
        ctext(236, 2, RGBA(255,214,150,a), "RESTING");
        ctext(256, 1, RGBA(220,222,232,a), "TRIANGLE: RELICS      LEFT, RIGHT OR JUMP: STAND UP");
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
        draw_title_art();
        const char *m[] = { G.save.started ? "CONTINUE" : "ADVENTURE", "NEW GAME", "COLOSSEUM", "TRAINING ROOM", "CONTROLS", "QUIT" };
        for (int i = 0; i < 6; i++) {
            int sel = i == G.menu, locked = i == 2 && !G.save.finished, y = 106 + i * 20;
            if (sel) { hgrad(24, (float)y - 4, 190, 21, RGBA(255,160,70,110), RGBA(255,160,70,0)); text(34, y, 2, RGB(255,214,140), ">"); }
            text(52, y, 2, locked ? RGB(100,92,100) : sel ? RGB(255,230,180) : RGB(190,186,196), m[i]);
            if (locked) { ring(172, (float)y + 4, 4, 2, RGB(130,118,120)); rect(167, (float)y + 5, 11, 9, RGB(130,118,120)); rect(171, (float)y + 7, 3, 4, RGB(30,22,26)); }
        }
        if (G.msg_t) ctext(236, 1, RGB(255,190,130), G.msg);
        if (G.new_arm) ctext(236, 1, RGB(236,110,90), "THIS ERASES YOUR JOURNEY. PRESS CROSS AGAIN.");
        text(52, 254, 1, RGB(150,140,150), "CROSS: SELECT");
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
        draw_background();
        rect(40, 8, 400, 255, RGBA(8,6,10,185)); rect(40, 8, 400, 2, RGB(255,194,100)); rect(40, 261, 400, 2, RGB(255,194,100));
        ctext(17, 3, RGB(255,214,140), "THE COLOSSEUM");
        text(342, 44, 1, RGB(150,146,160), "WINS"); text(386, 44, 1, RGB(150,146,160), "BEST");
        int rows = 10, first = G.menu - rows / 2;
        if (first > BOSS_COUNT + 1 - rows) first = BOSS_COUNT + 1 - rows;
        if (first < 0) first = 0;
        if (first > 0) tri(236, 52, 240, 46, 244, 52, RGB(255,214,140));
        if (first + rows < BOSS_COUNT + 1) tri(236, 224, 244, 224, 240, 230, RGB(255,214,140));
        int beaten = 0;
        for (int i = 0; i < BOSS_COUNT; i++) beaten += (G.save.bosses >> i) & 1;
        { char t[24], *o = put_int(t, beaten, 1); const char *a = " UNLOCKED"; while (*a) *o++ = *a++; *o = 0; text(54, 44, 1, RGB(150,146,160), t); }
        for (int i = first; i < first + rows && i <= BOSS_COUNT; i++) {
            int open = i >= BOSS_COUNT || ((G.save.bosses >> i) & 1);
            const char *n = i >= BOSS_COUNT ? "BACK" : open ? BOSS_NAME[i] : "---";
            int y = 57 + (i - first) * 17;
            uint32_t c = i == G.menu ? RGB(255,214,140) : RGB(190,188,200);
            if (i == G.menu) { hgrad(46, (float)y - 3, 388, 16, RGBA(255,150,60,120), RGBA(255,150,60,10)); text(52, y + 1, 1, c, ">"); }
            text(66, y + 1, 1, open ? c : RGB(100,96,110), n);
            if (!open) text(96, y + 1, 1, RGB(100,96,110), "NOT YET DEFEATED");
            if (i < BOSS_COUNT && open) {
                char t[16]; *put_int(t, G.save.wins[i], 1) = 0; text(348, y + 1, 1, c, t);
                if (G.save.best[i]) { time_str(t, G.save.best[i]); text(386, y + 1, 1, c, t); }
                else text(386, y + 1, 1, RGB(100,96,110), "-:--");
                quad(330, y + 4, 334, y, 338, y + 4, 334, y + 8, G.save.wins[i] ? THEME[boss_biome(i)].edge : RGB(70,66,80));
            }
        }
        if (G.msg_t) ctext(236, 1, RGB(255,150,110), G.msg);
        else ctext(236, 1, RGB(170,166,182), "YOU FIGHT WITH YOUR OWN BLADE, HEALTH AND RELICS.");
        ctext(250, 1, RGB(255,214,150), "CROSS: FIGHT    TRIANGLE: RELICS    CIRCLE: BACK");
        return;
    }
    if (G.screen == SC_RELICS) { draw_relics_screen(); return; }
    if (G.screen == SC_SHOP || G.screen == SC_SMITH) { draw_shop_screen(); return; }
    if (G.screen == SC_MAP) { draw_map_screen(); return; }

    draw_background();
    ox = -(int)G.cam; oy = -(int)G.camy;
    if (G.shake) { ox += (G.frame & 1) ? 2 : -2; oy += (G.frame & 2) ? 1 : -1; }
    draw_terrain();
    draw_features();
    draw_props();
    draw_foes();
    draw_boss();
    if (G.p.state == PS_ZIP) {                           /* the hook's line */
        limb(G.p.x, G.p.y - 14, G.p.hook_x, G.p.hook_y, 1.6f, 1.6f, RGB(190,240,255));
        ring(G.p.hook_x, G.p.hook_y, 5, 1.5f, RGB(230,252,255));
    }
    if (G.p.gliding && G.p.hp > 0) {                     /* the Ash Sail */
        float x = G.p.x, y = G.p.y - PH - 5, fl = wave(G.frame * 5) * 1.5f;
        tri(x - 22, y + 3 + fl, x, y - 11, x - 3, y - 1, RGB(226,206,178));
        tri(x + 22, y + 3 - fl, x, y - 11, x + 3, y - 1, RGB(206,184,160));
        tri(x - 3, y - 1, x, y - 11, x + 3, y - 1, RGB(240,226,200));
        limb(x - 20, y + 3 + fl, x - 4, y + 9, 1, 1, RGB(150,124,110));
        limb(x + 20, y + 3 - fl, x + 4, y + 9, 1, 1, RGB(150,124,110));
    }
    draw_player();
    draw_veils();
    if (G.adventure && has(RL_SEEKER)) {                 /* the relic that notices things */
        const Room *r = &ROOMS[G.room];
        for (int i = 0; i < r->nsec; i++) {
            const Secret *s = &r->sec[i];
            if (secret_open(s->id)) continue;
            for (int k = 0; k < 4; k++) {
                int a = G.frame + k * 16;
                float px = (s->x0 + s->x1) * 0.5f + wave(a + 16) * 14, py = (s->y0 + s->y1) * 0.5f + wave(a) * 14;
                rect(px - 2, py, 5, 1, RGBA(180,255,230,210)); rect(px, py - 2, 1, 5, RGBA(180,255,230,210));
            }
        }
    }
    draw_hazards();
    for (int i = 0; i < MAX_PART; i++)
        if (G.part[i].life) rect(G.part[i].x - 1, G.part[i].y - 1, 3, 3, G.part[i].col);
    ox = oy = 0;
    draw_vignette();
    if (G.fade) rect(0, 0, SCREEN_W, SCREEN_H, RGBA(0,0,0, G.fade > 16 ? 255 : G.fade * 15));
    draw_hud();

    if (G.screen == SC_ITEM) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,225));
        draw_item_screen();
    } else if (G.screen == SC_ENDING) {
        rect(0, 0, SCREEN_W, SCREEN_H, RGBA(6,8,14,225));
        int deep = G.item == BOSS_UNDERVOW;
        ctext(64, 3, deep ? RGB(200,160,255) : RGB(255,210,130), deep ? "NOTHING LEFT UNSPOKEN" : "THE VOW IS KEPT");
        char t[40] = "JOURNEY TIME "; time_str(t + 13, G.save.play_f); ctext(112, 2, RGB(220,224,236), t);
        ctext(146, 1, RGB(180,184,200), deep ? "EVERY BROKEN OATH IS AT REST. THE JOURNEY IS COMPLETE." : "THE LAMP BURNS ON. BUT SOMETHING STIRS BELOW.");
        ctext(168, deep ? 2 : 1, RGB(255,214,140), deep ? "THANK YOU FOR PLAYING" : "A SECOND ROAD HAS OPENED IN THE ANTECHAMBER.");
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
        const char *m[] = { "FIGHT AGAIN", G.hero ? "COLOSSEUM" : "MAIN MENU", "MAIN MENU" };
        menu_list(166, m, G.hero ? 3 : 2);
    }
}
