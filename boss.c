#include <math.h>
#include <string.h>
#include "game.h"
#include "boss2.h"
#include "world.h"

#define B (G.b)
#define P (G.p)

static void bstate(int s) { B.state = s; B.t = 0; B.step = 0; B.move = 0; B.hidden = 0; }
static int  toward(void) { return P.x < B.x ? -1 : 1; }
static void land_fx(void) { G.shake = 10; fx_burst(B.x, FLOOR_Y, 14, 0xff607080u, 3.0f); }

void boss_reset(int kind) {
    memset(&B, 0, sizeof B);
    B.kind = kind; B.x = 500; B.y = FLOOR_Y; B.face = -1; B.phase = 1;
    switch (kind) {
    case BOSS_WARDEN: B.w = 40; B.h = 50; B.hp = 420; break;
    case BOSS_NEEDLE: B.w = 16; B.h = 30; B.hp = 540; break;
    case BOSS_CANTOR: B.w = 28; B.h = 40; B.hp = 700; B.y = 150; break;
    case BOSS_DUMMY:  B.w = 22; B.h = 34; B.hp = 9999; B.x = 420; break;
    default:          boss2_reset(); break;
    }
    B.hpmax = B.hp;
    bstate(kind == BOSS_DUMMY ? BS_IDLE : BS_INTRO);
}

static int poise_limit(void) { return B.kind == BOSS_NEEDLE ? 11 : B.kind == BOSS_CANTOR ? 12 : B.kind >= BOSS_RIME ? 16 : 13; }

/* channel keeps nail, scream, dive and spirit from blocking each other */
int boss_damage(int dmg, int channel, int id, int poise) {
    if (B.state == BS_DEAD || B.state == BS_INTRO || B.state == BS_ROAR || B.hidden) return 0;
    if (B.state == BS_TELEPORT && B.t > 10 && B.t < 34) return 0;
    if (B.hit_id[channel] == id) return 0;
    B.hit_id[channel] = id;
    B.flash = 6;
    fx_burst(B.x, B.y - B.h / 2, 7, 0xff30a0ffu, 3.0f);
    if (B.kind == BOSS_DUMMY) return 1;
    B.hp -= dmg;
    if (B.hp <= 0) {
        B.hp = 0; bstate(BS_DEAD); G.hitstop = 20; G.shake = 30;
        for (int i = 0; i < MAX_HAZ; i++) G.hz[i].type = HZ_NONE;
        fx_burst(B.x, B.y - B.h / 2, 48, 0xff30a0ffu, 5.0f);
        if (G.adventure) world_boss_slain(B.kind);
        return 1;
    }
    if (B.phase == 1 && B.hp <= B.hpmax / 2) {
        B.phase = 2; bstate(BS_ROAR); B.vx = B.vy = 0; B.poise = 0; B.hidden = 0;
        return 1;
    }
    if (B.state != BS_STAGGER && !B.hidden && (B.poise += poise) >= poise_limit()) {
        B.poise = 0; bstate(BS_STAGGER); B.vx = -toward() * 2.0f; B.vy = -2.0f;
        G.hitstop = 14; G.shake = 16;
    }
    return 1;
}

/* weighted-random pick that never repeats the previous attack */
static int pick(const int *list, int n) {
    int s = list[rnd(n)];
    if (s == B.last) s = list[rnd(n)];
    if (s == B.last) for (int i = 0; i < n; i++) if (list[i] != B.last) { s = list[i]; break; }
    B.last = s;
    return s;
}

static int fall_boss(float g) {           /* returns 1 on landing */
    B.vy += g; B.y += B.vy;
    if (B.y >= FLOOR_Y) { int hit = B.vy > 1.0f; B.y = FLOOR_Y; B.vy = 0; return hit; }
    return 0;
}

static void shockwaves(float speed, float height) {
    hz_spawn(HZ_SHOCK, B.x - 20, FLOOR_Y - height/2, -speed, 0, 14, height, 0, 150);
    hz_spawn(HZ_SHOCK, B.x + 20, FLOOR_Y - height/2,  speed, 0, 14, height, 0, 150);
}

