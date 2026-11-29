/* Ordinary enemies: 13 behaviours, 36 species (four per biome, in biome order).
   A species is just data, so it costs a few bytes. */
#include <math.h>
#include <string.h>
#include "foes.h"
#include "level.h"
#include "relics.h"
#include "paint.h"

#define P (G.p)
#define C3(r,g,b) RGB(r,g,b)

const Species SPECIES[SPECIES_COUNT] = {
 /* Ashfall Outskirts */
 { "ASH CRAWLER",   FB_WALKER,  SH_BEETLE, 24, ST_EMBER,  C3(94,78,96),   C3(150,126,140) },
 { "RUST HUSK",     FB_CHARGER, SH_HUSK,   32, ST_EMBER,  C3(122,84,66),  C3(196,128,76) },
 { "SOOT MOTH",     FB_FLYER,   SH_WING,   18, ST_EMBER,  C3(76,72,82),   C3(176,164,170) },
 { "CINDER TICK",   FB_HOPPER,  SH_BLOB,   20, ST_EMBER,  C3(110,56,44),  C3(255,140,60) },
 /* Cinder Foundry */
 { "SLAG BEETLE",   FB_BURSTER, SH_BEETLE, 34, ST_SLAG,   C3(104,50,36),  C3(255,160,40) },
 { "TONG GUARD",    FB_GUARD,   SH_HUSK,   46, ST_SLAG,   C3(86,76,78),   C3(214,150,90) },
 { "BELLOWS BAT",   FB_BOMBER,  SH_WING,   28, ST_SLAG,   C3(110,62,48),  C3(236,128,62) },
 { "CRUCIBLE POT",  FB_LOBBER,  SH_BLOB,   40, ST_SLAG,   C3(80,66,70),   C3(255,184,60) },
 /* Threadbare Gallery */
 { "MANNEQUIN",     FB_CHARGER, SH_HUSK,   44, ST_THREAD, C3(182,166,150),C3(176,46,84) },
 { "PIN CUSHION",   FB_RINGER,  SH_BLOB,   40, ST_THREAD, C3(150,46,76),  C3(228,228,236) },
 { "SILK WISP",     FB_FLYER,   SH_WISP,   26, ST_THREAD, C3(220,200,210),C3(214,70,110) },
 { "SHEAR WING",    FB_DIVER,   SH_WING,   32, ST_THREAD, C3(96,52,74),   C3(214,222,230) },
 /* Drowned Cistern */
 { "DRIP SLUG",     FB_WALKER,  SH_BLOB,   48, ST_BRINE,  C3(52,110,110), C3(150,226,210) },
 { "REED SPITTER",  FB_SHOOTER, SH_PLANT,  44, ST_BRINE,  C3(58,98,70),   C3(130,214,196) },
 { "BOG GNAT",      FB_DIVER,   SH_WING,   34, ST_BRINE,  C3(60,92,100),  C3(176,236,224) },
 { "SILT TOAD",     FB_HOPPER,  SH_BEETLE, 52, ST_BRINE,  C3(78,100,68),  C3(180,206,120) },
 /* Fungal Hollow */
 { "CAPLING",       FB_BURSTER, SH_BLOB,   46, ST_SPORE,  C3(150,92,120), C3(206,236,120) },
 { "SNARE ROOT",    FB_ERUPTER, SH_PLANT,  52, ST_SPORE,  C3(92,80,56),   C3(188,224,96) },
 { "PUFF BULB",     FB_RINGER,  SH_PLANT,  50, ST_SPORE,  C3(120,86,130), C3(222,244,150) },
 { "SPORE DRIFTER", FB_BOMBER,  SH_WISP,   38, ST_SPORE,  C3(132,162,84), C3(232,250,160) },
 /* Glass Peaks */
 { "RIME HOPPER",   FB_HOPPER,  SH_BEETLE, 56, ST_FROST,  C3(110,150,186),C3(220,242,255) },
 { "GLASS SENTRY",  FB_SHOOTER, SH_SHARD,  58, ST_FROST,  C3(104,164,204),C3(232,250,255) },
 { "FROST KITE",    FB_DIVER,   SH_WING,   42, ST_FROST,  C3(90,126,170), C3(196,232,255) },
 { "ICE BULWARK",   FB_GUARD,   SH_SHARD,  72, ST_FROST,  C3(74,110,150), C3(176,220,248) },
 /* Bone Orchard */
 { "BONE PICKER",   FB_CHARGER, SH_SKULL,  60, ST_BONE,   C3(206,198,172),C3(120,150,90) },
 { "GRAVE ARM",     FB_ERUPTER, SH_PLANT,  58, ST_BONE,   C3(190,182,158),C3(110,140,84) },
 { "CROW SKULL",    FB_BLINKER, SH_SKULL,  44, ST_BONE,   C3(222,214,190),C3(80,60,90) },
 { "RIB THROWER",   FB_LOBBER,  SH_HUSK,   62, ST_BONE,   C3(150,142,120),C3(230,222,196) },
 /* Pale Choir */
 { "HUSH ACOLYTE",  FB_GUARD,   SH_HUSK,   76, ST_CHOIR,  C3(112,98,170), C3(255,222,140) },
 { "HYMN WISP",     FB_BLINKER, SH_WISP,   46, ST_CHOIR,  C3(190,160,230),C3(255,240,255) },
 { "BELL SKULL",    FB_RINGER,  SH_SKULL,  64, ST_CHOIR,  C3(214,206,226),C3(220,180,90) },
 { "PALE SERAPH",   FB_DIVER,   SH_WING,   52, ST_CHOIR,  C3(150,136,200),C3(244,240,255) },
 /* Hollow Throne */
 { "CROWN GUARD",   FB_GUARD,   SH_HUSK,   90, ST_THRONE, C3(70,52,60),   C3(255,196,80) },
 { "EMBER HOUND",   FB_CHARGER, SH_BEETLE, 76, ST_THRONE, C3(110,34,34),  C3(255,140,50) },
 { "CROWN WISP",    FB_BLINKER, SH_WISP,   56, ST_THRONE, C3(236,140,60), C3(255,236,180) },
 { "PYRE PRIEST",   FB_LOBBER,  SH_HUSK,   74, ST_THRONE, C3(96,40,52),   C3(255,168,60) },
};

