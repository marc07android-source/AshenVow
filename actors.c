/* Character animation. Everything is posed from game state each frame, so
   there are no sprite sheets to hold in memory. */
#include <math.h>
#include "paint.h"
#include "boss2.h"
#include "scenery.h"

#define DEG 0.0174533f
static float lerp(float a, float b, float k) { return a + (b - a) * clampf(k, 0, 1); }

/* a crescent swept between two angles; 0 = forward, 90 = down */
static void crescent(float x, float y, int face, float a0, float a1, float r, float thick, uint32_t c) {
    float px = 0, py = 0, qx = 0, qy = 0;
    for (int i = 0; i <= 7; i++) {
        float k = i / 7.0f, a = (a0 + (a1 - a0) * k) * DEG;
        float cs = cosf(a) * face, sn = sinf(a);
        float in = r - thick * (0.15f + 0.85f * k);      /* thickest at the leading edge */
        float ax = x + cs * r, ay = y + sn * r, bx = x + cs * in, by = y + sn * in;
        if (i) quad(px, py, ax, ay, bx, by, qx, qy, c);
        px = ax; py = ay; qx = bx; qy = by;
    }
}

static void blade(float x, float y, int face, float ang, float len, uint32_t c) {
    float cs = cosf(ang * DEG) * face, sn = sinf(ang * DEG);
    tri(x - sn * 2, y + cs * 2, x + sn * 2, y - cs * 2, x + cs * len, y + sn * len, c);
}

/* ------------------------------- hero ---------------------------------- */
static void hero_ghost(float x, float y, uint32_t c) {
    tri(x, y - 17, x - 7, y - 1, x + 7, y - 1, c);
    ellipse(x, y - 15, 5, 5, c);
}

static void hero_swing(const Player *p) {
    if (p->slash == SL_NONE || p->slash_t > ATTACK_ACTIVE + 4) return;
    float k = clampf(p->slash_t / 4.0f, 0, 1);
    int fade = p->slash_t < 4 ? 235 : 235 - (p->slash_t - 3) * 26;
    if (fade < 20) return;
    float cx = p->x, cy = p->y - 11, r = 32, from, to;
    if (p->slash == SL_UP)        { from = -165; to = -15; }
    else if (p->slash == SL_DOWN) { from = 10;   to = 170; cy = p->y - 6; r = 30; }
    else if (p->slash == SL_GREAT){ from = -105; to = 80;  r = 54; }
    else if (p->slash_id & 1)     { from = -80;  to = 55; }
    else                          { from = 60;   to = -70; }   /* backhand on every other swing */
    float head = from + (to - from) * k;
    float tail = from + (to - from) * clampf((p->slash_t - 2) / 7.0f, 0, 1);
    crescent(cx, cy, p->face, tail, head, r, p->slash == SL_GREAT ? 20.0f : 11.0f, RGBA(225,245,255,fade));
    crescent(cx, cy, p->face, tail, head, r + 1, 2.5f, RGBA(255,255,255,fade));
    blade(p->x + p->face * 3, p->y - 10, p->face, head, 18, RGB(200,236,255));
}

/* Seen from the side, up on the seat: back against the rail, knees forward,
   feet hanging, the blade propped beside you. Nothing like the standing pose. */