/* ---------- 1. The Rust Warden: heavy, readable, punishes greed ---------- */
static void warden(void) {
    int fast = B.phase == 2;
    switch (B.state) {
    case BS_IDLE:
        B.face = toward();
        B.vx = fabsf(P.x - B.x) > 60 ? B.face * (fast ? 1.2f : 0.8f) : 0;
        if (B.t > (fast ? 22 : 40)) {
            static const int a[] = { BS_LEAP, BS_CHARGE, BS_SMASH };
            bstate(pick(a, 3)); B.vx = 0;
        }
        break;
    case BS_LEAP:
        if (B.t == (fast ? 20 : 28)) {
            float air = 52.0f;
            B.vy = -0.30f * air / 2; B.vx = clampf((P.x - B.x) / air, -6.0f, 6.0f); B.step = 1;
        }
        if (B.step == 1 && fall_boss(0.30f)) {
            B.step = 2; B.t = 100; B.vx = 0; land_fx(); shockwaves(fast ? 4.2f : 3.2f, 20);
        }
        if (B.step == 2 && B.t > (fast ? 118 : 132)) bstate(BS_IDLE);
        break;
    case BS_CHARGE:
        if (B.t < (fast ? 24 : 34)) B.face = toward();
        else if (B.step == 0) {
            B.vx = B.face * (fast ? 5.8f : 4.6f);
            if (B.x <= WALL_L + B.w/2 + 1 && B.face < 0) B.step = 1;
            if (B.x >= WALL_R - B.w/2 - 1 && B.face > 0) B.step = 1;
            if (B.step) {
                B.vx = 0; B.t = 200; G.shake = 14;
                if (fast) for (int i = 0; i < 5; i++)
                    hz_spawn(HZ_ROCK, 60.0f + i * 120 + rnd(60), 10, 0, 1.0f, 16, 16, 30 + i * 6, 200);
            }
        } else if (B.t > 236) bstate(BS_IDLE);     /* long recovery: your opening */
        break;
    case BS_SMASH: {
        int wind = fast ? 20 : 30, gap = fast ? 24 : 34;
        int swings = fast ? 3 : 2;
        if (B.t < wind) B.face = toward();
        if (B.t >= wind && (B.t - wind) % gap == 0 && B.step < swings) {
            B.step++;
            B.x += B.face * 14;
            hz_spawn(HZ_BURST, B.x + B.face * 36, FLOOR_Y - 18, 0, 0, 48, 36, 0, 8);
            land_fx();
            if (B.step == swings) shockwaves(3.0f, 14);
        } else if (B.step < swings && B.t > wind && (B.t - wind) % gap == gap/2) B.face = toward();
        if (B.t > wind + gap * swings + 18) bstate(BS_IDLE);
    } break;
    }
    if (B.state != BS_LEAP) { if (B.y < FLOOR_Y) fall_boss(0.3f); }
}