int beh_flies(int b) { return b == FB_FLYER || b == FB_DIVER || b == FB_BOMBER || b == FB_BLINKER; }

void foe_spawn(Foe *f, int sp, float x, float y) {
    memset(f, 0, sizeof *f);
    f->type = sp + 1; f->hp = SPECIES[sp].hp;
    f->x = f->home_x = x; f->y = f->home_y = y;
    f->face = x < G.room_w / 2 ? 1 : -1;
    f->cool = 50 + rnd(60);
}

static int solid_at(float x, float y) {
    for (int i = 0; i < level_count; i++)
        if (x > level[i].x0 && x < level[i].x1 && y > level[i].y0 && y < level[i].y1) return 1;
    return 0;
}
static int spike_at(float x, float y) {
    for (int i = 0; i < spike_count; i++)
        if (x > spikes[i].x0 && x < spikes[i].x1 && y > spikes[i].y0 - 40 && y < spikes[i].y1) return 1;
    return 0;
}
static int footing(float x, float y) { return solid_at(x, y + 4) && !spike_at(x, y); }

static Hazard *shot(int type, int style, float x, float y, float vx, float vy, float sz, int warn, int life) {
    Hazard *h = hz_spawn(type, x, y, vx, vy, sz, sz, warn, life);
    if (h) h->style = style;
    return h;
}
static void aim(const Foe *f, int style, float speed, float spread) {
    float dx = P.x - f->x, dy = (P.y - 10) - (f->y - 10), d = sqrtf(dx*dx + dy*dy) + 0.01f;
    float vx = dx / d * speed, vy = dy / d * speed;
    shot(HZ_BOLT, style, f->x, f->y - 12, vx - vy * spread, vy + vx * spread, 9, 0, 150);
}
static void ring_shot(const Foe *f, int style, int n, float speed, int type, int life) {
    for (int i = 0; i < n; i++) {
        float a = 6.2831853f * i / n + 0.3f;
        shot(type, style, f->x, f->y - 10, cosf(a) * speed, sinf(a) * speed, 9, 0, life);
    }
}