static void hero_seated(const Player *p) {
    float k = clampf(p->t / 14.0f, 0, 1);                 /* hop up onto the seat */
    int f = p->face;
    float x = p->x - f * 3 * k, floor_y = p->y;
    float hip = floor_y - 7 - 6 * k - (k < 1 ? wave((int)(k * 32)) * 6 : 0);
    int asleep = p->t > 150;
    float br = wave(G.frame / (asleep ? 3 : 2)) * (asleep ? 1.4f : 0.8f);
    float slump = asleep ? 3.0f : 0;
    uint32_t cloak = RGB(58,84,118), hood = RGB(86,116,152), leg = RGB(30,34,50), rim = RGB(255,206,140);

    float bx = p->x + f * 26;                             /* the blade, resting against the bench */
    if (k >= 1) {
        limb(bx, floor_y - 1, bx - f * 6, floor_y - 25, 2.5f, 3.5f, RGB(210,236,255));
        limb(bx - f * 9, floor_y - 23, bx - f * 3, floor_y - 26, 2, 2, RGB(180,150,100));
        limb(bx - f * 6, floor_y - 25, bx - f * 8, floor_y - 31, 2.5f, 2.5f, RGB(140,110,80));
    }
    /* scarf draped back over the rail */
    limb(x - f * 1, hip - 13 + slump, x - f * 10, hip - 14, 4, 3.5f, RGB(238,124,58));
    limb(x - f * 10, hip - 14, x - f * 15, hip - 2 + wave(G.frame) * 1.5f, 3.5f, 2, RGB(238,124,58));
    /* legs: thighs along the seat, shins hanging */
    float knee = x + f * 10, swing = asleep ? 0 : wave(G.frame) * 2.0f;
    limb(x - f * 1, hip, knee, hip - 1, 5, 4, leg);
    limb(knee, hip - 1, knee + f * (2 + swing * k), floor_y - (4 - 4 * (1 - k)), 4, 3, leg);
    limb(knee + f * (1 + swing * k), floor_y - 4, knee + f * (6 + swing * k), floor_y - 4, 3, 2.5f, leg);
    /* leaning back */
    float shx = x - f * 5 * k + f * slump, shy = hip - 13 + br * 0.5f + slump * 0.6f;
    quad(shx - 4, shy, shx + 4, shy, x + f * 6, hip + 2, x - f * 8, hip + 2, cloak);
    tri(x - f * 8, hip + 2, x - f * 2, hip + 1, x - f * 9, hip + 8, cloak);
    limb(shx + f * 1, shy + 3, x + f * 7, hip - 3, 3.5f, 2.5f, hood);        /* arm in the lap */
    limb(shx + f * 4, shy + 1, x + f * 6, hip, 1.2f, 1.2f, rim);            /* lamplight on the front */
    float hx = shx + f * (1 + slump), hy = shy - 4 + br * 0.4f + slump;
    ellipse(hx, hy, 6.5f, 6.5f, hood);
    tri(hx - f*3, hy - 5, hx - f*10, hy - 6 + slump, hx - f*5, hy + 1, hood);
    ellipse(hx + f*2, hy + 1 + slump * 0.5f, 3.5f, 4, RGB(14,16,24));
    limb(hx + f * 1, hy - 6, hx + f * 6, hy - 1, 1.2f, 1.2f, rim);
    if (asleep) rect(hx + f*2 - 2, hy + 2, 4, 1, RGB(160,120,80));          /* eyes shut */
    else rect(hx + f*2 - 1, hy + slump * 0.5f, 3, 2, RGB(255,196,100));
    if (k >= 1) for (int i = 0; i < 6; i++) {             /* warmth rising */
        int a = (G.frame / 2 + i * 17) % 60;
        rect(p->x - 18 + i * 7 + wave(a * 2 + i * 9) * 3, floor_y - 8 - a * 0.8f, 2, 2, RGBA(255,214,140, 220 - a * 3));
    }
}

