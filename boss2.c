/* Fourteen more bosses. Each is a body, a style and two lists of moves drawn from
   one shared library, so a new boss costs very little code or memory. */
#include <math.h>
#include "boss2.h"
#include "foes.h"
#include "paint.h"

#define B (G.b)
#define P (G.p)

typedef struct {
    int kind, w, h, hp, style, pace;          /* pace = idle frames between attacks */
    float walk;
    unsigned char first[6], second[10];        /* 0-terminated */
} Def;

static const Def DEFS[] = {
 { BOSS_BELLOWS, 46, 46, 520, ST_SLAG, 38, 0.7f,
   { M_BREATH, M_LOB, M_LEAP, M_CHASE },        { M_BREATH, M_LOB, M_LEAP, M_CHASE, M_RAIN, M_BEAM } },
 { BOSS_BRINE,   54, 34, 600, ST_BRINE, 34, 0.0f,
   { M_HOPS, M_BEAM, M_BUBBLE, M_RAIN },        { M_HOPS, M_BEAM, M_BUBBLE, M_RAIN, M_LEAP, M_FAN } },
 { BOSS_MATRON,  36, 52, 660, ST_SPORE, 34, 0.5f,
   { M_BUBBLE, M_WAVE, M_FAN, M_SUMMON },       { M_BUBBLE, M_WAVE, M_FAN, M_SUMMON, M_BURROW, M_RING } },
 { BOSS_RIME,    30, 48, 740, ST_FROST, 28, 1.1f,
   { M_DASH, M_RAIN, M_BEAM, M_RING },          { M_DASH, M_RAIN, M_BEAM, M_RING, M_LEAP, M_CHASE } },
 { BOSS_GRAVE,   28, 50, 780, ST_BONE, 28, 1.0f,
   { M_BOOMER, M_LOB, M_CHASE, M_SUMMON },      { M_BOOMER, M_LOB, M_CHASE, M_SUMMON, M_BURROW, M_DASH } },
 { BOSS_FIRST,   26, 46, 950, ST_THRONE, 20, 1.3f,
   { M_BLINK, M_RAIN, M_RING, M_DASH, M_BOOMER },
   { M_BLINK, M_RAIN, M_RING, M_DASH, M_BOOMER, M_BEAM, M_WAVE, M_FAN, M_BREATH } },
 /* Act II: they hit harder (see below) and share nine moves of their own */
 { BOSS_INDEX,    34, 52, 1250, ST_INK,    28, 0.6f,
   { M_FAN, M_SPIRAL, M_PINCER, M_BLINK },
   { M_FAN, M_SPIRAL, M_PINCER, M_BLINK, M_CROSS, M_BEAM } },
 { BOSS_ROC,      54, 42, 1400, ST_WIND,   28, 1.0f,
   { M_ZIGZAG, M_LEAP, M_BREATH, M_SEEK },
   { M_ZIGZAG, M_LEAP, M_BREATH, M_SEEK, M_PILLARS, M_BOOMER } },
 { BOSS_ORRERY,   40, 48, 1550, ST_BRASS,  26, 0.5f,
   { M_ORBIT, M_BEAM, M_RING, M_CROSS },
   { M_ORBIT, M_BEAM, M_RING, M_CROSS, M_GEYSER, M_SPIRAL, M_DASH } },
 { BOSS_SALTKING, 42, 56, 1750, ST_SALT,   28, 0.7f,
   { M_GEYSER, M_LOB, M_LEAP, M_PINCER },
   { M_GEYSER, M_LOB, M_LEAP, M_PINCER, M_RAIN, M_SUMMON, M_BURROW } },
 { BOSS_TWINS,    28, 48, 1850, ST_MIRROR, 22, 1.2f,
   { M_MIRROR, M_BOOMER, M_FAN, M_DASH },
   { M_MIRROR, M_BOOMER, M_FAN, M_DASH, M_CROSS, M_ORBIT, M_SEEK } },
 { BOSS_UNDERVOW, 44, 58, 2600, ST_VOID,   20, 1.0f,
   { M_SPIRAL, M_PILLARS, M_SEEK, M_DASH, M_PINCER },
   { M_SPIRAL, M_PILLARS, M_SEEK, M_MIRROR, M_CROSS, M_ORBIT, M_ZIGZAG, M_GEYSER, M_CHASE, M_BEAM } },
 { BOSS_SCRIBE,   24, 44, 1900, ST_INK,    20, 1.4f,
   { M_SEEK, M_MIRROR, M_FAN, M_WAVE },
   { M_SEEK, M_MIRROR, M_FAN, M_WAVE, M_SPIRAL, M_CROSS, M_BLINK } },
 { BOSS_TYRANT,   48, 60, 2100, ST_WIND,   22, 1.1f,
   { M_ZIGZAG, M_PILLARS, M_LEAP, M_BREATH },
   { M_ZIGZAG, M_PILLARS, M_LEAP, M_BREATH, M_ORBIT, M_RING, M_DASH, M_CHASE } },
};

static const Def *def(void) {
    for (unsigned i = 0; i < sizeof DEFS / sizeof DEFS[0]; i++) if (DEFS[i].kind == B.kind) return &DEFS[i];
    return &DEFS[0];
}