int foes_hit(float x0, float y0, float x1, float y1, int dmg, int channel, int id) {
    int hits = 0;
    for (int i = 0; i < MAX_FOE; i++) {
        Foe *f = &G.foe[i];
        if (!f->type || f->dying || f->hit_id[channel] == id) continue;
        if (!overlap(x0,y0,x1,y1, f->x - 11, f->y - 18, f->x + 11, f->y)) continue;
        const Species *s = &SPECIES[f->type - 1];
        f->hit_id[channel] = id;
        /* shields stop level swings from the front: pogo, get behind, or cast */
        if (s->beh == FB_GUARD && channel == 0 && f->state != 2 && (P.x - f->x) * f->face > 0 &&
            (P.slash == SL_SIDE || P.slash == SL_NONE)) {
            fx_burst(f->x + f->face * 10, f->y - 10, 6, 0xffe8f8ffu, 2.5f);
            P.vx = -P.face * 3.4f; P.walllock = 7; G.hitstop = 3;
            continue;
        }
        f->flash = 7; f->hp -= dmg; hits++;
        f->vx = f->x < P.x ? -3.0f : 3.0f;
        fx_burst(f->x, f->y - 8, 6, 0xff30a0ffu, 2.5f);
        if (f->hp <= 0) {
            f->dying = 24; f->vy = -3.0f;
            if (G.adventure && f->slot) {           /* stays dead until you rest */
                G.save.slain[G.room] |= (uint8_t)(1u << (f->slot - 1)); G.save_dirty = 1;
            }
            fx_burst(f->x, f->y - 8, 12, s->body, 3.0f);
            give_cinders(3 + s->hp / 5, f->x, f->y - 8);
            if (s->beh == FB_BURSTER) ring_shot(f, s->style, 6, 1.6f, HZ_DRIFT, 70);
        }
    }
    return hits;
}

static void walk(Foe *f, float speed) {
    float ahead = f->x + f->face * 12.0f;
    if (solid_at(ahead, f->y - 6) || !footing(ahead, f->y)) f->face = -f->face;
    else f->x += f->face * speed;
}

static void fall(Foe *f) {                  /* for hoppers: gravity and landing */
    f->vy += 0.28f;
    float ny = f->y + f->vy;
    if (f->vy > 0 && solid_at(f->x, ny)) {
        while (!solid_at(f->x, f->y + 1)) f->y += 1.0f;
        f->vy = 0; f->vx = 0; f->state = 0; f->t = 0;
    } else f->y = ny;
}