/* the hero drawn large, for the title screen */
static void hero_portrait(float x, float y, float s) {
    uint32_t cloak = RGB(36,52,80), hood = RGB(66,94,130), dark = RGB(12,14,22);
    float w = wave(G.frame / 2), w2 = wave(G.frame / 2 + 20);
    glow(x, y - 20 * s, 34 * s, 34 * s, RGBA(255,170,90,70));
    /* scarf streaming in the wind */
    float px = x - 1 * s, py = y - 15 * s;
    for (int i = 0; i < 6; i++) {
        float nx = px - 5.5f * s, ny = py + wave(G.frame + i * 11) * 1.6f * s + (i > 2 ? 0.8f * s : -0.7f * s);
        limb(px, py, nx, ny, (3.8f - i * 0.5f) * s, (3.3f - i * 0.5f) * s, i & 1 ? RGB(214,100,46) : RGB(240,128,60));
        px = nx; py = ny;
    }
    limb(x - 2 * s, y - 7 * s, x - 4 * s, y, 3 * s, 2.4f * s, dark);
    limb(x + 2 * s, y - 7 * s, x + 5 * s, y, 3 * s, 2.4f * s, dark);
    tri(x, y - 18 * s, x - (10 + w) * s, y - 3 * s, x + 7 * s, y - 4 * s, cloak);
    tri(x - 2 * s, y - 14 * s, x - (13 + w2) * s, y - 1 * s, x - 4 * s, y - 4 * s, cloak);
    limb(x + 1 * s, y - 17 * s, x + 7 * s, y - 4.4f * s, 0.8f * s, 0.8f * s, RGB(255,190,120));
    ellipse(x + 0.5f * s, y - 17 * s, 6.4f * s, 6.4f * s, hood);
    tri(x - 3 * s, y - 22 * s, x - (11 + w) * s, y - (24 + w2) * s, x - 5 * s, y - 17 * s, hood);
    ellipse(x + 2.8f * s, y - 16 * s, 3.6f * s, 4.2f * s, dark);
    glow(x + 3.4f * s, y - 16.4f * s, 4 * s, 3 * s, RGBA(255,190,90,200));
    rect(x + 2.2f * s, y - 17.2f * s, 2.8f * s, 1.5f * s, RGB(255,214,120));
    limb(x + 5 * s, y - 9 * s, x + 19 * s, y - 1 * s, 2.2f * s, 0.2f * s, RGB(214,240,255));
    limb(x + 3.6f * s, y - 12 * s, x + 6.4f * s, y - 7 * s, 1.4f * s, 1.4f * s, RGB(196,164,110));
}

void draw_title_art(void) {
    draw_background();
    ox = oy = 0;
    glow(392, 160, 150, 120, RGBA(255,150,70,90));
    ellipse(392, 152, 54, 54, RGBA(255,196,130,215));
    quad(268, 214, 330, 200, 440, 204, 480, 222, RGB(12,9,13));
    quad(268, 214, 480, 222, 480, 272, 292, 272, RGB(12,9,13));
    limb(268, 214, 330, 200, 2, 2, RGB(190,130,100)); limb(330, 200, 440, 204, 2, 2, RGB(190,130,100));
    hero_portrait(366, 202, 4.6f);
    ctext(29, 6, RGBA(0,0,0,170), "ASHEN VOW");
    ctext(26, 6, RGB(255,236,206), "ASHEN VOW");
    hgrad(80, 78, 160, 2, RGBA(255,160,70,0), RGB(255,160,70)); hgrad(240, 78, 160, 2, RGB(255,160,70), RGBA(255,160,70,0));
}

