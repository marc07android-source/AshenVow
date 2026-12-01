/* How the eight Act II bosses look. Like boss2_draw, everything is built from
   a handful of flat triangles, and every attack changes the pose. */
#include <math.h>
#include "boss2.h"
#include "paint.h"

#define B (G.b)
#define C(col) (flash ? RGB(255,255,255) : (col))
#define COSW(a) wave((a) + 16)

static void eyes(float x, float y, int gap, int w, int h, uint32_t c) {
    rect(x - gap - w, y, w, h, c); rect(x + gap, y, w, h, c);
}

void boss3_draw(float x, float y, int flash, int tell) {
    const int f = B.face, two = B.phase == 2, mv = B.state == BS_MOVE ? B.move : M_NONE;
    const int dead = B.state == BS_DEAD, down = B.state == BS_STAGGER || dead;
    const float breathe = wave(G.frame) * 1.5f;
    const float walk = (B.vx != 0 && B.y >= FLOOR_Y) ? wave(G.frame * (mv == M_DASH ? 7 : 3)) : 0;
    const int casting = mv == M_SPIRAL || mv == M_CROSS || mv == M_SEEK || mv == M_ORBIT || mv == M_RING ||
                        mv == M_GEYSER || mv == M_PINCER || mv == M_PILLARS || mv == M_BEAM || mv == M_RAIN || mv == M_WAVE;
    float crouch = down ? 12.0f : 0;
    if (mv == M_LEAP && B.step != 1) crouch = B.step == 2 ? clampf((120 - B.t) * 0.5f, 0, 10) : clampf(B.t * 0.45f, 0, 10);
    if (mv == M_BURROW) {
        if (B.step == 0 && B.t <= 20) crouch = B.t * 1.6f;
        if (B.hidden) { ellipse(B.x, FLOOR_Y, 24 + wave(G.frame * 6) * 3, 7, RGB(190,176,170)); return; }
    }
    if (B.hidden) return;
    if (dead) crouch = clampf(B.t * 0.3f, 0, B.h * 0.6f);

    switch (B.kind) {
    case BOSS_INDEX: {                                   /* a keeper made of its own catalogue */
        uint32_t cover = C(tell ? RGB(190,210,255) : two ? RGB(64,52,140) : RGB(92,62,56));
        uint32_t page = C(RGB(232,224,196)), ink = C(RGB(24,26,52)), gold = C(RGB(214,176,90));
        float top = y - 50 + crouch + breathe;
        for (int i = 0; i < 7; i++) {                    /* loose pages circling */
            int a = G.frame * (casting ? 3 : 1) + i * 9;
            float r = casting ? 38.0f : 28.0f;
            float px = x + COSW(a) * r, py = top + 22 + wave(a) * r * 0.55f;
            quad(px - 5, py - 3, px + 4, py - 5, px + 5, py + 3, px - 4, py + 5, fade_to(page, 200));
        }
        tri(x - 17, y - 2, x, top + 6, x + 17, y - 2, ink);
        for (int i = 0; i < 4; i++) {                    /* a stack of books for a body */
            float by = y - 10 - i * 9 + crouch * (i + 1) * 0.25f, w = 17 - i * 1.5f + ((i & 1) ? 2 : 0);
            float sk = (down ? (i - 1.5f) * 5 : wave(G.frame + i * 20) * 1.5f) + walk * i;
            rect(x - w + sk, by, w * 2, 8, cover); rect(x - w + sk + 3, by + 2, w * 2 - 4, 4, page);
            rect(x - w + sk, by, 3, 8, gold);
        }
        float open = casting || mv == M_FAN ? 8.0f : 3.0f;   /* the open volume that is its face */
        quad(x - 18 - open, top - 12, x - 1, top - 6, x - 1, top + 12, x - 18, top + 7, cover);
        quad(x + 1, top - 6, x + 18 + open, top - 12, x + 18, top + 7, x + 1, top + 12, cover);
        quad(x - 15 - open*0.7f, top - 9, x - 1, top - 3, x - 1, top + 8, x - 15, top + 4, page);
        quad(x + 1, top - 3, x + 15 + open*0.7f, top - 9, x + 15, top + 4, x + 1, top + 8, page);
        ellipse(x + f * 3, top + 1, 6, down ? 1.5f : 5, ink);
        ellipse(x + f * 5, top + 1, 2.5f, down ? 1.0f : 2.5f, RGB(130,180,255));
    } break;
    case BOSS_ROC: case BOSS_TYRANT: {                   /* the cliff birds; the Tyrant wears a crown */
        int king = B.kind == BOSS_TYRANT;
        uint32_t plume = C(tell ? RGB(220,255,245) : king ? (two ? RGB(112,40,60) : RGB(58,46,66)) : (two ? RGB(44,108,128) : RGB(96,112,112)));
        uint32_t light = C(king ? RGB(214,160,90) : RGB(196,222,208)), beak = C(RGB(232,190,96)), dark = C(RGB(36,34,44));
        int flying = B.y < FLOOR_Y - 2;
        float cy = y - (king ? 30 : 22) + crouch * 0.6f + breathe * 0.5f;
        float flap = flying ? wave(G.frame * 6) * 18 : (casting || mv == M_BREATH || mv == M_SEEK) ? -18 + wave(G.frame * 4) * 6 : down ? 12.0f : 4 + wave(G.frame) * 2;
        float span = flying || casting ? 48.0f : 30.0f;
        for (int s = -1; s <= 1; s += 2) {               /* two layers of wing */
            tri(x + s*6, cy - 6, x + s*span, cy - 8 + flap, x + s*10, cy + 10, dark);
            tri(x + s*8, cy - 10, x + s*(span - 6), cy - 14 + flap, x + s*16, cy + 2, plume);
            for (int i = 0; i < 3; i++) {
                float t = 0.4f + i * 0.2f;
                tri(x + s*(8 + (span-8)*t), cy - 6 + flap*t, x + s*(14 + (span-8)*t), cy + 10 + flap*t, x + s*(2 + (span-8)*t), cy - 2 + flap*t, i & 1 ? light : plume);
            }
        }
        if (!flying) for (int s = -1; s <= 1; s += 2) {
            limb(x + s*7, cy + 10, x + s*9 + walk*6*s, y - 2, 5, 3, beak);
            tri(x + s*9 + walk*6*s - 6, y, x + s*9 + walk*6*s, y - 6, x + s*9 + walk*6*s + 6, y, dark);
        }
        for (int i = -1; i <= 1; i++) tri(x - f*10, cy + i*5, x - f*38, cy + 8 + i*10 + wave(G.frame*2 + i*11)*3, x - f*8, cy + 8 + i*3, i ? plume : light);
        ellipse(x, cy, 17, 16 + (king ? 4 : 0), plume);
        ellipse(x + f*5, cy + 5, 10, 11, light);
        float nx = x + f * (mv == M_ZIGZAG ? 24.0f : 15.0f), ny = cy - (mv == M_BREATH ? 12 : mv == M_ZIGZAG ? 4 : 18) + (down ? 14 : 0);
        limb(x + f*6, cy - 6, nx, ny, 13, 9, plume);
        ellipse(nx, ny, 9, 8, plume);
        float gape = mv == M_BREATH || B.state == BS_ROAR ? 6.0f : 1.0f;
        tri(nx + f*5, ny - 5, nx + f*23, ny + 2 - gape*0.4f, nx + f*6, ny + 1, beak);
        tri(nx + f*5, ny + 2, nx + f*17, ny + 3 + gape, nx + f*5, ny + 5, beak);
        rect(nx + f*3 - 2, ny - 4, 4, down ? 1 : 3, king ? RGB(255,90,70) : RGB(255,236,140));
        if (king) for (int i = -2; i <= 2; i++) tri(nx + i*4 - 2, ny - 6, nx + i*6 - f*3, ny - 19 + (i*i)*2, nx + i*4 + 2, ny - 6, C(RGB(255,196,80)));
        else tri(nx - f*2, ny - 6, nx - f*18, ny - 14, nx - f*6, ny - 2, light);
    } break;
    case BOSS_ORRERY: {                                  /* a walking model of the heavens */
        uint32_t brass = C(tell ? RGB(255,236,160) : two ? RGB(214,120,50) : RGB(184,142,64));
        uint32_t dark = C(RGB(70,52,36)), pale = C(RGB(246,228,176));
        float cy = y - 30 + crouch * 0.5f + breathe * 0.4f;
        for (int s = -1; s <= 1; s += 2) {               /* three-jointed legs */
            limb(x + s*8, cy + 10, x + s*24, cy + 4 + walk*s*4, 5, 4, dark);
            limb(x + s*24, cy + 4 + walk*s*4, x + s*19 + walk*s*6, y, 4, 1, brass);
        }
        int spin = G.frame * (casting ? 4 : mv == M_DASH ? 6 : 1);
        for (int k = 0; k < 2; k++) {                    /* two tilted rings with planets */
            float rx = k ? 27.0f : 21.0f, ry = k ? 9.0f : 22.0f;
            for (int j = 0; j < 16; j++) {
                int a = j * 4, b = a + 4;
                limb(x + COSW(a)*rx, cy + wave(a)*ry, x + COSW(b)*rx, cy + wave(b)*ry, 2, 2, k ? brass : dark);
            }
            int a = spin * (k ? -1 : 1) + k * 21;
            ellipse(x + COSW(a)*rx, cy + wave(a)*ry, 5, 5, k ? pale : C(RGB(120,206,230)));
        }
        glow(x, cy, 18, 18, RGBA(255,200,90, two ? 150 : 100));
        ellipse(x, cy, 12, 12, brass); ellipse(x, cy, 8, 8, pale);
        int hand = down ? 12 : spin / 2;
        limb(x, cy, x + COSW(hand)*7, cy + wave(hand)*7, 2, 1, dark);
        limb(x, cy, x + COSW(hand*3)*5, cy + wave(hand*3)*5, 2, 1, C(RGB(180,50,40)));
        ellipse(x + f*3, cy - 27, 6, 5, brass); rect(x + f*5 - 3, cy - 29, 7, down ? 1 : 3, RGB(140,236,255));
        limb(x, cy - 22, x, cy - 12, 3, 3, dark);
    } break;
    case BOSS_SALTKING: {                                /* a king kept far too long */
        uint32_t crust = C(tell ? RGB(255,236,226) : two ? RGB(206,134,126) : RGB(186,176,170));
        uint32_t white = C(RGB(240,236,232)), robe = C(RGB(112,66,70)), dark = C(RGB(54,40,46));
        limb(x - 10, y - 18 + crouch*0.5f, x - 13 + walk*6, y, 9, 11, dark);
        limb(x + 10, y - 18 + crouch*0.5f, x + 13 - walk*6, y, 9, 11, dark);
        float top = y - 44 + crouch + breathe*0.5f;
        tri(x - 26, y - 3, x - f*6, top, x + 8, y - 6, robe); tri(x + 26, y - 3, x - f*6, top, x - 8, y - 6, robe);
        quad(x - 15, y - 14 + crouch*0.4f, x - 19, top, x + 19, top, x + 15, y - 14 + crouch*0.4f, crust);
        for (int i = -1; i <= 1; i += 2) {               /* crystal shoulders and heavy fists */
            tri(x + i*12, top + 4, x + i*30, top - 16, x + i*24, top + 6, white);
            tri(x + i*16, top + 6, x + i*34, top - 3, x + i*20, top + 12, crust);
            float lift = (mv == M_GEYSER || mv == M_PINCER) && B.t < 30 ? -30.0f : (mv == M_SUMMON || mv == M_RAIN) ? -22.0f : 0;
            float hx = x + i*25 + (i == f ? f*4 : 0), hy = y - 14 + lift + crouch*0.6f;
            limb(x + i*15, top + 8, hx, hy, 8, 6, crust); ellipse(hx, hy, 8, 8, white);
        }
        for (int i = 0; i < 3; i++) quad(x - 7 + i*5, top + 12 + i*4, x - 4 + i*5, top + 7 + i*4, x - 1 + i*5, top + 12 + i*4, x - 4 + i*5, top + 18 + i*4, white);
        float hx = x + f*3;
        ellipse(hx, top - 5, 10, 10, C(RGB(150,132,120)));
        eyes(hx + f*3, top - 8, 2, 3, down ? 1 : 3, RGB(255,120,100));
        for (int i = 0; i < 5; i++) tri(hx - 10 + i*4, top + 1, hx - 8 + i*4, top + 10 + (i&1)*5, hx - 6 + i*4, top + 1, white);  /* beard */
        rect(hx - 11, top - 16, 22, 5, C(RGB(196,160,80)));
        for (int i = -2; i <= 2; i++) tri(hx + i*5 - 3, top - 15, hx + i*5, top - 27 + (i&1)*5, hx + i*5 + 3, top - 15, white);
    } break;
    case BOSS_TWINS: {                                   /* one dancer, and the other in the glass */
        uint32_t silver = C(tell ? RGB(255,255,255) : two ? RGB(220,150,230) : RGB(166,208,224));
        uint32_t dark = C(RGB(56,50,92)), face = C(RGB(240,250,255));
        for (int twin = 1; twin >= 0; twin--) {
            float tx = twin ? ARENA_W - x : x, ty = y; int tf = twin ? -f : f;
            uint32_t a = twin ? fade_to(silver, 70) : silver, d = twin ? fade_to(dark, 70) : dark, w = twin ? fade_to(face, 80) : face;
            if (twin && fabsf(tx - x) < 40) continue;
            float lean = mv == M_DASH ? (B.t < 30 ? -tf*6.0f : tf*10.0f) : wave(G.frame + twin*32)*2;
            float top = ty - 40 + crouch + breathe;
            limb(tx - 4, ty - 18 + crouch*0.5f, tx - 7 + walk*7, ty, 4, 2, d);
            limb(tx + 4, ty - 18 + crouch*0.5f, tx + 7 - walk*7, ty, 4, 2, d);
            tri(tx - 17 - walk*3, ty - 10, tx + lean, top + 10, tx + 17 + walk*3, ty - 10, a);
            tri(tx - 7, ty - 11, tx + lean, top + 10, tx + 7, ty - 11, d);
            quad(tx - 6 + lean, top + 3, tx + 6 + lean, top + 3, tx + 4, top + 18, tx - 4, top + 18, a);
            float hx = tx + lean*1.4f + tf*2;
            ellipse(hx, top - 4, 6, 8, w);
            rect(hx + tf*2 - 3, top - 6, 2, down ? 1 : 3, d); rect(hx + tf*2 + 2, top - 6, 2, down ? 1 : 3, d);
            tri(hx - 6, top - 9, hx - tf*16, top - 20 + wave(G.frame*2)*3, hx, top - 11, a);
            float ang = casting ? -1.2f + sinf(G.frame*0.15f)*0.4f : mv == M_DASH ? 0.05f : 0.7f;
            for (int s = 1; s >= -1; s -= 2) {           /* a mirrored pair of blades */
                float sx = tx + s*8 + lean, sy = top + 8;
                float ex = sx + cosf(ang)*24*s, ey = sy + sinf(ang)*24;
                limb(tx + s*3 + lean, top + 6, sx, sy, 4, 3, d);
                limb(sx, sy, ex, ey, 5, 1, w);
            }
        }
    } break;
    case BOSS_UNDERVOW: {                                /* everything that was sworn and not kept */
        uint32_t body = C(tell ? RGB(150,100,220) : two ? RGB(52,14,70) : RGB(28,20,48));
        uint32_t edge = C(two ? RGB(236,110,255) : RGB(140,96,210));
        float top = y - 52 + crouch + breathe*1.5f;
        glow(x, y - 30, 56, 48, RGBA(120,60,200, two ? 120 : 80));
        for (int i = 0; i < 7; i++) {                    /* grasping roots */
            float bx = x - 27 + i*9, sw = wave(G.frame*2 + i*13)*6;
            limb(x + (i-3)*4, y - 22 + crouch*0.4f, bx + sw - B.vx*2, y - 1, 9, 2, body);
        }
        quad(x - 20, y - 18 + crouch*0.3f, x - 24, top + 12, x + 24, top + 12, x + 20, y - 18 + crouch*0.3f, body);
        ellipse(x, top + 13, 24, 15, body);
        for (int s = -1; s <= 1; s += 2) {               /* long arms that rise to cast */
            float lift = casting ? -26 + wave(G.frame*4 + s*10)*6 : mv == M_DASH ? 6.0f : wave(G.frame + s*20)*5 + 8;
            float ex = x + s*36, ey = top + 14 + lift;
            limb(x + s*19, top + 14, ex, ey, 9, 5, body);
            for (int j = -1; j <= 1; j++) limb(ex, ey, ex + s*(9 + j*2), ey + 10 + j*6, 3, 1, edge);
            tri(x + s*10, top + 3, x + s*27, top - 18, x + s*19, top + 8, body);
        }
        float hx = x + f*3;
        ellipse(hx, top + 2, 12, 13, C(RGB(220,208,232)));
        ellipse(hx - 4 + f*2, top, 3, down ? 1.0f : 4.5f, RGB(20,8,30)); ellipse(hx + 5 + f*2, top, 3, down ? 1.0f : 4.5f, RGB(20,8,30));
        ellipse(hx + f*2, top + 9, 3, casting || B.state == BS_ROAR ? 5.0f : 1.5f, RGB(20,8,30));
        for (int i = 0; i < 5; i++) {                    /* a broken ring of vows overhead */
            int a = G.frame/2 + i*13;
            float vx = x + COSW(a)*24, vy = top - 18 + wave(a)*6;
            quad(vx - 3, vy, vx, vy - 6, vx + 3, vy, vx, vy + 4, edge);
        }
        if (two) for (int i = -1; i <= 1; i++) ellipse(x + i*9, top + 24 + (i&1)*5, 3, down ? 1.0f : 2.5f, RGB(255,180,255));
    } break;
    default: {                                           /* the Margin Scribe */
        uint32_t robe = C(tell ? RGB(180,206,255) : two ? RGB(40,52,128) : RGB(44,46,78));
        uint32_t page = C(RGB(236,228,200)), nib = C(RGB(220,190,110));
        float lean = walk * 2 + (mv == M_MIRROR ? -f*4.0f : 0);
        float top = y - 36 + crouch + breathe;
        tri(x - 13, y - 1, x + lean, top - 2, x + 13, y - 1, robe);
        for (int i = 0; i < 3; i++) rect(x - 5 + lean*0.4f, top + 12 + i*6, 10, 2, page);
        float hx = x + lean + f*2;
        ellipse(hx, top - 4, 7, 8, page);
        tri(hx - 10, top - 6, hx, top - 22, hx + 10, top - 6, robe);
        rect(hx + f*2 - 2, top - 5, 5, down ? 1 : 2, RGB(40,70,200));
        float ang = casting || mv == M_FAN ? -1.1f + sinf(G.frame*0.3f)*0.5f : 0.35f + breathe*0.04f;
        float sx = x + f*9 + lean, sy = top + 11;
        float ex = sx + cosf(ang)*34*f, ey = sy + sinf(ang)*34;
        limb(x + f*3 + lean, top + 7, sx, sy, 5, 3, robe);
        limb(sx - cosf(ang)*10*f, sy - sinf(ang)*10, ex, ey, 3, 2, page);   /* the great quill */
        tri(ex, ey - 4, ex + cosf(ang)*10*f, ey + sinf(ang)*10, ex, ey + 4, nib);
        for (int i = 0; i < 4; i++) tri(sx - cosf(ang)*(2 + i*3)*f, sy - sinf(ang)*(2 + i*3), sx - f*(10 + i*3), sy - 12 - i*2, sx - cosf(ang)*(8 + i*3)*f, sy - sinf(ang)*(8 + i*3), page);
        for (int i = 0; i < 3; i++) {                    /* drops of ink in its wake */
            float d = (float)((G.frame + i*21) % 40);
            ellipse(x - f*(12 + i*8), y - 26 + d*0.6f, 2, 3, RGBA(60,80,180, 220 - (int)d*5));
        }
    } break;
    }
}