void foes_update(void) {
    for (int i = 0; i < MAX_FOE; i++) {
        Foe *f = &G.foe[i];
        if (!f->type) continue;
        const Species *s = &SPECIES[f->type - 1];
        if (f->flash) f->flash--;
        if (f->dying) {
            f->x += f->vx; f->y += f->vy; f->vy += 0.3f; f->vx *= 0.95f;
            if (!--f->dying) f->type = 0;
            continue;
        }
        float dx = P.x - f->x, dy = P.y - f->y;
        float adx = fabsf(dx), ady = fabsf(dy);
        int aware = adx < 250 && ady < 130 && P.hp > 0;
        int flies = beh_flies(s->beh);
        f->t++;
        if (f->cool) f->cool--;

        if (!flies && s->beh != FB_HOPPER && fabsf(f->vx) > 0.2f) {   /* knockback, never off ledges */
            float nx = f->x + f->vx;
            if (!solid_at(nx + (f->vx > 0 ? 10 : -10), f->y - 6) && footing(nx, f->y)) f->x = nx;
            f->vx *= 0.8f;
        }

        switch (s->beh) {
        case FB_WALKER: case FB_BURSTER:
            walk(f, s->beh == FB_BURSTER ? 0.9f : 0.6f);
            break;
        case FB_CHARGER:                       /* 0 patrol, 1 wind-up, 2 rush, 3 rest */
            if (f->state == 0) {
                walk(f, 0.6f);
                if (aware && adx < 150 && ady < 24 && !f->cool) { f->state = 1; f->t = 0; f->face = dx < 0 ? -1 : 1; }
            } else if (f->state == 1) { if (f->t > 26) { f->state = 2; f->t = 0; } }
            else if (f->state == 2) {
                float ahead = f->x + f->face * 14.0f;
                if (f->t > 46 || solid_at(ahead, f->y - 6) || !footing(ahead, f->y)) { f->state = 3; f->t = 0; }
                else f->x += f->face * 3.6f;
            } else if (f->t > 34) { f->state = 0; f->cool = 40; }
            break;
        case FB_GUARD:                         /* faces you slowly, then thrusts and is open */
            if (f->state == 0) {
                if (aware) { if (f->t % 28 == 0) f->face = dx < 0 ? -1 : 1;
                    if (adx > 40 && ady < 30) { float a = f->x + f->face * 12; if (footing(a, f->y) && !solid_at(a, f->y - 6)) f->x += f->face * 0.5f; }
                    if (adx < 48 && ady < 24 && !f->cool) { f->state = 1; f->t = 0; } }
                else walk(f, 0.5f);
            } else if (f->state == 1) { if (f->t > 24) { f->state = 2; f->t = 0;
                    Hazard *h = hz_spawn(HZ_BURST, f->x + f->face * 22, f->y - 10, 0, 0, 30, 18, 0, 9);
                    if (h) h->style = s->style; } }
            else if (f->t > 48) { f->state = 0; f->cool = 50; }
            break;
        case FB_HOPPER:
            if (f->state == 0) {
                if (f->t > 38 && aware) {
                    f->face = dx < 0 ? -1 : 1; f->state = 1; f->t = 0;
                    float land = clampf(f->x + clampf(dx, -90, 90), 30, (float)G.room_w - 30);
                    if (!footing(land, f->y)) land = f->x;          /* never hop into pits */
                    f->vy = -5.2f; f->vx = (land - f->x) / 37.0f;
                }
            } else {
                float nx = f->x + f->vx;
                if (!solid_at(nx + (f->vx > 0 ? 9 : -9), f->y - 8)) f->x = nx;
                fall(f);
                if (f->state == 0) fx_burst(f->x, f->y, 4, s->trim, 1.2f);
            }
            break;
        case FB_SHOOTER:
            if (aware) f->face = dx < 0 ? -1 : 1;
            if (f->state == 0 && aware && !f->cool) { f->state = 1; f->t = 0; }
            if (f->state == 1 && f->t > 30) {
                aim(f, s->style, 3.0f, 0);
                if (s->hp > 55) { aim(f, s->style, 2.8f, 0.25f); aim(f, s->style, 2.8f, -0.25f); }
                f->state = 0; f->cool = 100;
            }
            break;
        case FB_LOBBER:
            if (aware) f->face = dx < 0 ? -1 : 1;
            if (f->state == 0 && aware && !f->cool) { f->state = 1; f->t = 0; }
            if (f->state == 1 && f->t > 30) {
                shot(HZ_LOB, s->style, f->x, f->y - 20, clampf(dx / 48.0f, -3.6f, 3.6f), -4.3f, 11, 0, 150);
                if (s->hp > 55) shot(HZ_LOB, s->style, f->x, f->y - 20, clampf(dx / 62.0f, -3.0f, 3.0f), -5.2f, 11, 0, 150);
                f->state = 0; f->cool = 110;
            }
            break;
        case FB_RINGER:
            if (f->state == 0) { if (s->shape == SH_BLOB) walk(f, 0.35f);
                if (aware && adx < 110 && !f->cool) { f->state = 1; f->t = 0; } }
            else if (f->t > 34) { ring_shot(f, s->style, s->hp > 55 ? 8 : 6, 2.1f, HZ_BOLT, 80); f->state = 0; f->cool = 120; }
            break;
        case FB_ERUPTER:                       /* rooted: strikes up from under your feet */
            if (f->state == 0 && aware && adx < 200 && !f->cool) {
                f->state = 1; f->t = 0;
                Hazard *h = hz_spawn(HZ_ERUPT, P.x, P.y - 22, 0, 0, 18, 44, 36, 36 + 18);
                if (h) h->style = s->style;
            } else if (f->state == 1 && f->t > 60) { f->state = 0; f->cool = 70; }
            break;
        case FB_FLYER: {
            float tx = f->home_x, ty = f->home_y;
            if (aware && adx < 160) { tx = P.x; ty = P.y - 6; }
            f->vx = clampf(f->vx * 0.97f + (tx > f->x ? 0.05f : -0.05f), -3.0f, 3.0f);
            f->vy = clampf(f->vy * 0.95f + (ty > f->y ? 0.05f : -0.05f), -2.0f, 2.0f);
            f->x += f->vx; f->y += f->vy;
            f->face = dx < 0 ? -1 : 1;
        } break;
        case FB_DIVER:                         /* 0 hover, 1 aim, 2 swoop, 3 climb back */
            f->face = dx < 0 ? -1 : 1;
            if (f->state == 0) {
                f->x += clampf((f->home_x + (aware ? clampf(P.x - f->home_x, -90, 90) : 0) - f->x) * 0.03f, -1.6f, 1.6f);
                f->y += (f->home_y + wave(G.frame + i * 17) * 6 - f->y) * 0.05f;
                if (aware && adx < 140 && !f->cool) { f->state = 1; f->t = 0; }
            } else if (f->state == 1) {
                if (f->t > 24) { float ax = P.x - f->x, ay = P.y - 4 - f->y, d = sqrtf(ax*ax + ay*ay) + 0.01f;
                    f->vx = ax / d * 5.0f; f->vy = ay / d * 5.0f; f->state = 2; f->t = 0; }
            } else if (f->state == 2) {
                f->x += f->vx; f->y += f->vy;
                if (f->t > 34 || solid_at(f->x, f->y + 2)) { f->state = 3; f->t = 0; }
            } else {
                f->x += (f->home_x - f->x) * 0.025f; f->y += (f->home_y - f->y) * 0.05f;
                if (f->t > 70) { f->state = 0; f->cool = 40; }
            }
            break;
        case FB_BOMBER:
            if (solid_at(f->x + f->face * 14, f->y - 7) || fabsf(f->x - f->home_x) > 130) f->face = f->x > f->home_x ? -1 : 1;
            f->x += f->face * 1.1f; f->y = f->home_y + wave(G.frame + i * 23) * 7;
            if (aware && adx < 60 && !f->cool) {
                shot(s->shape == SH_WISP ? HZ_DRIFT : HZ_LOB, s->style, f->x, f->y, 0, s->shape == SH_WISP ? 0.8f : 0.5f, 11, 0, 130);
                f->cool = 70;
            }
            break;
        case FB_BLINKER:
            f->face = dx < 0 ? -1 : 1;
            f->y += wave(G.frame + i * 11) * 0.4f;
            if (f->state == 0 && aware && !f->cool) { f->state = 1; f->t = 0; }
            if (f->state == 1) {
                if (f->t == 20) {                       /* reappear beside you */
                    fx_burst(f->x, f->y - 8, 10, s->trim, 2.0f);
                    f->x = clampf(P.x + (rnd(2) ? 90.0f : -90.0f), 30, (float)G.room_w - 30);
                    f->y = clampf(P.y - 30 - rnd(40), 40, (float)G.room_h - 56);
                    fx_burst(f->x, f->y - 8, 10, s->trim, 2.0f);
                }
                if (f->t == 52) aim(f, s->style, 3.1f, 0);
                if (f->t > 70) { f->state = 0; f->cool = 90; }
            }
            break;
        }
        f->x = clampf(f->x, 22, (float)G.room_w - 22);
        if (flies) f->y = clampf(f->y, 20, (float)G.room_h - 40);

        if (P.hp > 0 && !(s->beh == FB_BLINKER && f->state == 1 && f->t > 14 && f->t < 30) &&
            overlap(P.x-PW/2, P.y-PH, P.x+PW/2, P.y, f->x-8, f->y-13, f->x+8, f->y-1))
            player_hurt(f->x);
    }
}