void draw_player(void) {
    const Player *p = &G.p;
    float x = p->x, y = p->y; int f = p->face;

    for (int i = 0; i < 4; i++)
        if (p->trail_a[i])
            hero_ghost(p->trail_x[i], p->trail_y[i],
                       p->shade ? RGBA(120,70,200, p->trail_a[i] * 13) : RGBA(150,200,255, p->trail_a[i] * 11));

    if (p->state == PS_DEAD) {                        /* the lamp gutters out */
        if (p->t < 50) {
            float s = 1.0f - p->t / 50.0f;
            ellipse(x, y - 14 - p->t * 0.6f, 6 * s, 6 * s, RGB(255,196,100));
            ring(x, y - 12, 8 + p->t * 1.6f, 2, RGBA(255,170,90, 200 - p->t * 4));
            tri(x - 8, y, x + 8, y, x, y - 12 * s, RGBA(46,66,92, (int)(255 * s)));
        }
        return;
    }

    if (p->state == PS_SIT) { hero_seated(p); return; }
    glow(x, y - 12, 30, 28, RGBA(255,170,96,38));        /* the hero carries a little light */

    if (!(p->hurt_inv && (G.frame & 4) && p->state != PS_DIVE && p->state != PS_HURT)) {
        uint32_t cloak = p->state == PS_DASH && p->shade ? RGB(40,20,70) : RGB(46,66,92);
        uint32_t hood  = RGB(70,96,126), leg = RGB(24,28,40);
        int running = p->state == PS_NORMAL && p->ground && p->vx != 0;
        int sliding = p->state == PS_NORMAL && !p->ground && p->wall && p->vy > 0;
        int air = !p->ground && !sliding;
        float crouch = p->land_t * 0.55f, lean = 0, bob = 0, flare = 7, lf = -3, rf = 3, ll = 0, rl = 0, hdy = 0;

        if (running) {
            int step = (int)(p->stride * 2.2f);        /* legs match ground speed */
            float s = wave(step), c = wave(step + 16);
            lf = s * 6; rf = -s * 6; ll = c > 0 ? c * 4 : 0; rl = c < 0 ? -c * 4 : 0;
            bob = fabsf(c) * 1.6f; lean = f * 2.0f;
        } else if (sliding) { lean = -f * 2.0f; lf = f * 4; rf = -f * 1; ll = 3; rl = 6; }
        else if (air) {
            if (p->vy < -1) { lf = -2; rf = 3; ll = 4; rl = 6; flare = 5; }
            else { lf = -5; rf = 4; ll = 2; rl = 1; flare = 7 + clampf(p->vy, 0, 6) * 0.8f; }
            lean = clampf(p->vx * 0.5f, -1.5f, 1.5f);
        } else bob = wave(G.frame) * 0.7f;             /* breathing */

        if (p->state == PS_DASH || p->state == PS_SUPER) { lean = f * 6.0f; crouch = 4; flare = 5; lf = -f*6.0f; rf = -f*2.0f; ll = 5; rl = 3; }
        if (p->state == PS_FOCUS) { crouch = 4; bob = wave(G.frame * 4) * 0.8f; flare = 9; hdy = 1; }
        if (p->state == PS_SUPERCHARGE) { crouch = 5; lean = f * 2.0f + ((G.frame & 2) ? 0.7f : -0.7f); }
        if (p->state == PS_HURT) { lean = -f * 5.0f; flare = 9; ll = 5; rl = 2; }
        if (p->state == PS_SCREAM) { hdy = -2; flare = 10; }
        if (p->state == PS_DIVE) { flare = 4; ll = 6; rl = 6; hdy = p->t < 10 ? 0 : 3; }
        if (p->slash == SL_SIDE && p->slash_t < 8) lean += f * 2.0f;

        /* scarf behind the body */
        for (int i = 0; i < 4; i++)
            limb(p->sc_x[i], p->sc_y[i] + crouch * 0.6f, p->sc_x[i+1], p->sc_y[i+1] + crouch * 0.6f,
                 3.6f - i * 0.8f, 2.8f - i * 0.8f, RGB(232,120,56));

        float hip = y - 7 + crouch * 0.6f;
        limb(x - 2, hip, x + lf, y - ll, 3, 2.5f, leg);
        limb(x + 2, hip, x + rf, y - rl, 3, 2.5f, leg);

        float top = y - 16 + crouch - bob;
        tri(x + lean, top, x - flare, y - 4 + crouch * 0.4f, x + flare, y - 4 + crouch * 0.4f, cloak);
        float hx = x + lean * 1.2f, hy = top + 1 + hdy;
        ellipse(hx, hy, p->turn_t ? 4.5f : 6, 6, hood);
        tri(hx - f*3, hy - 5, hx - f*9, hy - 8 - wave(G.frame * 2), hx - f*5, hy, hood);   /* hood tip */
        ellipse(hx + f*2, hy + 1, 3.5f, 4, RGB(14,16,24));
        if ((G.frame % 200) > 6)
            rect(hx + f*2 - 1, hy, 3, 2, RGB(255,196,100));
        if (sliding) rect(x + p->wall * 4 - 1, top + 3, 3, 4, RGB(200,208,220));    /* claw */

        if (p->airjump == 0 && (p->abil & AB_DJUMP) && !p->ground && p->vy < 1) {
            float flap = wave(G.frame * 8) * 7;
            tri(x-3, y-12, x-19, y-18 - flap, x-8, y-5, RGBA(255,170,90,160));
            tri(x+3, y-12, x+19, y-18 - flap, x+8, y-5, RGBA(255,170,90,160));
        }
    }

    hero_swing(p);
    if (p->state == PS_CYCLONE) {
        float a = (float)((p->t * 34) % 360);
        crescent(x, y - 11, 1, a, a + 140, 35, 12, RGBA(225,245,255,220));
        crescent(x, y - 11, 1, a + 180, a + 320, 35, 12, RGBA(225,245,255,220));
        blade(x, y - 11, 1, a + 140, 22, RGB(255,255,255));
    }
    if (p->state == PS_CAST) ring(x + f * 12, y - 10, 3 + p->t * 1.2f, 2, RGBA(255,220,150, 240 - p->t * 18));
    if (p->state == PS_SCREAM)
        for (int i = -2; i <= 2; i++) {
            float h = 62 - (i*i)*6 + wave(G.frame * 9 + i * 11) * 7;
            tri(x+i*8-5, y-PH, x+i*13 + wave(G.frame*7+i*9)*3, y-PH-h, x+i*8+5, y-PH, RGBA(255,214,150,190));
        }
    if (p->state == PS_DIVE) {
        ellipse(x, y - 10, 13, 17, RGBA(255,200,120,130));
        if (p->t >= 10) tri(x - 9, y - 18, x, y - 56, x + 9, y - 18, RGBA(255,190,110,120));
    }
    if (p->state == PS_FOCUS) {
        ring(x, y - 10, 32 - 22.0f * p->t / FOCUS_F, 2, RGBA(255,235,200,220));
        ellipse(x, y - 1, 8 + p->t * 0.25f, 3, RGBA(255,235,200,90));
    }
    if (p->charge > 8 && p->state == PS_NORMAL) {
        int full = p->charge >= CHARGE_F;
        ring(x, y - 10, full ? 15 + wave(G.frame * 8) * 2 : 30 - p->charge * 0.4f, 1.5f,
             full ? RGB(255,255,255) : RGBA(180,220,255,150));
    }
    if (p->state == PS_SUPERCHARGE)
        for (int i = 0; i < p->charge / 8; i++)
            tri(x - 14 + i*7, y, x - 11 + i*7, y - 8 - ((G.frame+i*3)%7), x - 8 + i*7, y, RGB(120,230,255));
    if (p->state == PS_SUPER) {
        quad(x, y-14, x - f*60, y-11, x - f*60, y-8, x, y-5, RGBA(120,230,255,170));
        quad(x, y-12, x - f*84, y-10, x - f*84, y-9, x, y-8, RGB(230,255,255));
    }
}