/* ---------- 2. Vesper, the Thread Duelist: fast and precise ---------- */
static void needle(void) {
    int fast = B.phase == 2;
    switch (B.state) {
    case BS_IDLE:
        B.face = toward();
        B.vx = fabsf(P.x - B.x) < 90 ? -B.face * 1.6f : B.face * 1.2f;
        if (B.y < FLOOR_Y) fall_boss(0.3f);
        if (B.t > (fast ? 16 : 30)) {
            static const int a[] = { BS_LUNGE, BS_DIVE, BS_THROW, BS_BURST };
            bstate(pick(a, 4)); B.vx = 0;
        }
        break;
    case BS_LUNGE: {
        int wind = fast ? 20 : 28;
        if (B.t < wind) { B.face = toward(); if (B.y < FLOOR_Y) fall_boss(0.4f); }
        else if (B.t < wind + 18) B.vx = B.face * (fast ? 8.4f : 7.0f);
        else { B.vx *= 0.7f; if (B.t > wind + (fast ? 34 : 46)) {
            if (fast && !rnd(3)) { bstate(BS_DIVE); B.last = BS_DIVE; } else bstate(BS_IDLE);
        } }
    } break;
    case BS_DIVE:
        if (B.t == 12) { B.vy = -7.2f; B.vx = clampf((P.x - B.x) / 34.0f, -4.0f, 4.0f); }
        if (B.step == 0 && B.t > 12) { B.y += B.vy; B.vy += 0.28f;
            if (B.vy >= -0.6f) { B.step = 1; B.t = 100; B.vx = 0; B.vy = 0; } }
        else if (B.step == 1) {                    /* hang and aim */
            B.face = toward();
            if (B.t >= 100 + (fast ? 12 : 20)) {
                float dx = P.x - B.x, dy = FLOOR_Y - B.y, d = sqrtf(dx*dx + dy*dy) + 0.01f;
                B.vx = dx / d * 8.0f; B.vy = dy / d * 8.0f; B.step = 2;
            }
        } else if (B.step == 2) {
            B.y += B.vy;
            if (B.y >= FLOOR_Y) { B.y = FLOOR_Y; B.vx = B.vy = 0; B.step = 3; B.t = 200; land_fx();
                if (fast) shockwaves(3.4f, 12); }
        } else if (B.step == 3 && B.t > 222) bstate(BS_IDLE);
        break;
    case BS_THROW:
        if (B.y < FLOOR_Y) fall_boss(0.4f);
        if (B.t < 24) B.face = toward();
        if (B.t == 24) hz_spawn(HZ_NEEDLE, B.x + B.face * 14, B.y - 16, B.face * 8.0f, 0, 30, 6, 0, 76);
        if (fast && B.t == 52) hz_spawn(HZ_NEEDLE, B.x + B.face * 14, B.y - 44, B.face * 8.0f, 0, 30, 6, 0, 76);
        if (B.t > (fast ? 128 : 102)) bstate(BS_IDLE);
        break;
    case BS_BURST:
        if (B.t == 1) {
            float r = fast ? 108.0f : 90.0f;
            hz_spawn(HZ_BURST, B.x, B.y - 15, 0, 0, r, r, 32, 32 + 34);
        }
        if (B.y < FLOOR_Y) fall_boss(0.4f);
        if (B.t > 88) bstate(BS_IDLE);
        break;
    }
}