/* ------------------------------- art ----------------------------------- */
#define F(col) (flash ? RGB(255,255,255) : (col))
void draw_foes(void) {
    for (int i = 0; i < MAX_FOE; i++) {
        const Foe *e = &G.foe[i];
        if (!e->type) continue;
        if (e->x < G.cam - 28 || e->x > G.cam + SCREEN_W + 28 || e->y < G.camy - 10 || e->y > G.camy + SCREEN_H + 30) continue;
        const Species *s = &SPECIES[e->type - 1];
        int flash = e->flash > 3;
        float x = e->x, y = e->y; int f = e->face;
        float k = e->dying ? e->dying / 24.0f : 1.0f;
        int wind = e->state == 1 && !beh_flies(s->beh) ? (s->beh != FB_HOPPER) : (e->state == 1 && s->beh != FB_FLYER);
        if (wind && !e->dying) {                     /* every attack is announced */
            x += (G.frame & 2) ? 1 : -1;
            ring(e->x, e->y - 9, 16 - (e->t % 10) * 0.6f, 1.5f, RGBA(255,230,160,170));
        }
        uint32_t body = F(s->body), trim = F(s->trim), eye = RGB(255,236,140);
        int moving = !(s->beh == FB_SHOOTER || s->beh == FB_ERUPTER || s->beh == FB_LOBBER);
        float anim = moving ? wave(G.frame * (e->state == 2 ? 9 : 5) + i * 9) : 0;
        switch (s->shape) {
        case SH_BEETLE: {
            float air = (s->beh == FB_HOPPER && e->state == 1) ? 3.0f : 0;
            for (int j = -1; j <= 1; j++) {
                float st = wave(G.frame * 5 + (j + 1) * 21) * 3 * (moving ? 1 : 0);
                limb(x + j*5, y - 5, x + j*8 + st, y - (st > 0 ? 2 : 0) + air, 2, 2, F(RGB(34,28,38)));
            }
            ellipse(x, y - 7*k - anim * 0.6f, 12*k, 7*k, body);
            ellipse(x - f*2, y - 10*k, 7*k, 3*k, trim);
            ellipse(x + f*10*k, y - 5*k, 4*k, 4*k, body);
            rect(x + f*11*k - 1, y - 7*k, 2, 2, eye);
            if (s->style == ST_THRONE || s->style == ST_SLAG)
                for (int j = 0; j < 3; j++) tri(x-8+j*6, y-12*k, x-5+j*6, y-18*k - wave(G.frame*6+j*20)*2, x-2+j*6, y-12*k, trim);
        } break;
        case SH_HUSK: {
            float lean = (s->beh == FB_CHARGER && e->state == 2) ? f * 5.0f : (e->state == 1 ? -f * 3.0f : 0);
            limb(x - 3, y - 8, x - 3 + anim * 4, y, 3, 3, F(RGB(32,28,36)));
            limb(x + 3, y - 8, x + 3 - anim * 4, y, 3, 3, F(RGB(32,28,36)));
            tri(x - 9*k, y - 5, x + lean, y - 23*k, x + 9*k, y - 5, body);
            ellipse(x + lean*1.2f, y - 23*k, 6*k, 6*k, body);
            rect(x + lean + f*2 - 2, y - 24*k, 5, 2, eye);
            if (s->beh == FB_GUARD) {                /* the shield shows which side is safe */
                float sx = x + f * (e->state == 2 ? 2.0f : 10.0f), sy = e->state == 2 ? y - 4 : y - 11;
                quad(sx - 3, sy - 11, sx + 3, sy - 9, sx + 3, sy + 7, sx - 3, sy + 10, trim);
                rect(sx - 1, sy - 6, 2, 11, F(RGB(60,50,54)));
                if (e->state == 2) limb(x + f*4, y - 13, x + f*32, y - 12, 3, 1, trim);
            } else if (s->beh == FB_LOBBER) {
                float lift = e->state == 1 ? -10.0f : 0;
                limb(x, y - 15, x - f*8, y - 18 + lift, 3, 2, body);
                ellipse(x - f*8, y - 21 + lift, 4, 4, trim);
            } else {
                limb(x, y - 15, x + f*(e->state == 2 ? 17.0f : 9.0f), y - 12 + anim * 2, 3, 2, trim);
                tri(x + lean - 4, y - 28*k, x + lean, y - 34*k, x + lean + 4, y - 28*k, trim);
            }
        } break;
        case SH_WING: {
            float flap = wave(G.frame * (e->state == 2 ? 3 : 8) + i * 9) * 9;
            if (e->state == 2) flap = -6;
            tri(x - 3, y - 9, x - 18*k, y - 12 - flap, x - 5, y - 2, trim);
            tri(x + 3, y - 9, x + 18*k, y - 12 - flap, x + 5, y - 2, trim);
            ellipse(x, y - 7, 6*k, 7*k, body);
            tri(x - 5, y - 11, x - 3, y - 17, x, y - 12, body); tri(x + 5, y - 11, x + 3, y - 17, x, y - 12, body);
            rect(x + f*2 - 2, y - 10, 2, 2, eye); rect(x + f*2 + 2, y - 10, 2, 2, eye);
            if (s->style == ST_CHOIR) ring(x, y - 20, 5, 1.5f, RGB(255,220,130));
        } break;
        case SH_BLOB: {
            float sq = (s->beh == FB_HOPPER && e->state == 1) ? -3.0f : anim * 1.5f;
            if (wind) sq = 3;
            ellipse(x, y - 8*k + sq*0.5f, (11 + sq)*k, (9 - sq*0.7f)*k, body);
            ellipse(x - 3, y - 12*k + sq, 3*k, 2*k, trim);
            rect(x + f*3 - 3, y - 9*k + sq, 2, 3, eye); rect(x + f*3 + 2, y - 9*k + sq, 2, 3, eye);
            if (s->beh == FB_RINGER) for (int j = 1; j < 6; j++) limb(x + CS[j+6]*7, y - 8 + SN[j+6]*6, x + CS[j+6]*15, y - 8 + SN[j+6]*14, 2, 0.5f, trim);
            if (s->beh == FB_LOBBER) { rect(x - 8, y - 19, 16, 4, F(RGB(50,42,46))); ellipse(x, y - 19, 6, 2, trim); }
            if (s->beh == FB_BURSTER) { ellipse(x, y - 18*k - anim, 12*k, 5*k, trim); rect(x - 5, y - 20*k, 3, 2, body); rect(x + 3, y - 19*k, 3, 2, body); }
        } break;
        case SH_PLANT: {
            float sway = wave(G.frame + i * 30) * 3 + (wind ? -f * 4 : 0);
            tri(x - 12, y, x - 2, y - 7, x + 2, y, trim); tri(x + 12, y, x + 2, y - 7, x - 2, y, trim);
            limb(x, y, x + sway, y - 17*k, 7, 4, body);
            float hx = x + sway, hy = y - 20*k;
            ellipse(hx, hy, 8*k, 7*k, body);
            if (s->beh == FB_ERUPTER) for (int j = -1; j <= 1; j++) limb(hx, hy, hx + j * 11, hy - 8 - (wind ? 6 : 0), 3, 1, trim);
            else { tri(hx + f*3, hy - 5, hx + f*13, hy - (wind ? 7 : 2), hx + f*5, hy, trim);
                   tri(hx + f*3, hy + 5, hx + f*13, hy + (wind ? 7 : 2), hx + f*5, hy, trim); }
            rect(hx + f*2 - 1, hy - 2, 2, 3, eye);
        } break;
        case SH_SKULL: {
            float lift = beh_flies(s->beh) ? 0 : -3;
            if (!beh_flies(s->beh)) { limb(x - 4, y - 6, x - 8 + anim*3, y, 2, 2, trim); limb(x + 4, y - 6, x + 8 - anim*3, y, 2, 2, trim); }
            ellipse(x, y - 11*k + lift, 9*k, 8*k, body);
            rect(x - 5*k, y - 5*k + lift, 10*k, 4*k, body);
            ellipse(x - 3 + f*2, y - 12*k + lift, 2.5f, 3, RGB(28,18,30)); ellipse(x + 3 + f*2, y - 12*k + lift, 2.5f, 3, RGB(28,18,30));
            tri(x + f*7, y - 9 + lift, x + f*15, y - 5 + lift, x + f*6, y - 4 + lift, trim);
            tri(x - f*6, y - 16 + lift, x - f*14, y - 23 + lift - anim*2, x - f*2, y - 18 + lift, trim);
        } break;
        case SH_SHARD: {
            float tw = wind ? wave(G.frame * 12) * 2 : 0;
            quad(x - 8*k, y - 9, x, y - 27*k - tw, x + 8*k, y - 9, x, y, body);
            quad(x - 3, y - 10, x, y - 23*k, x + 3, y - 10, x, y - 5, trim);
            tri(x - 13, y, x - 11 - tw, y - 15*k, x - 6, y, body); tri(x + 13, y, x + 11 + tw, y - 15*k, x + 6, y, body);
            rect(x + f*2 - 2, y - 17*k, 4, 3, eye);
            if (s->beh == FB_GUARD) quad(x + f*9, y - 22, x + f*14, y - 18, x + f*14, y - 4, x + f*9, y, trim);
        } break;
        default: {                                   /* wisp */
            float ph = (s->beh == FB_BLINKER && e->state == 1 && e->t > 8 && e->t < 36) ? 0.35f : 1.0f;
            k *= ph;
            for (int j = 0; j < 3; j++) {
                float tx = x - f * (5 + j * 5), ty = y - 8 + wave(G.frame * 4 + j * 13 + i * 7) * 4;
                ellipse(tx, ty, (4 - j)*k, (4 - j)*k, trim);
            }
            ellipse(x, y - 9, 9*k, 9*k, RGBA(255,255,255,40));
            ellipse(x, y - 9, 6*k, 6*k, body);
            rect(x + f*2 - 2, y - 11, 2, 3, RGB(24,14,30)); rect(x + f*2 + 2, y - 11, 2, 3, RGB(24,14,30));
        } break;
        }
    }
}