/* ------------------------------ bosses --------------------------------- */
#define C(col) (flash ? RGB(255,255,255) : (col))

static void warden(const Boss *b, float x, float y, int flash, int tell) {
    int f = b->face, fast = b->phase == 2;
    float sq = 0, lean = 0, walk = 0;
    if (b->state == BS_STAGGER) sq = lerp(0, 15, b->t / 14.0f);
    if (b->state == BS_LEAP) {
        int wind = fast ? 20 : 28;
        if (b->step == 0) sq = lerp(0, 12, b->t / (float)wind);
        else if (b->step == 1) sq = -4;
        else sq = lerp(11, 0, (b->t - 100) / 16.0f);
    }
    if (b->state == BS_CHARGE) {
        if (b->step == 0) { lean = b->t < (fast ? 24 : 34) ? -f * 5.0f : f * 9.0f; sq = 5; walk = b->vx != 0 ? 7 : 0; }
        else sq = lerp(9, 0, (b->t - 215) / 20.0f);
    }
    if (b->state == BS_IDLE && b->vx != 0) walk = 4;
    if (b->state == BS_IDLE && b->vx == 0) sq = wave(G.frame) * 1.2f;
    if (b->state == BS_ROAR) sq = -3 + ((G.frame & 2) ? 1.5f : -1.5f);
    if (b->state == BS_DEAD) sq = lerp(0, 24, b->t / 80.0f);

    float step = walk != 0 ? wave(G.frame * (walk > 5 ? 6 : 3)) : 0;
    uint32_t dark = C(RGB(70,50,46));
    limb(x - 9, y - 16 + sq*0.5f, x - 11 + step * walk, y - (step > 0 ? step * 4 : 0), 11, 12, dark);
    limb(x + 9, y - 16 + sq*0.5f, x + 11 - step * walk, y - (step < 0 ? -step * 4 : 0), 11, 12, dark);

    uint32_t iron = C(tell ? RGB(214,120,70) : fast ? RGB(158,72,50) : RGB(122,86,70));
    float top = y - 42 + sq;
    quad(x-14, y-12+sq*0.4f, x-22+lean, top, x+22+lean, top, x+14, y-12+sq*0.4f, iron);
    tri(x-22+lean, top, x-27+lean, top-14, x-10+lean, top, iron);
    tri(x+22+lean, top, x+27+lean, top-14, x+10+lean, top, iron);
    ellipse(x+f*4+lean*1.3f, top-2, 11, 10, C(RGB(96,70,62)));
    rect(x+f*4+lean*1.3f-6, top-4, 13, 3, b->state == BS_DEAD ? RGB(60,40,30) : RGB(255,150,40));

    /* maul: angle is keyed to the attack timing so every swing is readable */
    float ang = 20 + wave(G.frame) * 4, len = 30;
    if (b->state == BS_SMASH) {
        int wind = fast ? 20 : 30, gap = fast ? 24 : 34, swings = fast ? 3 : 2;
        if (b->t < wind) ang = lerp(20, -125, b->t / (wind * 0.7f));
        else {
            int s = (b->t - wind) % gap;
            if (b->t >= wind + gap * (swings - 1) || s < 6) ang = 28;
            else ang = lerp(28, -125, (s - 6) / (gap * 0.55f));
            if (b->t < wind + gap * swings && s < 7)
                crescent(x + f*14, top + 14, f, -110, 28, 42, 15, RGBA(255,200,140, 200 - s * 26));
        }
        len = 38;
    } else if (b->state == BS_CHARGE) ang = b->step ? 35 : 165;
    else if (b->state == BS_LEAP) ang = b->step == 2 ? 32 : -110;
    else if (b->state == BS_ROAR) ang = -95;
    else if (b->state == BS_STAGGER || b->state == BS_DEAD) ang = 55;
    float sx = x + f*12 + lean, sy = top + 14;
    float hx = sx + cosf(ang * DEG) * len * f, hy = sy + sinf(ang * DEG) * len;
    if (hy > FLOOR_Y - 8 && b->y >= FLOOR_Y) hy = FLOOR_Y - 8;
    limb(sx, sy, hx, hy, 6, 5, C(RGB(80,66,52)));
    rect(hx-10, hy-9, 20, 18, C(RGB(160,148,136)));
    rect(hx-10, hy-3, 20, 3, C(RGB(110,98,90)));
    limb(x - f*14 + lean, top + 6, sx, sy, 8, 6, iron);        /* arm */
}