void boss2_reset(void) {
    const Def *d = def();
    B.w = (float)d->w; B.h = (float)d->h; B.hp = d->hp;
}

static void done(void) { B.state = BS_IDLE; B.t = 0; B.step = 0; B.vx = 0; B.move = M_NONE; B.hidden = 0; }
static int  toward(void) { return P.x < B.x ? -1 : 1; }

static Hazard *emit(int type, float x, float y, float vx, float vy, float w, float h, int warn, int life) {
    Hazard *z = hz_spawn(type, x, y, vx, vy, w, h, warn, life);
    if (z) {
        z->style = def()->style;
        /* in Act II the great blows take two masks */
        if (B.kind > BOSS_FIRST && (type == HZ_BEAM || type == HZ_ERUPT)) z->dmg = 2;
    }
    return z;
}
static void waves(float speed, float height) {
    emit(HZ_SHOCK, B.x - B.w/2, FLOOR_Y - height/2, -speed, 0, 14, height, 0, 150);
    emit(HZ_SHOCK, B.x + B.w/2, FLOOR_Y - height/2,  speed, 0, 14, height, 0, 150);
}
static void erupt(float x, float h, int warn) {
    if (x > WALL_L + 8 && x < WALL_R - 8) emit(HZ_ERUPT, x, FLOOR_Y - h/2, 0, 0, 22, h, warn, warn + 18);
}
static void thud(void) { G.shake = 10; fx_burst(B.x, FLOOR_Y, 12, 0xff607080u, 3.0f); }
static int airborne(float g) {
    B.vy += g; B.y += B.vy;
    if (B.y >= FLOOR_Y) { B.y = FLOOR_Y; B.vy = 0; return 0; }
    return 1;
}
static void leap_to(float x, float vy, float g) {
    float air = 2.0f * vy / g;
    B.vy = -vy; B.y -= 1; B.vx = clampf((x - B.x) / air, -6.5f, 6.5f);
}

static int pick_move(void) {
    const Def *d = def();
    const unsigned char *l = B.phase == 2 ? d->second : d->first;
    int max = B.phase == 2 ? 10 : 6, n = 0;
    while (n < max && l[n]) n++;
    int m = l[rnd(n)];
    for (int tries = 0; tries < 4 && m == B.last; tries++) m = l[rnd(n)];
    if (m == B.last) m = l[(rnd(n) + 1) % n];
    B.last = m;
    return m;
}