/* ---------- 3. The Pale Cantor: ranged patterns, teleports ---------- */
static void cantor(void) {
    int fast = B.phase == 2;
    switch (B.state) {
    case BS_IDLE:
        B.face = toward();
        B.y += sinf(G.frame * 0.06f) * 0.6f;
        B.y += (160 - B.y) * 0.02f;
        B.vx = clampf((P.x - B.x) * 0.006f, -1.0f, 1.0f);
        if (B.t > (fast ? 30 : 52)) {
            static const int a[] = { BS_VOLLEY, BS_PILLARS, BS_TELEPORT, BS_SWOOP };
            bstate(pick(a, 4)); B.vx = 0;
        }
        break;
    case BS_VOLLEY: {
        int n = fast ? 5 : 3;
        if (B.t >= 20 && (B.t - 20) % 16 == 0 && B.step < n) {
            float dx = P.x - B.x, dy = (P.y - 10) - (B.y - 30), d = sqrtf(dx*dx + dy*dy) + 0.01f;
            hz_spawn(HZ_ORB, B.x, B.y - 30, dx/d * 2.6f, dy/d * 2.6f, 14, 14, 0, 210);
            B.step++;
        }
        if (B.t > 20 + 16 * n + 30) bstate(BS_IDLE);
    } break;
    case BS_PILLARS:
        if (B.t == 12) {
            if (!fast || rnd(2)) {                  /* pillars around the player */
                for (int i = -2; i <= 2; i++) {
                    float x = P.x + i * 84.0f;
                    if (x > WALL_L + 10 && x < WALL_R - 10)
                        hz_spawn(HZ_PILLAR, x, FLOOR_Y/2, 0, 0, 30, FLOOR_Y, 46, 46 + 24);
                }
            } else {                                /* sweeping wave */
                int from = rnd(2);
                for (int i = 0; i < 8; i++) {
                    float x = from ? WALL_R - 38 - i * 76.0f : WALL_L + 38 + i * 76.0f;
                    hz_spawn(HZ_PILLAR, x, FLOOR_Y/2, 0, 0, 30, FLOOR_Y, 36 + i * 11, 36 + i * 11 + 18);
                }
            }
        }
        if (B.t > 140) bstate(BS_IDLE);
        break;
    case BS_TELEPORT:
        if (B.t == 22) {
            B.x = clampf(P.x + (rnd(2) ? 120.0f : -120.0f), 60, ARENA_W - 60);
            B.y = 130.0f + rnd(60);
            fx_burst(B.x, B.y - 20, 16, 0xffffd0f0u, 2.0f);
        }
        if (B.t == 46) {
            int n = fast ? 12 : 8;
            for (int i = 0; i < n; i++) {
                float a = 6.2831853f * i / n;
                hz_spawn(HZ_ORB, B.x, B.y - 20, cosf(a) * 2.2f, sinf(a) * 2.2f, 12, 12, 0, 160);
            }
        }
        if (B.t > 80) bstate(BS_IDLE);
        break;
    case BS_SWOOP:
        if (B.step == 0) {                          /* line up high on one side */
            if (B.t == 1) B.tx = P.x < ARENA_W/2 ? WALL_R - 50 : WALL_L + 50;
            B.x += (B.tx - B.x) * 0.12f; B.y += (120 - B.y) * 0.12f; B.face = toward();
            if (B.t > (fast ? 30 : 40)) { B.step = 1; B.t = 100; B.vx = B.face * (fast ? 6.2f : 5.0f); }
        } else {                                    /* U-shaped sweep along the floor */
            float k = (B.t - 100) / (fast ? 82.0f : 102.0f);
            B.y = 120 + sinf(clampf(k, 0, 1) * 3.14159265f) * (FLOOR_Y - 120);
            if (k >= 1) bstate(BS_IDLE);
        }
        break;
    }
}

void boss_update(void) {
    if (B.flash) B.flash--;
    B.t++;
    switch (B.state) {
    case BS_INTRO:
        if (B.t > 70) bstate(BS_IDLE);
        return;
    case BS_DEAD:
        B.vx = 0;
        if (B.y < FLOOR_Y) fall_boss(0.2f);
        if (B.t % 6 == 0 && B.t < 90) { fx_burst(B.x + rnd(30) - 15, B.y - rnd((int)B.h), 6, 0xff30a0ffu, 3.0f); }
        return;
    case BS_STAGGER:
        B.vx *= 0.9f;
        fall_boss(0.25f);
        if (B.t > 140) { bstate(BS_IDLE); if (B.kind == BOSS_CANTOR) B.vy = 0; }
        break;
    case BS_ROAR:
        B.vx = 0;
        if (B.kind != BOSS_CANTOR && B.y < FLOOR_Y) fall_boss(0.3f);
        G.shake = 4;
        if (B.t > 80) bstate(BS_IDLE);
        break;
    default:
        if (B.kind == BOSS_WARDEN) warden();
        else if (B.kind == BOSS_NEEDLE) needle();
        else if (B.kind == BOSS_CANTOR) cantor();
        else if (B.kind != BOSS_DUMMY) boss2_update();
        break;
    }
    B.x += B.vx;
    B.x = clampf(B.x, WALL_L + B.w/2, WALL_R - B.w/2);

    if (B.kind != BOSS_DUMMY && B.state != BS_STAGGER && B.state != BS_ROAR && B.state != BS_DEAD &&
        !(B.state == BS_TELEPORT && B.t > 10 && B.t < 34) && !B.hidden &&
        overlap(P.x-PW/2, P.y-PH, P.x+PW/2, P.y, B.x-B.w/2+3, B.y-B.h+4, B.x+B.w/2-3, B.y-2))
        player_hit(B.x, boss2_heavy() ? 2 : 1);
}