static void vesper(const Boss *b, float x, float y, int flash, int tell) {
    int f = b->face, fast = b->phase == 2;
    uint32_t robe = C(tell ? RGB(255,150,170) : fast ? RGB(190,40,74) : RGB(134,34,72));
    uint32_t mask = C(RGB(236,226,214));
    int kneel = b->state == BS_STAGGER || b->state == BS_DEAD;
    int wind = fast ? 20 : 28;
    int thrust = b->state == BS_LUNGE && b->t >= wind && b->t < wind + 18;
    if (thrust)                                                   /* afterimages */
        for (int i = 1; i <= 3; i++)
            tri(x - f*i*16 - 11, y, x - f*i*16 + f*10, y - 24, x - f*i*16 + 11, y, RGBA(190,40,90, 130 - i * 34));
    float lean = thrust ? f * 12.0f : (b->state == BS_LUNGE && b->t < wind) ? -f * 6.0f : b->vx * 1.4f;
    float h = kneel ? 17 : thrust ? 21 : 27 + (b->state == BS_IDLE ? wave(G.frame * 2) : 0);
    if (b->state == BS_IDLE && b->vx != 0 && b->y >= FLOOR_Y) {
        float s = wave(G.frame * 5);
        limb(x, y - 10, x + s * 9, y - (s > 0 ? 3 : 0), 3, 2, RGB(30,14,24));
        limb(x, y - 10, x - s * 9, y - (s < 0 ? 3 : 0), 3, 2, RGB(30,14,24));
    }
    /* cape ribbons */
    for (int i = 0; i < 2; i++) {
        float px = x + lean * 0.6f, py = y - h + 6 + i * 5;
        for (int k = 1; k <= 3; k++) {
            float nx = x - f * (7.0f * k) - b->vx * k * 0.7f;
            float ny = y - h + 6 + i * 5 + k * 3 + wave(G.frame * 3 + k * 12 + i * 20) * 3 - b->vy * k * 0.5f;
            if (ny > y) ny = y;
            limb(px, py, nx, ny, 5.5f - k, 4.5f - k, robe);
            px = nx; py = ny;
        }
    }
    tri(x - 11, y - 1, x + lean, y - h, x + 11, y - 1, robe);
    float hx = x + lean + (kneel ? f * 5.0f : 0), hy = y - h - 1 + (kneel ? 3 : 0);
    ellipse(hx, hy, 6, 7, mask);
    tri(hx - 5, hy - 4, hx - f*15, hy - 14 - wave(G.frame * 3), hx, hy - 7, robe);
    rect(hx + f - 1, hy - 2, 3, 4, b->state == BS_DEAD ? mask : RGB(20,10,20));
    if (b->state == BS_THROW && b->t >= 24 && b->t < (fast ? 100 : 76)) return;   /* needle is in the air */
    float ang = 12 + wave(G.frame) * 5;
    if (b->state == BS_LUNGE) ang = b->t < wind ? lerp(12, 175, b->t / 10.0f) : 0;
    if (b->state == BS_THROW) ang = b->t < 24 ? lerp(12, -150, b->t / 20.0f) : 0;
    if (b->state == BS_BURST) ang = (float)((b->t * (b->t > 32 && b->t < 66 ? 40 : 9)) % 360);
    if (b->state == BS_DIVE) ang = b->step == 2 ? atan2f(b->vy, fabsf(b->vx)) / DEG : b->step == 1 ? 50 : -60;
    if (kneel) ang = 70;
    float ax = x + lean + f * 5, ay = y - h * 0.55f;
    if (b->state == BS_LUNGE && b->t < wind) ax -= f * 10;
    limb(x + lean * 0.5f, y - h + 8, ax, ay, 3, 3, robe);
    blade(ax, ay, f, ang, thrust ? 40.0f : 31.0f, C(RGB(215,225,235)));
    if (thrust) crescent(ax + f * 8, ay, f, -35, 35, 36, 6, RGBA(255,200,215,190));
}