static void run_move(void) {
    int two = B.phase == 2, t = B.t, wind = two ? 22 : 30;
    float mouth = B.y - B.h * 0.55f;
    switch (B.move) {
    case M_LEAP: {
        int jumps = two ? 2 : 1;
        if (B.step == 0 && t >= wind) { leap_to(P.x, 7.4f, 0.30f); B.step = 1; }
        else if (B.step == 1 && !airborne(0.30f)) {
            B.vx = 0; thud(); waves(two ? 4.0f : 3.1f, 20); B.count++; B.step = 2; B.t = 100;
        } else if (B.step == 2 && t > 124) {
            if (B.count < jumps) { B.step = 0; B.t = wind - 14; B.face = toward(); } else done();
        }
    } break;
    case M_DASH:
        if (t < wind + 6) { B.face = toward(); break; }
        if (B.step == 0) {
            B.vx = B.face * (two ? 6.2f : 5.0f);
            if (two && t % 9 == 0) erupt(B.x - B.face * 20, 26, 20);
            if ((B.face < 0 && B.x <= WALL_L + B.w/2 + 1) || (B.face > 0 && B.x >= WALL_R - B.w/2 - 1)) {
                B.vx = 0; B.step = 1; B.t = 200; G.shake = 12;
            }
        } else if (t > 234) done();
        break;
    case M_FAN: {
        int volleys = two ? 3 : 2;
        if (t >= wind && (t - wind) % 28 == 0 && B.step < volleys) {
            B.face = toward();
            float base = atan2f((P.y - 10) - mouth, P.x - B.x);
            int n = (B.step & 1) ? 4 : 5;
            for (int i = 0; i < n; i++) {
                float a = base + (i - (n - 1) * 0.5f) * 0.24f;
                emit(HZ_BOLT, B.x, mouth, cosf(a) * 3.0f, sinf(a) * 3.0f, 10, 10, 0, 170);
            }
            B.step++;
        }
        if (t > wind + volleys * 28 + 20) done();
    } break;
    case M_LOB: {
        int n = two ? 7 : 5;
        if (t >= wind && (t - wind) % 11 == 0 && B.step < n) {
            B.face = toward();
            float reach = (P.x - B.x) / 52.0f + (B.step - n / 2) * 0.55f;
            emit(HZ_LOB, B.x, B.y - B.h, clampf(reach, -6.0f, 6.0f), -4.6f, 13, 13, 0, 200);
            B.step++;
        }
        if (t > wind + n * 11 + 40) done();
    } break;
    case M_RING:
        if (t == wind || t == wind + 24 || (two && t == wind + 48)) {
            int n = two ? 12 : 10; float off = (t == wind + 24) ? 3.14159265f / n : 0;
            for (int i = 0; i < n; i++) {
                float a = 6.2831853f * i / n + off;
                emit(HZ_BOLT, B.x, mouth, cosf(a) * 2.3f, sinf(a) * 2.3f, 9, 9, 0, 160);
            }
            G.shake = 5;
        }
        if (t > wind + 80) done();
        break;
    case M_RAIN:
        if (t == 16) {
            int n = two ? 10 : 7;
            for (int i = 0; i < n; i++) {
                float x = i % 4 == 0 ? P.x + rnd(21) - 10 : (float)(30 + rnd(ARENA_W - 60));
                emit(HZ_ROCK, x, 10, 0, 1.0f, 15, 15, 30 + i * 9, 220);
            }
            G.shake = 14;
        }
        if (t > (two ? 130 : 105)) done();
        break;
    case M_CHASE: {
        int n = two ? 6 : 4, gap = two ? 20 : 26;
        if (t >= 12 && (t - 12) % gap == 0 && B.step < n) { erupt(P.x, 58, 28); B.step++; }
        if (t > 12 + n * gap + 30) done();
    } break;
    case M_WAVE:
        if (t == 14)
            for (int i = 1; i <= 8; i++) {
                int warn = 20 + i * (two ? 6 : 8);
                erupt(B.x - i * 52.0f, 40, warn); erupt(B.x + i * 52.0f, 40, warn);
            }
        if (t > (two ? 100 : 118)) done();
        break;
    case M_BEAM: {                       /* low ones: jump. high ones: stay down */
        int n = two ? 4 : 3;
        if (t >= 8 && (t - 8) % 46 == 0 && B.step < n) {
            int high = rnd(2);
            emit(HZ_BEAM, ARENA_W / 2.0f, FLOOR_Y - (high ? 36.0f : 9.0f), 0, 0, ARENA_W, 14, 36, 36 + 12);
            B.step++;
        }
        B.face = toward();
        if (t > 8 + n * 46 + 24) done();
    } break;
    case M_BOOMER:
        if (t < wind) B.face = toward();
        if (t == wind) emit(HZ_BOOMER, B.x + B.face * 18, FLOOR_Y - 14, B.face * 7.6f, 0, 24, 18, 0, 72);
        if (two && t == wind + 30) emit(HZ_BOOMER, B.x + B.face * 18, FLOOR_Y - 52, B.face * 7.0f, 0, 24, 18, 0, 66);
        if (t > wind + 108) done();
        break;
    case M_SUMMON:
        if (t == 40) {
            int alive = 0;
            for (int i = 0; i < MAX_FOE; i++) alive += G.foe[i].type != 0;
            int base = boss_biome(B.kind) * 4;       /* helpers from this boss's biome */
            int sp = base;
            for (int k = 0; k < 4; k++)
                if (SPECIES[base+k].beh == FB_WALKER || SPECIES[base+k].beh == FB_BURSTER || SPECIES[base+k].beh == FB_CHARGER) { sp = base + k; break; }
            for (int i = 0, made = 0; i < MAX_FOE && made < 2 && alive + made < 3; i++) {
                if (G.foe[i].type) continue;
                foe_spawn(&G.foe[i], sp, made ? WALL_R - 70 : WALL_L + 70, FLOOR_Y);
                G.foe[i].hp = 22;
                fx_burst(G.foe[i].x, FLOOR_Y - 8, 16, 0xffd0e0f0u, 2.5f);
                made++;
            }
        }
        if (t > 70) done();
        break;
    case M_BLINK: {
        int times = two ? 3 : 2;
        B.hidden = t > 8 && t < 28;
        if (t == 8) fx_burst(B.x, mouth, 18, 0xff40a0ffu, 3.0f);
        if (t == 28) {
            float side = rnd(2) ? 1.0f : -1.0f;
            float x = P.x + side * 52;
            if (x < WALL_L + 30 || x > WALL_R - 30) x = P.x - side * 52;
            B.x = x; B.face = toward();
            fx_burst(B.x, mouth, 18, 0xff40a0ffu, 3.0f);
            emit(HZ_BURST, B.x + B.face * 34, FLOOR_Y - 20, 0, 0, 58, 38, 18, 28);
        }
        if (t > 60) { if (++B.count < times) B.t = 0; else if (t > 84) done(); else B.count--; }
    } break;
    case M_BURROW:
        if (B.step == 0) {
            B.hidden = t > 20;
            if (t > 24 && t < 78) {
                B.x += clampf(P.x - B.x, -3.6f, 3.6f);
                if (t % 4 == 0) fx_burst(B.x, FLOOR_Y, 3, 0xff708090u, 2.0f);
            }
            if (t == 80) erupt(B.x, 46, 26);
            if (t >= 106) { B.step = 1; B.hidden = 0; B.vy = -6.2f; B.y = FLOOR_Y - 1; thud(); waves(3.2f, 16); }
        } else {
            B.hidden = 0;
            if (!airborne(0.3f)) { if (B.step == 1) { B.step = 2; B.t = 200; thud(); } else if (t > 232) done(); }
        }
        break;
    case M_HOPS: {
        int n = two ? 4 : 3;
        if (B.step == 0 && t >= 18) { B.face = toward(); leap_to(P.x + B.face * 20, 5.2f, 0.32f); B.step = 1; }
        else if (B.step == 1 && !airborne(0.32f)) {
            B.vx = 0; thud(); waves(2.6f, 12); B.step = 0; B.t = two ? 4 : 0;
            if (++B.count >= n) { B.step = 2; B.t = 100; }
        } else if (B.step == 2 && t > 136) done();
    } break;
    case M_BREATH:
        if (t < wind) B.face = toward();
        else if (t < wind + (two ? 66 : 52) && t % 4 == 0) {
            float a = 0.45f - (t - wind) * (two ? 0.017f : 0.019f);       /* sweeps upward */
            emit(HZ_BOLT, B.x + B.face * B.w/2, mouth, cosf(a) * 4.2f * B.face, sinf(a) * 4.2f, 12, 12, 0, 34);
        }
        if (t > wind + 100) done();
        break;
    case M_BUBBLE: {
        int n = two ? 7 : 5;
        if (t >= 14 && (t - 14) % 14 == 0 && B.step < n) {
            float dx = P.x - B.x;
            emit(HZ_DRIFT, B.x, mouth, clampf(dx / 120.0f, -2.2f, 2.2f) + (rnd(21) - 10) * 0.05f,
                 -1.6f + rnd(20) * 0.04f, 15, 15, 0, 230);
            B.step++;
        }
        if (t > 14 + n * 14 + 36) done();
    } break;
    case M_SPIRAL: {                     /* a turning stream: circle with it */
        int end = wind + (two ? 96 : 76);
        if (t >= wind && t < end && t % (two ? 5 : 6) == 0) {
            float a = (t - wind) * 0.11f * (B.count ? -1 : 1);
            int arms = two ? 3 : 2;
            for (int i = 0; i < arms; i++) {
                float q = a + 6.2831853f * i / arms;
                emit(HZ_BOLT, B.x, mouth, cosf(q) * 2.1f, sinf(q) * 2.1f, 9, 9, 0, 170);
            }
        }
        if (t > end + 40) done();
    } break;
    case M_CROSS: {                      /* a wall of shot from each side, each with one gap */
        int walls = two ? 3 : 2;
        if (t >= wind && (t - wind) % 62 == 0 && B.step < walls) {
            int from_left = (B.step & 1) ^ (P.x > ARENA_W / 2);
            int gap = rnd(3);
            for (int k = 0; k < 7; k++) {
                if (k == gap || k == gap + 1) continue;
                emit(HZ_BOLT, from_left ? WALL_L + 6.0f : WALL_R - 6.0f, FLOOR_Y - 8.0f - k * 21.0f,
                     (from_left ? 1.0f : -1.0f) * (two ? 2.9f : 2.4f), 0, 10, 10, 26, 280);
            }
            B.step++;
        }
        B.face = toward();
        if (t > wind + walls * 62 + 60) done();
    } break;
    case M_SEEK: {                       /* slow hunters: outrun them or strike them with a spell */
        int n = two ? 5 : 3;
        if (t >= wind && (t - wind) % 16 == 0 && B.step < n) {
            float a = -1.5707963f + (B.step - (n - 1) * 0.5f) * 0.7f;
            emit(HZ_SEEK, B.x + cosf(a) * 26, B.y - B.h + sinf(a) * 12, cosf(a) * 2.2f, sinf(a) * 2.2f, 11, 11, 14, 170);
            B.step++;
        }
        if (t > wind + n * 16 + 56) done();
    } break;
    case M_GEYSER:                       /* every other column, then the ones between */
        if (t == 14 || t == 66 || (two && t == 118)) {
            int odd = (t == 66);
            float shift = (float)(((int)P.x) % 112);
            for (int i = 0; i < 6; i++) erupt(shift + i * 112.0f + (odd ? 56.0f : 0.0f) - 4.0f, 52, 34);
            G.shake = 5;
        }
        if (t > (two ? 186 : 134)) done();
        break;
    case M_PILLARS: {                    /* a row of columns marching across the room */
        if (B.step == 0 && t == 12) { B.count = P.x < ARENA_W / 2; B.step = 1; }
        int n = 10, gap = two ? 8 : 10;
        if (B.step >= 1 && B.step <= n && t >= 14 && (t - 14) % gap == 0) {
            float x = WALL_L + 22.0f + (B.step - 1) * 63.0f;
            erupt(B.count ? ARENA_W - x : x, 66, 30);
            B.step++;
        }
        B.face = toward();
        if (t > 14 + n * gap + 52) done();
    } break;
    case M_ORBIT: {                      /* blades that circle outward from the boss */
        if (t == wind) {
            int n = two ? 5 : 3;
            for (int i = 0; i < n; i++) {
                Hazard *z = emit(HZ_BLADE, B.x, mouth, 6.2831853f * i / n, two ? 0.062f : 0.05f, 16, 16, 0, 130);
                if (z) z->id = i;
            }
        }
        if (t > wind) B.vx = toward() * (two ? 0.8f : 0.55f);
        if (t > wind + 138) done();
    } break;
    case M_ZIGZAG:                       /* rebounds about the room, then drops */
        if (B.step == 0) {
            B.face = toward();
            if (t >= wind + 6) { B.step = 1; B.vx = B.face * (two ? 5.6f : 4.6f); B.vy = -(two ? 5.0f : 4.2f); B.y -= 2; }
        } else if (B.step == 1) {
            B.y += B.vy;
            if ((B.vx < 0 && B.x <= WALL_L + B.w/2 + 1) || (B.vx > 0 && B.x >= WALL_R - B.w/2 - 1)) {
                B.vx = -B.vx; B.face = B.vx < 0 ? -1 : 1; B.count++; G.shake = 6;
            }
            if (B.vy < 0 && B.y - B.h < 34) { B.vy = -B.vy; B.count++; }
            if (B.vy > 0 && B.y >= FLOOR_Y) {
                B.y = FLOOR_Y; B.vy = -B.vy; B.count++; thud();
                if (two) waves(2.8f, 13);
            }
            if (B.count >= (two ? 8 : 6)) { B.step = 2; B.vx *= 0.3f; B.vy = 0; }
        } else if (B.step == 2) {
            if (!airborne(0.35f)) { B.vx = 0; B.step = 3; B.t = 200; thud(); }
        } else if (t > 236) done();
        break;
    case M_MIRROR: {                     /* it steps to your reflection and strikes from there */
        int times = two ? 3 : 2;
        B.hidden = t > 8 && t < 26;
        if (t == 8) fx_burst(B.x, mouth, 18, 0xfffff0c0u, 3.0f);
        if (t == 26) {
            B.x = clampf(ARENA_W - P.x, WALL_L + B.w/2 + 6, WALL_R - B.w/2 - 6);
            if (fabsf(B.x - P.x) < 110) B.x = P.x < ARENA_W / 2 ? WALL_R - 50.0f : WALL_L + 50.0f;
            B.face = toward();
            fx_burst(B.x, mouth, 18, 0xfffff0c0u, 3.0f);
        }
        if (t == 48) {                   /* the true shot, and its echo from the other wall */
            float base = atan2f((P.y - 10) - mouth, P.x - B.x);
            for (int i = -1; i <= 1; i++)
                emit(HZ_BOLT, B.x, mouth, cosf(base + i * 0.3f) * 3.2f, sinf(base + i * 0.3f) * 3.2f, 10, 10, 0, 170);
            float gx = B.face > 0 ? WALL_R - 6.0f : WALL_L + 6.0f;
            emit(HZ_BOLT, gx, FLOOR_Y - 11.0f, -B.face * 2.9f, 0, 11, 11, 24, 240);
        }
        if (t > 76) { if (B.count < times - 1) { B.count++; B.t = 0; } else if (t > 96) done(); }
    } break;
    case M_PINCER: {                     /* eruptions close in from both walls and stop short of you */
        if (B.step == 0 && t >= 14) { B.tx = clampf(P.x, 90, ARENA_W - 90); B.step = 1; }
        int gap = two ? 7 : 9;
        if (B.step >= 1 && t >= 14 && (t - 14) % gap == 0) {
            float l = WALL_L + 18.0f + (B.step - 1) * 46.0f, r = WALL_R - 18.0f - (B.step - 1) * 46.0f;
            int any = 0;
            if (l < B.tx - 40) { erupt(l, 52, 28); any = 1; }
            if (r > B.tx + 40) { erupt(r, 52, 28); any = 1; }
            if (any) B.step++;
            else if (B.step < 100) {     /* last, the middle: step into the cleared edge */
                erupt(B.tx, 66, 46); erupt(B.tx - 24, 66, 46); erupt(B.tx + 24, 66, 46);
                B.step = 100; B.count = t;
            }
        }
        if (B.step >= 100 && t > B.count + 80) done();
    } break;
    default: done(); break;
    }
}