static void cantor(const Boss *b, float x, float y, int flash, int tell) {
    uint32_t veil = C(tell ? RGB(255,214,240) : b->phase == 2 ? RGB(178,120,220) : RGB(132,118,196));
    float s = 1.0f;                                       /* folds away to teleport */
    if (b->state == BS_TELEPORT && b->t <= 10) s = 1.0f - b->t / 11.0f;
    if (b->state == BS_TELEPORT && b->t >= 34 && b->t < 44) s = (b->t - 33) / 11.0f;
    if (b->state == BS_DEAD) s = 1.0f - clampf(b->t / 95.0f, 0, 1);
    int casting = b->state == BS_VOLLEY || b->state == BS_PILLARS || b->state == BS_ROAR;
    for (int i = -2; i <= 2; i++) {                       /* trailing tendrils */
        float bx = x + i * 6 * s, sway = wave(G.frame * 2 + i * 13) * 5 - b->vx * 3;
        limb(bx, y - 16, bx + sway * 0.5f + i * 2, y - 4, 6 * s, 4 * s, veil);
        limb(bx + sway * 0.5f + i * 2, y - 4, bx + sway + i * 4, y + 8 - (i*i), 4 * s, 1, veil);
    }
    tri(x - 15*s, y - 14, x, y - 30 - 8*s, x + 15*s, y - 14, veil);
    for (int d = -1; d <= 1; d += 2) {                    /* sleeves and hands */
        float lift = casting ? -20 - wave(G.frame * 4) * 3 : wave(G.frame + (d > 0 ? 32 : 0)) * 4;
        float hx = x + d * (casting ? 22 : 25) * s, hy = y - 18 + lift;
        limb(x + d * 5 * s, y - 24, hx, hy, 8 * s, 3 * s, veil);
        ellipse(hx, hy, 3 * s, 3 * s, C(RGB(232,230,242)));
        if (casting) ring(hx, hy, 6 + wave(G.frame * 6) * 2, 1.5f, RGBA(255,200,255,190));
    }
    float head = y - 31 + wave(G.frame + 10) * 1.5f + (b->state == BS_STAGGER ? 8 : 0);
    ellipse(x, head, 10*s, 11*s, C(RGB(232,230,242)));
    rect(x - 6*s, head - 3, 4*s, b->state == BS_STAGGER ? 1 : 3, RGB(30,10,50));
    rect(x + 2*s, head - 3, 4*s, b->state == BS_STAGGER ? 1 : 3, RGB(30,10,50));
    float mouth = casting ? 4 + wave(G.frame * 7) * 1.5f : 1.5f;
    ellipse(x, head + 5, 2*s, mouth*s, RGB(30,10,50));
    float halo_y = head - 15 + (b->state == BS_STAGGER ? 6 : 0);
    ring(x, halo_y, 9*s, 2, C(RGB(255,220,130)));
    for (int i = 0; i < 4; i++) {                         /* orbiting notes */
        int a = G.frame * (casting ? 3 : 1) + i * 16;
        rect(x + wave(a + 16) * 19 * s - 1, halo_y + wave(a) * 6 - 1, 3, 3, RGB(255,230,160));
    }
}