int boss2_heavy(void) {
    if (B.kind <= BOSS_FIRST || B.kind >= BOSS_DUMMY || B.state != BS_MOVE) return 0;
    return (B.move == M_DASH && B.t > 36 && B.step == 0) || (B.move == M_ZIGZAG && B.step == 1);
}

void boss2_update(void) {
    const Def *d = def();
    if (B.state == BS_IDLE) {
        B.face = toward();
        B.vx = fabsf(P.x - B.x) > 74 ? B.face * d->walk : 0;
        if (B.y < FLOOR_Y) airborne(0.3f);
        if (B.t > (B.phase == 2 ? d->pace * 2 / 3 : d->pace)) {
            B.state = BS_MOVE; B.t = 0; B.step = 0; B.count = 0; B.vx = 0; B.move = pick_move();
        }
    } else if (B.state == BS_MOVE) {
        run_move();
    }
}

/* ------------------------------- art ----------------------------------- */
#define C(col) (flash ? RGB(255,255,255) : (col))

void boss2_draw(float x, float y, int flash, int tell) {
    const int f = B.face, two = B.phase == 2, mv = B.state == BS_MOVE ? B.move : M_NONE;
    if (B.kind > BOSS_FIRST) { boss3_draw(x, y, flash, tell); return; }
    const int dead = B.state == BS_DEAD, down = B.state == BS_STAGGER || dead;
    const float breathe = wave(G.frame) * 1.5f;
    const float walk = (B.vx != 0 && B.y >= FLOOR_Y) ? wave(G.frame * (mv == M_DASH ? 7 : 3)) : 0;
    float crouch = down ? 12.0f : 0;
    if ((mv == M_LEAP || mv == M_HOPS) && B.step != 1) crouch = B.step == 2 ? clampf((120 - B.t) * 0.5f, 0, 10) : clampf(B.t * 0.45f, 0, 10);
    if (mv == M_BURROW) {                                  /* sinking, then a travelling mound */
        if (B.step == 0 && B.t <= 20) crouch = B.t * 1.6f;
        if (B.hidden) {
            ellipse(B.x, FLOOR_Y, 20 + wave(G.frame * 6) * 3, 6, RGB(86,78,70));
            return;
        }
    }
    if (B.hidden) return;
    if (dead) crouch = clampf(B.t * 0.3f, 0, B.h * 0.6f);

    switch (B.kind) {
    case BOSS_BELLOWS: {                                   /* a walking furnace */
        uint32_t iron = C(tell ? RGB(230,130,70) : two ? RGB(150,66,42) : RGB(104,70,64));
        uint32_t dark = C(RGB(58,40,40));
        limb(x - 14, y - 14 + crouch*0.4f, x - 18 + walk*5, y, 11, 13, dark);
        limb(x + 14, y - 14 + crouch*0.4f, x + 18 - walk*5, y, 11, 13, dark);
        float top = y - 46 + crouch + breathe * 0.5f;
        quad(x - 23, y - 14 + crouch*0.4f, x - 19, top, x + 19, top, x + 23, y - 14 + crouch*0.4f, iron);
        float glow = (mv == M_BREATH || mv == M_LOB) ? 3 + wave(G.frame*9)*2 : wave(G.frame*2);
        ellipse(x + f*4, y - 27 + crouch*0.7f, 11 + glow, 8 + glow*0.6f, RGB(255,120,30));
        ellipse(x + f*4, y - 27 + crouch*0.7f, 6 + glow, 4 + glow*0.5f, RGB(255,220,120));
        for (int i = -1; i <= 1; i++) rect(x + f*4 + i*7 - 1, y - 37 + crouch*0.7f, 2, 20, dark);
        for (int i = -1; i <= 1; i += 2) {                  /* chimneys and smoke */
            rect(x + i*13 - 4, top - 13, 8, 15, dark);
            float rise = (float)((G.frame / 2 + (i > 0 ? 17 : 0)) % 24);
            if (!dead) ellipse(x + i*13 + wave(G.frame + i*20)*3, top - 16 - rise, 3 + rise*0.2f, 3 + rise*0.15f, RGBA(130,120,120, 150 - (int)rise*6));
        }
        float squeeze = (mv == M_BREATH && B.t > 20) ? 3.0f + wave(G.frame*10)*3 : 8;
        quad(x - f*20, top + 8, x - f*36, top + 8 - squeeze, x - f*36, top + 16 + squeeze, x - f*20, top + 18, C(RGB(150,96,60)));
        rect(x + f*17 - 4, top + 5, 9, 5, RGB(255,170,60));
    } break;
    case BOSS_BRINE: {                                     /* a great toad */
        uint32_t skin = C(tell ? RGB(180,240,210) : two ? RGB(40,100,128) : RGB(58,112,100));
        float stretch = (B.y < FLOOR_Y) ? 8.0f : -crouch * 0.6f + breathe;
        float cy = y - 17 - stretch * 0.5f + crouch * 0.3f;
        for (int i = -1; i <= 1; i += 2) {
            limb(x + i*18, y - 12, x + i*30, y - 6 + (B.y < FLOOR_Y ? 8 : 0), 11, 7, skin);
            limb(x + i*30, y - 6, x + i*24, y + (B.y < FLOOR_Y ? 8 : 0), 7, 4, skin);
        }
        ellipse(x, cy, 28 - stretch*0.4f, 17 + stretch*0.6f, skin);
        ellipse(x + f*4, cy + 7, 20, 9 + (mv == M_BUBBLE ? 3 + wave(G.frame*6)*2 : 0), C(RGB(176,200,150)));
        for (int i = -1; i <= 1; i += 2) {
            ellipse(x + f*8 + i*10, cy - 16, 7, 7, skin);
            ellipse(x + f*10 + i*10, cy - 17, 4, down ? 1.0f : 4.0f, RGB(250,220,90));
            rect(x + f*11 + i*10, cy - 19, 2, 5, RGB(20,20,24));
        }
        for (int i = 0; i < 5; i++) ellipse(x - 18 + i*9, cy - 7 + (i&1)*5, 2.5f, 2.5f, C(RGB(120,200,170)));
        if (mv == M_BEAM || mv == M_FAN) {
            ellipse(x + f*22, cy + 1, 8, 7, RGB(60,22,40));
            limb(x + f*22, cy + 2, x + f*(34 + wave(G.frame*8)*6), cy + 6, 5, 3, RGB(220,100,130));
        } else limb(x - f*2, cy + 1, x + f*26, cy - 1, 2, 2, RGB(20,40,40));
    } break;
    case BOSS_MATRON: {                                    /* a towering bloom */
        uint32_t stalk = C(two ? RGB(122,70,112) : RGB(108,128,78));
        uint32_t cap = C(tell ? RGB(255,220,150) : two ? RGB(208,76,110) : RGB(156,82,138));
        float sway = wave(G.frame) * 4 + (mv == M_FAN ? -f * 6.0f : 0);
        for (int i = -3; i <= 3; i++)
            limb(x + i*3, y - 12 + crouch*0.3f, x + i*9 + walk*(i&1 ? 4 : -4), y - ((i&1) ? 2 : 0), 6, 2, stalk);
        quad(x - 10, y - 8, x - 6 + sway, y - 38 + crouch, x + 6 + sway, y - 38 + crouch, x + 10, y - 8, stalk);
        float hx = x + sway, hy = y - 42 + crouch;
        float open = (mv == M_SUMMON || mv == M_RING || mv == M_BUBBLE) ? 7 + wave(G.frame*5)*2 : 0;
        for (int i = 0; i < 6; i++) {                       /* petals */
            int a = 6 + i;                                  /* upper half of the circle */
            limb(hx, hy, hx + CS[a]*(24 + open) + (i - 2.5f)*2, hy + SN[a]*(18 + open) - 2, 13, 4, cap);
        }
        ellipse(hx, hy - 2, 17 + open*0.4f, 11, cap);
        for (int i = 0; i < 4; i++) ellipse(hx - 12 + i*8, hy - 8 - (i&1)*3, 2.5f, 2.5f, C(RGB(240,236,160)));
        ellipse(hx, hy + 9, 8, 9, C(RGB(226,214,196)));
        rect(hx - 5 + f, hy + 6, 3, down ? 1 : 3, RGB(60,20,50)); rect(hx + 2 + f, hy + 6, 3, down ? 1 : 3, RGB(60,20,50));
        for (int i = -1; i <= 1; i += 2) {                  /* vine arms */
            float lift = (mv == M_WAVE) ? (B.t < 14 ? -28.0f : 12.0f) : wave(G.frame + i*24) * 5;
            float ex = x + i*22, ey = y - 24 + lift + crouch*0.5f;
            limb(x + i*7 + sway*0.5f, y - 30 + crouch, ex, ey, 5, 3, stalk);
            limb(ex, ey, ex + i*12, ey + 9 - lift*0.3f, 3, 1, stalk);
        }
    } break;
    case BOSS_RIME: {                                      /* a knight of ice */
        uint32_t ice = C(tell ? RGB(255,255,255) : two ? RGB(96,160,226) : RGB(118,176,206));
        uint32_t core = C(RGB(226,248,255)), dark = C(RGB(52,80,118));
        float lean = mv == M_DASH ? (B.t < 30 ? -f*5.0f : f*10.0f) : 0;
        limb(x - 6, y - 18 + crouch*0.5f, x - 9 + walk*7, y, 6, 7, dark);
        limb(x + 6, y - 18 + crouch*0.5f, x + 9 - walk*7, y, 6, 7, dark);
        float top = y - 40 + crouch + breathe*0.6f;
        quad(x - 8, y - 14 + crouch*0.4f, x - 15 + lean, top, x + 15 + lean, top, x + 8, y - 14 + crouch*0.4f, ice);
        quad(x - 4 + lean, top + 5, x + lean, top + 1, x + 4 + lean, top + 5, x + lean, top + 18, core);
        for (int i = -1; i <= 1; i += 2) tri(x + i*10 + lean, top + 5, x + i*25 + lean, top - 12, x + i*16 + lean, top + 8, ice);
        float hx = x + lean*1.3f + f*2;
        quad(hx - 7, top - 6, hx, top - 17, hx + 7, top - 6, hx, top + 1, dark);
        for (int i = -1; i <= 1; i++) tri(hx + i*5 - 3, top - 11, hx + i*8, top - 24 + (i?4:0), hx + i*5 + 3, top - 11, core);
        rect(hx + f*2 - 3, top - 8, 7, 2, RGB(150,255,255));
        float ang = mv == M_DASH ? 0.05f : (mv == M_RAIN || mv == M_RING) ? -1.4f : (mv == M_LEAP) ? -1.0f : 0.5f + breathe*0.03f;
        float sx = x + f*12 + lean, sy = top + 10, ex = sx + cosf(ang)*38*f, ey = sy + sinf(ang)*38;
        limb(x + f*5 + lean, top + 8, sx, sy, 6, 4, dark);
        limb(sx, sy, ex, ey, 6, 1, core);
        for (int i = 0; i < 4; i++) {                       /* orbiting shards */
            int a = G.frame + i*16;
            float ox2 = x + wave(a + 16)*28, oy2 = top + 8 + wave(a)*10;
            tri(ox2 - 2, oy2, ox2, oy2 - 6, ox2 + 2, oy2, RGBA(210,240,255,190));
        }
    } break;
    case BOSS_GRAVE: {                                     /* the gravedigger */
        uint32_t coat = C(tell ? RGB(190,210,150) : two ? RGB(80,56,86) : RGB(70,74,60));
        uint32_t bone = C(RGB(220,212,188)), wood = C(RGB(110,86,62));
        float lean = mv == M_DASH && B.t > 30 ? f*9.0f : (mv == M_BOOMER && B.t < 30 ? -f*6.0f : 0);
        limb(x - 5, y - 18 + crouch*0.5f, x - 8 + walk*7, y, 5, 5, C(RGB(38,34,34)));
        limb(x + 5, y - 18 + crouch*0.5f, x + 8 - walk*7, y, 5, 5, C(RGB(38,34,34)));
        float top = y - 40 + crouch + breathe*0.5f;
        quad(x - 15, y - 8 + crouch*0.2f, x - 9 + lean, top, x + 9 + lean, top, x + 15, y - 8 + crouch*0.2f, coat);
        for (int i = 0; i < 4; i++) tri(x - 15 + i*8, y - 9, x - 11 + i*8, y - 1 + wave(G.frame*2 + i*15)*2, x - 7 + i*8, y - 9, coat);
        for (int i = 0; i < 3; i++) rect(x - 6 + lean*0.5f, top + 8 + i*5, 12, 2, bone);
        float hx = x + lean*1.3f + f*3;
        ellipse(hx, top - 5, 7, 8, bone);
        rect(hx + f*2 - 4, top - 7, 3, 3, RGB(30,60,30)); rect(hx + f*2 + 2, top - 7, 3, 3, RGB(30,60,30));
        rect(hx - 14, top - 13, 28, 3, C(RGB(40,36,40))); rect(hx - 7, top - 22, 14, 10, C(RGB(40,36,40)));
        int gone = mv == M_BOOMER && B.t >= 30 && B.t < 106;
        float ang = (mv == M_LOB) ? -1.9f + wave(G.frame*6)*0.5f : (mv == M_BOOMER) ? -2.6f : (mv == M_CHASE || mv == M_SUMMON) ? 1.45f : -1.1f + breathe*0.04f;
        float sx = x + f*9 + lean, sy = top + 11;
        limb(x + f*3 + lean, top + 6, sx, sy, 5, 4, coat);
        if (!gone) {                                        /* the long spade-scythe */
            float cs = cosf(ang)*f, sn = sinf(ang);
            limb(sx - cs*16, sy - sn*16, sx + cs*30, sy + sn*30, 3, 3, wood);
            float tx = sx + cs*30, ty = sy + sn*30;
            quad(tx, ty - 3, tx + f*20, ty + 3, tx + f*16, ty + 12, tx + f*2, ty + 3, C(RGB(190,200,196)));
        }
        ellipse(x - f*16, y - 22 + wave(G.frame*2)*2, 4, 5, RGBA(150,240,150,120));   /* grave lantern */
        rect(x - f*16 - 2, y - 24 + wave(G.frame*2)*2, 4, 5, RGB(200,255,190));
    } break;
    default: {                                             /* the First Ember */
        uint32_t robe = C(tell ? RGB(255,230,150) : two ? RGB(168,36,26) : RGB(84,34,44));
        uint32_t gold = C(RGB(255,196,80));
        float flare = two ? 1.0f : 0.6f;
        for (int i = -3; i <= 3; i++) {                     /* mantle of flame */
            float fl = 10 + wave(G.frame*5 + i*19)*6;
            tri(x + i*7 - 6, y - 16 + crouch, x + i*11 - B.vx*2, y - 44 - fl*flare + crouch + (i*i)*2, x + i*7 + 6, y - 16 + crouch, RGBA(255,100 + (i&1)*70,30,170));
        }
        float top = y - 38 + crouch + breathe;
        tri(x - 17, y - 1, x + f*2, top - 4, x + 17, y - 1, robe);
        quad(x - 4, top + 8, x, top + 3, x + 4, top + 8, x, y - 8, gold);
        float hx = x + f*2;
        ellipse(hx, top - 3, 7, 8, C(RGB(26,16,22)));
        rect(hx + f*2 - 3, top - 5, 3, 2, RGB(255,240,170)); rect(hx + f*2 + 2, top - 5, 3, 2, RGB(255,240,170));
        for (int i = -2; i <= 2; i++) tri(hx + i*4 - 2, top - 9, hx + i*6, top - 20 + (i*i)*2, hx + i*4 + 2, top - 9, gold);
        for (int d = -1; d <= 1; d += 2) {
            int cast = mv == M_RAIN || mv == M_RING || mv == M_BEAM || mv == M_FAN || mv == M_WAVE;
            float ax = x + d*(cast ? 24 : 19), ay = top + (cast ? -6 + wave(G.frame*5)*3 : 18);
            limb(x + d*6, top + 8, ax, ay, 5, 2, robe);
            ellipse(ax, ay, 3 + wave(G.frame*7 + d*9), 4 + wave(G.frame*9), gold);
        }
        if ((mv == M_DASH || mv == M_BLINK || mv == M_BOOMER) && !(mv == M_BOOMER && B.t >= 30)) {
            limb(x + f*14, y - 20, x + f*54, y - 23, 5, 1, C(RGB(255,230,170)));
        }
    } break;
    }
}