void draw_boss(void) {
    const Boss *b = &G.b;
    if (b->kind == BOSS_NONE || (b->state == BS_DEAD && b->t > 95)) return;
    if (G.adventure && !G.fighting && b->state == BS_INTRO) return;     /* not here yet */
    if (b->state == BS_TELEPORT && b->t > 10 && b->t < 34) return;
    float x = b->x, y = b->y;
    if (b->state == BS_STAGGER && b->t < 20) x += (b->t & 2) ? 2 : -2;
    if (b->state == BS_DEAD) x += (G.frame & 2) ? 1.5f : -1.5f;
    int flash = b->flash > 3;
    int tell = b->state >= BS_LEAP && b->state != BS_ROAR && b->t < 26 && (b->t & 4);

    if (b->state == BS_INTRO && b->t < 40 && b->kind != BOSS_DUMMY)       /* arrival */
        ring(x, y - b->h / 2, 80 - b->t * 1.8f, 3, RGBA(255,230,200, b->t * 5));

    if (b->kind == BOSS_WARDEN) warden(b, x, y, flash, tell);
    else if (b->kind == BOSS_NEEDLE) vesper(b, x, y, flash, tell);
    else if (b->kind == BOSS_CANTOR) cantor(b, x, y, flash, tell);
    else if (b->kind != BOSS_DUMMY) boss2_draw(x, y, flash, b->state == BS_MOVE && b->t < 24 && (b->t & 4));
    else {                                               /* training dummy swings when hit */
        float sw = wave(G.frame * 6) * b->flash * 1.5f;
        limb(x, y, x + sw * 0.5f, y - 14, 4, 4, RGB(104,82,60));
        ellipse(x + sw, y - 24, 11, 12, C(RGB(172,140,98)));
        ring(x + sw, y - 24, 6, 2, C(RGB(110,60,50)));
    }
    if (b->state == BS_DEAD)
        for (int i = 0; i < 5; i++) {
            float r = (float)((b->t * 3 + i * 23) % 90);
            ring(x, y - b->h / 2, r, 1.5f, RGBA(255,200,140, 180 - (int)r * 2));
        }
    if (b->state == BS_ROAR)
        ring(x, y - b->h / 2, (float)((b->t * 5) % 100), 2, RGBA(255,255,255,120));
    if (b->state == BS_STAGGER)
        for (int i = 0; i < 3; i++) {
            int k = G.frame * 2 + i * 21;
            rect(b->x + wave(k + 16)*18 - 2, b->y - b->h - 8 + wave(k)*5, 4, 4, RGB(255,230,120));
        }
}

