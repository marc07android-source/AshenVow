#include <math.h>
#include <string.h>
#include "game.h"
#include "level.h"
#include "world.h"
#include "relics.h"

#define P (G.p)
#define CHARGE_NEED (has(RL_RESOLVE) ? CHARGE_F * 3 / 5 : CHARGE_F)
#define FOCUS_NEED  (has(RL_KNOT) ? FOCUS_F * 2 / 3 : FOCUS_F)

void player_reset(void) {
    memset(&P, 0, sizeof P);
    P.x = 110; P.y = FLOOR_Y; P.face = 1; P.hp = HP_MAX; P.ground = 1;
    P.airjump = P.airdash = 1;
    P.maxhp = HP_MAX; P.maxsoul = SOUL_MAX;
    P.abil = AB_ALL; P.safe_x = P.x; P.safe_y = P.y; P.last_face = 1;
    for (int i = 0; i < 5; i++) { P.sc_x[i] = P.x - i * 3; P.sc_y[i] = P.y - 11; }
}

/* Secondary motion, kept out of the physics so it can never change the feel. */
void player_anim(void) {
    if (P.land_t) P.land_t--;
    if (P.turn_t) P.turn_t--;
    if (P.face != P.last_face) { P.turn_t = 6; P.last_face = P.face; }
    if (P.ground && fabsf(P.vx) > 0.1f) {
        int before = (int)(P.stride / 20);
        P.stride += fabsf(P.vx);
        if ((int)(P.stride / 20) != before) fx_burst(P.x - P.face * 4, P.y - 1, 1, 0x90a09890u, 0.7f);
    } else if (P.ground) P.stride = 0;
    if (P.state == PS_NORMAL && !P.ground && P.wall && P.vy > 0 && (G.frame % 5) == 0)
        fx_burst(P.x + P.wall * 5, P.y - 4, 1, 0xffb0b0b0u, 0.8f);
    if (P.state == PS_FOCUS && (G.frame % 3) == 0)
        fx_burst(P.x + rnd(25) - 12, P.y - 2, 1, 0xffd0f0ffu, 0.6f);
    /* scarf: five points, each dragged along by the one before */
    P.sc_x[0] = P.x - P.face * 2; P.sc_y[0] = P.y - 11;
    for (int i = 1; i < 5; i++) {
        float flutter = ((G.frame / 4 + i) & 1) ? 0.35f : -0.35f;
        P.sc_x[i] += -P.face * 0.5f - P.vx * 0.12f;
        P.sc_y[i] += 0.55f + flutter - P.vy * 0.10f;
        float dx = P.sc_x[i] - P.sc_x[i-1], dy = P.sc_y[i] - P.sc_y[i-1];
        float d = sqrtf(dx*dx + dy*dy);
        if (d > 3.6f) { P.sc_x[i] = P.sc_x[i-1] + dx * 3.6f / d; P.sc_y[i] = P.sc_y[i-1] + dy * 3.6f / d; }
    }
    for (int i = 0; i < 4; i++) if (P.trail_a[i]) P.trail_a[i]--;
    if ((P.state == PS_DASH || P.state == PS_SUPER) && (G.frame & 1)) {
        int k = P.trail_n = (P.trail_n + 1) & 3;
        P.trail_x[k] = P.x; P.trail_y[k] = P.y; P.trail_a[k] = 10;
    }
}

int player_invulnerable(void) {
    return P.hurt_inv > 0 || (P.state == PS_DASH && P.shade) ||
           (P.state == PS_DIVE && !P.free_dive) || (P.state == PS_SCREAM && P.t < 20);
}

static void set_state(int s) { P.state = s; P.t = 0; }

void player_hurt(float from_x) { player_hit(from_x, 1); }

/* dmg 2 is a heavy blow, dealt by Act II bosses */
void player_hit(float from_x, int dmg) {
    if (player_invulnerable() || G.god) return;
    if (G.b.kind < BOSS_DUMMY && G.b.state == BS_DEAD && G.b.hp <= 0 && G.fighting) return;  /* it is over */
    if (has(RL_STONE) && !P.ward_t) {            /* the stone takes this one */
        P.ward_t = STONE_RECHARGE; P.hurt_inv = 60; G.hitstop = 8; G.shake = 8;
        fx_burst(P.x, P.y - 10, 30, 0xffc8c8d0u, 4.0f);
        return;
    }
    if (dmg > 1 && has(RL_WARD)) dmg = 1;
    P.hp -= dmg; if (P.hp < 0) P.hp = 0;
    G.hits_taken++; P.combo = 0;
    P.hurt_inv = has(RL_MOTH) ? 130 : 80;
    if (has(RL_COIL)) {                          /* thorns lash out around you */
        int id = ++G.uid;
        foes_hit(P.x - 46, P.y - 56, P.x + 46, P.y + 20, 24, 3, id);
        if (G.b.state != BS_DEAD && fabsf(G.b.x - P.x) < 60) boss_damage(24, 3, id, 0);
        fx_burst(P.x, P.y - 10, 24, 0xff70ffb0u, 5.0f);
    }
    set_state(PS_HURT);
    P.vx = (P.x < from_x) ? -3.2f : 3.2f;
    P.vy = -3.5f;
    P.slash = SL_NONE; P.charge = 0; P.focus_hold = 0; P.jumping = 0;
    G.hitstop = 9; G.shake = 12;
    fx_burst(P.x, P.y - 10, 14, 0xff202020u, 3.0f);
}

int player_slash_box(float *x0, float *y0, float *x1, float *y1) {
    if (P.state == PS_CYCLONE) {
        *x0 = P.x - 34; *x1 = P.x + 34; *y0 = P.y - 28; *y1 = P.y + 6; return 1;
    }
    if (P.slash == SL_NONE || P.slash_t >= ATTACK_ACTIVE) return 0;
    float cy = P.y - PH / 2, far_ = has(RL_QUILL) ? 1.3f : 1.0f;
    switch (P.slash) {
    case SL_UP:    *x0 = P.x - 15; *x1 = P.x + 15; *y0 = P.y - PH - 30 * far_; *y1 = P.y - PH + 4; break;
    case SL_DOWN:  *x0 = P.x - 15; *x1 = P.x + 15; *y0 = P.y - 4;       *y1 = P.y + 28 * far_;     break;
    default: {
        float reach = (P.slash == SL_GREAT ? 56.0f : 34.0f) * far_;
        float tall  = P.slash == SL_GREAT ? 18.0f : 12.0f;
        *x0 = P.face > 0 ? P.x : P.x - reach; *x1 = *x0 + reach;
        *y0 = cy - tall; *y1 = cy + tall;
    }
    }
    return 1;
}

static void refresh_air(void) { P.airjump = stat_airjumps(P.abil); P.airdash = 1; }

static void pogo(void) {
    P.vy = -POGO_V; P.jumping = 0; refresh_air(); P.dashcd = 0;
    if (P.state == PS_DASH) set_state(PS_NORMAL);
}

static void start_slash(int kind) {
    P.slash = kind; P.slash_t = 0; P.slash_id = ++G.uid;
}

static void start_dash(int dir) {
    if (P.wall && !P.ground) dir = -P.wall;
    P.face = dir ? dir : P.face;
    if (!P.ground) P.airdash = 0;
    P.shade = (P.abil & AB_SHADE) && P.shadecd == 0;
    if (P.shade) P.shadecd = has(RL_CLOAK) ? SHADE_CD / 2 : SHADE_CD;
    set_state(PS_DASH);
    P.dashcd = DASH_F + (has(RL_SKIP) ? 8 : DASH_CD); P.jumping = 0;
}

/* The Lantern Hook: the dash button, while a lantern hangs above and in reach,
   pulls you to it instead. */
static int try_hook(void) {
    if (!(P.abil & AB_HOOK) || !G.buf[AC_DASH]) return 0;
    int best = -1; float bd = HOOK_RANGE * HOOK_RANGE;
    for (int i = 0; i < lantern_count; i++) {
        float dx = lanterns[i].x - P.x, dy = lanterns[i].y - (P.y - 10);
        float d = dx * dx + dy * dy;
        if (dy > -18 || d >= bd || (dx * P.face < -40)) continue;
        best = i; bd = d;
    }
    if (best < 0) return 0;
    act_take(AC_DASH);
    P.hook_x = lanterns[best].x; P.hook_y = lanterns[best].y;
    if (fabsf(P.hook_x - P.x) > 4) P.face = P.hook_x > P.x ? 1 : -1;
    set_state(PS_ZIP); P.jumping = 0; P.charge = 0; P.slash = SL_NONE;
    return 1;
}

static void start_cast(void) {
    /* with the Stonebreaker, Down + Cast in the air is always free */
    int drop = (P.abil & AB_QUAKE) && (G.held & BT_DOWN) && !(G.held & BT_UP) && !P.ground;
    if (!drop && (!(P.abil & AB_SPELL) || P.soul < stat_soulcost())) return;
    if (!drop) P.soul -= stat_soulcost();
    P.free_dive = drop;
    P.charge = 0; P.slash = SL_NONE; P.jumping = 0;
    if (G.held & BT_UP) {
        set_state(PS_SCREAM); P.slash_id = ++G.uid;
    } else if (G.held & BT_DOWN) {
        set_state(PS_DIVE); P.slash_id = ++G.uid;
        P.vy = P.ground ? -3.5f : -2.0f; P.ground = 0;
    } else {
        set_state(PS_CAST);
        Hazard *h = hz_spawn(HZ_SPIRIT, P.x + P.face * 14, P.y - 10, P.face * 7.0f, 0, 28, 16, 0, 80);
        if (h) h->id = ++G.uid;
        if (has(RL_TWIN)) {                      /* a slower second bolt, higher up */
            h = hz_spawn(HZ_SPIRIT, P.x + P.face * 4, P.y - 28, P.face * 5.0f, 0, 26, 14, 0, 100);
            if (h) h->id = ++G.uid;
        }
        P.vx = -P.face * 2.0f; G.shake = 4;
    }
}

static void jump(float v) {
    P.vy = -v; P.jumping = 1; P.ground = 0; P.coyote = 0;
}

/* Jumps are handled in one place so dash and slash can be jump-cancelled. */
static int try_jump(void) {
    if (!G.buf[AC_JUMP]) return 0;
    if (P.ground || P.coyote) { act_take(AC_JUMP); jump(JUMP_V); return 1; }
    if (P.wall || P.wallcoyote) {
        int w = P.wall ? P.wall : P.lastwall;
        act_take(AC_JUMP); jump(JUMP_V);
        P.vx = -w * WALL_JUMP_VX; P.face = -w;
        P.walllock = WALL_LOCK_F; P.wallcoyote = 0; refresh_air();
        fx_burst(P.x + w * 5, P.y - 8, 5, 0xffb0b0b0u, 1.5f);
        return 1;
    }
    if (P.airjump) {
        act_take(AC_JUMP); jump(DJUMP_V); P.airjump--;
        fx_burst(P.x, P.y, 10, 0xfff0e0d0u, 2.0f);
        return 1;
    }
    return 0;
}

static void move_and_collide(void) {
    float half = PW / 2;
    P.x += P.vx;
    for (int i = 0; i < level_count; i++) {
        const Solid *s = &level[i];
        if (!overlap(P.x-half, P.y-PH, P.x+half, P.y, s->x0, s->y0, s->x1, s->y1)) continue;
        if (P.vx > 0) P.x = s->x0 - half; else if (P.vx < 0) P.x = s->x1 + half;
        P.vx = 0;
    }
    P.y += P.vy;
    P.ground = 0;
    for (int i = 0; i < level_count; i++) {
        const Solid *s = &level[i];
        if (!overlap(P.x-half, P.y-PH, P.x+half, P.y, s->x0, s->y0, s->x1, s->y1)) continue;
        if (P.vy > 0) { P.y = s->y0; P.ground = 1; }
        else if (P.vy < 0) { P.y = s->y1 + PH; P.jumping = 0; }
        P.vy = 0;
    }
    P.x = clampf(P.x, -8, G.room_w + 8);   /* walls are solids; doors are gaps */
    if (P.y - PH < 4) { P.y = PH + 4; if (P.vy < 0) P.vy = 0; }

    P.wall = 0;
    for (int i = 0; i < level_count; i++) {
        const Solid *s = &level[i];
        if (!s->grip || !(P.abil & AB_WALL)) continue;
        if (overlap(P.x+half, P.y-PH+4, P.x+half+1, P.y-4, s->x0, s->y0, s->x1, s->y1)) P.wall = 1;
        if (overlap(P.x-half-1, P.y-PH+4, P.x-half, P.y-4, s->x0, s->y0, s->x1, s->y1)) P.wall = -1;
    }
}

void player_update(void) {
    int dir = ((G.held & BT_RIGHT) ? 1 : 0) - ((G.held & BT_LEFT) ? 1 : 0);

    if (P.hurt_inv) P.hurt_inv--;
    if (P.dashcd) P.dashcd--;
    if (P.shadecd) P.shadecd--;
    if (P.walllock) P.walllock--;
    if (P.ward_t) P.ward_t--;
    if (P.coyote) P.coyote--;
    if (P.wallcoyote) P.wallcoyote--;
    if (P.slash != SL_NONE && ++P.slash_t >= (P.slash == SL_GREAT ? ATTACK_F + 8 : has(RL_TINDER) ? ATTACK_F - 6 : ATTACK_F)) P.slash = SL_NONE;
    P.t++;

    int gravity = 1, was_gliding = P.gliding;
    P.gliding = 0;
    switch (P.state) {
    case PS_SIT:
        gravity = 0; P.vx = P.vy = 0;
        if (P.t > 12 && (dir || G.buf[AC_JUMP] || G.buf[AC_ATTACK] || (G.pressed & BT_DOWN))) {
            set_state(PS_NORMAL); memset(G.buf, 0, sizeof G.buf);
        }
        break;

    case PS_NORMAL: {
        if (!P.walllock) {
            P.vx = dir * (has(RL_SWIFT) ? RUN_SPEED * 1.15f : RUN_SPEED);   /* instant start and stop */
            if (dir && P.slash == SL_NONE) P.face = dir;
        }
        int sliding = !P.ground && P.wall && P.vy > 0 && (dir == P.wall);
        if (sliding) { P.face = -P.wall; refresh_air(); }
        if (try_jump()) sliding = 0;

        if (try_hook()) { gravity = 0; break; }
        if ((P.abil & AB_DASH) && G.buf[AC_DASH] && !P.dashcd && (P.ground || P.airdash || P.wall)) {
            act_take(AC_DASH); start_dash(dir ? dir : P.face); gravity = 0; break;
        }
        if (G.buf[AC_ATTACK] && P.slash == SL_NONE) {
            act_take(AC_ATTACK);
            start_slash((G.held & BT_UP) ? SL_UP : ((G.held & BT_DOWN) && !P.ground) ? SL_DOWN : SL_SIDE);
        }
        /* nail arts: hold attack, then release */
        if (act_held(AC_ATTACK)) { if (P.charge < CHARGE_NEED + 1) P.charge++; }
        else {
            if (P.charge >= CHARGE_NEED) {
                if (G.held & (BT_UP | BT_DOWN)) { set_state(PS_CYCLONE); P.slash = SL_NONE; P.slash_id = ++G.uid; }
                else start_slash(SL_GREAT);
            }
            P.charge = 0;
        }
        if (G.buf[AC_CAST]) { act_take(AC_CAST); start_cast(); }
        /* focus button: tap casts, hold heals */
        if (act_held(AC_FOCUS)) {
            if (P.focus_hold >= 0) P.focus_hold++;
            if (P.focus_hold > FOCUS_TAP_F && P.ground && P.soul >= SOUL_COST && P.hp < P.maxhp && P.state == PS_NORMAL) {
                set_state(PS_FOCUS); P.charge = 0;
            }
        } else {
            if (P.focus_hold >= 0 && P.focus_hold <= FOCUS_TAP_F &&
                (P.focus_hold > 0 || (G.rel[AC_FOCUS] && G.buf[AC_FOCUS]))) start_cast();
            P.focus_hold = 0;
        }
        G.buf[AC_FOCUS] = 0;
        if (P.state == PS_NORMAL && (P.abil & AB_SUPER) && G.buf[AC_SUPER] && (P.ground || P.wall)) {
            act_take(AC_SUPER); set_state(PS_SUPERCHARGE); P.charge = 0;
            if (!P.ground && P.wall) P.face = -P.wall;
        }
        if (sliding && P.vy > WALL_SLIDE) P.vy = WALL_SLIDE;
        /* the Ash Sail: keep holding jump with no jumps left to float down */
        P.gliding = (P.abil & AB_GLIDE) && !sliding && !P.ground && !P.airjump && act_held(AC_JUMP) && !G.buf[AC_JUMP] && (was_gliding || P.vy > -0.5f);   /* not while a press waits for the floor */
    } break;

    case PS_ZIP: {                            /* flying along the hook's line */
        gravity = 0;
        float dx = P.hook_x - P.x, dy = P.hook_y - (P.y - 10), d = sqrtf(dx*dx + dy*dy);
        if (d <= HOOK_SPEED || P.t > 22) {
            set_state(PS_NORMAL); P.vy = -4.6f; P.vx = 0; refresh_air(); P.dashcd = 0;
            fx_burst(P.hook_x, P.hook_y, 14, 0xff90e0ffu, 2.5f);
        } else { P.vx = dx / d * HOOK_SPEED; P.vy = dy / d * HOOK_SPEED; }
    } break;

    case PS_DASH:
        if (try_hook()) { gravity = 0; break; }
        gravity = 0; P.vx = P.face * DASH_SPEED; P.vy = 0;
        if (G.buf[AC_ATTACK] && P.slash == SL_NONE) {
            act_take(AC_ATTACK);
            start_slash((G.held & BT_UP) ? SL_UP : ((G.held & BT_DOWN) && !P.ground) ? SL_DOWN : SL_SIDE);
        }
        if (G.buf[AC_JUMP] && (P.ground || P.coyote)) { try_jump(); set_state(PS_NORMAL); gravity = 1; }
        else if (P.t >= DASH_F) { set_state(PS_NORMAL); P.vx = 0; }
        break;

    case PS_FOCUS:
        P.vx = has(RL_STEADY) ? dir * 0.8f : 0;
        if (!act_held(AC_FOCUS) || !P.ground) { set_state(PS_NORMAL); P.focus_hold = -1; }
        else if (G.buf[AC_JUMP]) { set_state(PS_NORMAL); P.focus_hold = -1; try_jump(); }
        else if ((P.abil & AB_DASH) && G.buf[AC_DASH] && !P.dashcd) { act_take(AC_DASH); P.focus_hold = -1; start_dash(dir ? dir : P.face); }
        else if (P.t >= FOCUS_NEED) {
            P.soul -= SOUL_COST; P.hp++; P.t = 0;
            fx_burst(P.x, P.y - 10, 18, 0xffffffffu, 2.5f);
            if (P.soul < SOUL_COST || P.hp >= P.maxhp) { set_state(PS_NORMAL); P.focus_hold = -1; }
        }
        G.buf[AC_FOCUS] = 0;
        break;

    case PS_CAST:
        gravity = 0; P.vy = 0; P.vx *= 0.8f;
        if (P.t >= 12) set_state(PS_NORMAL);
        break;

    case PS_SCREAM:
        gravity = 0; P.vx = 0; P.vy = 0;
        if (P.t == 2 || P.t == 9 || P.t == 16) { P.slash_id = ++G.uid; G.shake = 6; }
        if (P.t >= 26) set_state(PS_NORMAL);
        break;

    case PS_DIVE:
        P.vx = 0;
        if (P.t < 10) { gravity = 0; P.vy *= 0.8f; }
        else { gravity = 0; P.vy = 9.0f; }
        break;

    case PS_CYCLONE:
        P.vx = dir * 1.8f;
        if (P.vy > 1.5f) P.vy = 1.5f;
        if (P.t % 8 == 0) P.slash_id = ++G.uid;
        if (P.t >= 40) set_state(PS_NORMAL);
        break;

    case PS_SUPERCHARGE:
        gravity = 0; P.vx = 0; P.vy = 0;
        if (P.charge < SUPER_F) P.charge++;
        if (!act_held(AC_SUPER)) {
            if (P.charge >= SUPER_F) { set_state(PS_SUPER); G.shake = 8; }
            else set_state(PS_NORMAL);
            P.charge = 0;
        }
        break;

    case PS_SUPER:
        gravity = 0; P.vx = P.face * SUPER_SPEED; P.vy = 0;
        if (P.t > 6 && (G.buf[AC_JUMP] || G.buf[AC_SUPER])) {
            act_take(AC_JUMP); act_take(AC_SUPER); set_state(PS_NORMAL); refresh_air();
        }
        break;

    case PS_HURT:
        if (P.t >= 14) { set_state(PS_NORMAL); P.vx = 0; }
        break;
    }

    /* variable jump height */
    if (P.jumping && !act_held(AC_JUMP) && P.vy < 0) { P.vy *= JUMP_CUT; P.jumping = 0; }
    if (P.vy >= 0) P.jumping = 0;

    if (gravity) {
        float g = (act_held(AC_JUMP) && fabsf(P.vy) < 1.0f) ? APEX_GRAVITY : GRAVITY;
        P.vy += g;
        if (P.vy > FALL_MAX) P.vy = FALL_MAX;
    }
    if (P.gliding) {
        if (P.vy > GLIDE_FALL) P.vy = GLIDE_FALL;
        for (int i = 0; i < updraft_count; i++) {
            const Solid *u = &updrafts[i];
            if (P.x > u->x0 && P.x < u->x1 && P.y > u->y0 && P.y - PH < u->y1) {
                P.vy -= 0.75f; if (P.vy < -3.4f) P.vy = -3.4f;
                break;
            }
        }
    }

    int was_ground = P.ground;
    float want_vx = P.vx, fall_v = P.vy;
    if (P.state != PS_SIT) move_and_collide();
    else P.ground = 1;
    if (P.ground && !was_ground && fall_v > 3.0f) {
        P.land_t = fall_v > 5.0f ? 9 : 6;
        fx_burst(P.x, P.y - 1, fall_v > 5.0f ? 7 : 3, 0xc0a09890u, 1.4f);
    }

    if (P.ground) { P.coyote = COYOTE_F; refresh_air(); }
    else if (was_ground && P.vy >= 0 && P.coyote == 0) P.coyote = COYOTE_F;
    if (P.wall && !P.ground) { P.wallcoyote = COYOTE_F; P.lastwall = P.wall; }

    if (P.state == PS_SUPER && want_vx != 0 && (P.wall == P.face || P.vx == 0)) {
        set_state(PS_NORMAL); G.shake = 6; refresh_air();
    }
    /* a dive that lands on a cracked floor goes straight through it */
    if (P.state == PS_DIVE && P.ground && (P.abil & AB_QUAKE) && G.adventure && world_dive_break(P.x, P.y)) {
        P.ground = 0; P.vy = 6.0f;
    }
    if (P.state == PS_DIVE && P.ground) {
        set_state(PS_NORMAL);
        if (!P.free_dive) P.hurt_inv = P.hurt_inv > 24 ? P.hurt_inv : 24;
        for (int s = -1; s <= 1; s += 2) {
            Hazard *h = hz_spawn(HZ_DIVEWAVE, P.x + s * 26, P.y - 12, s * 1.5f, 0, 36, 24, 0, 14);
            if (h) { h->id = P.slash_id; if (P.free_dive) h->h = 8; }
        }
        G.shake = 14; G.hitstop = 5;
        fx_burst(P.x, P.y, 24, 0xffffffffu, 4.0f);
    }

    /* spikes: pogo off them with a down slash, otherwise they hurt */
    for (int i = 0; i < spike_count; i++) {
        const Solid *s = &spikes[i];
        float x0, y0, x1, y1;
        if (P.slash == SL_DOWN && player_slash_box(&x0,&y0,&x1,&y1) && overlap(x0,y0,x1,y1, s->x0,s->y0,s->x1,s->y1) && P.vy > 0)
            pogo();
        else if (overlap(P.x-PW/2, P.y-PH, P.x+PW/2, P.y, s->x0, s->y0+3, s->x1, s->y1)) {
            if (G.adventure) { world_spike_hit(); return; }
            player_hurt((s->x0 + s->x1) / 2);
            if (!G.god) P.vy = -5.5f;
        }
    }

    /* nail against the boss */
    float x0, y0, x1, y1;
    if (player_slash_box(&x0, &y0, &x1, &y1) && G.adventure)
        world_strike(x0, y0, x1, y1, P.slash_id);
    if (player_slash_box(&x0, &y0, &x1, &y1)) {
        Boss *b = &G.b;
        if (b->state != BS_DEAD && overlap(x0,y0,x1,y1, b->x - b->w/2, b->y - b->h, b->x + b->w/2, b->y)) {
            int cyc = P.state == PS_CYCLONE;
            int dmg = cyc ? stat_nail() * 3 / 5 : P.slash == SL_GREAT ? stat_nail() * 14 / 5 : stat_nail();
            if (has(RL_EDGE) && P.combo >= 2) dmg *= 2;
            if (boss_damage(dmg, 0, P.slash_id, cyc ? 0 : 1)) {
                P.combo = P.combo >= 2 ? 0 : P.combo + 1;
                P.soul += stat_soulgain(); if (P.soul > P.maxsoul) P.soul = P.maxsoul;
                if (b->kind == BOSS_DUMMY) P.hp = HP_MAX - 2;  /* keeps healing practicable */
                G.hitstop = P.slash == SL_GREAT ? 8 : 4;
                if (!cyc) {
                    if (P.slash == SL_DOWN) pogo();
                    else if (P.slash == SL_UP) { if (P.vy < 0) P.vy = 0; }
                    else if (!has(RL_ANVIL)) { P.vx = -P.face * 2.4f; P.walllock = 5; }
                }
            }
        }
        /* nail destroys orbs and rocks */
        for (int i = 0; i < MAX_HAZ; i++) {
            Hazard *h = &G.hz[i];
            if ((h->type == HZ_ORB || h->type == HZ_ROCK || h->type == HZ_BOLT || h->type == HZ_LOB || h->type == HZ_DRIFT) && h->t >= h->warn &&
                overlap(x0,y0,x1,y1, h->x-h->w/2, h->y-h->h/2, h->x+h->w/2, h->y+h->h/2)) {
                fx_burst(h->x, h->y, 8, 0xff80e0ffu, 2.0f);
                h->type = HZ_NONE;
                if (P.slash == SL_DOWN) pogo();
            }
        }
    }
    /* nail, scream and dive against ordinary enemies */
    if (player_slash_box(&x0, &y0, &x1, &y1)) {
        int cyc = P.state == PS_CYCLONE;
        int dmg = cyc ? stat_nail() * 3 / 5 : P.slash == SL_GREAT ? stat_nail() * 14 / 5 : stat_nail();
        if (has(RL_EDGE) && P.combo >= 2) dmg *= 2;
        if (foes_hit(x0, y0, x1, y1, dmg, 0, P.slash_id)) {
            P.combo = P.combo >= 2 ? 0 : P.combo + 1;
            P.soul += stat_soulgain(); if (P.soul > P.maxsoul) P.soul = P.maxsoul;
            G.hitstop = 3;
            if (!cyc && P.slash == SL_DOWN) pogo();
            else if (!cyc && P.slash != SL_UP && !has(RL_ANVIL)) { P.vx = -P.face * 2.4f; P.walllock = 5; }
        }
    }
    if (P.state == PS_SCREAM && P.t >= 2) foes_hit(P.x-26, P.y-PH-62, P.x+26, P.y-PH+4, stat_spell(13), 1, P.slash_id);
    if (P.state == PS_DIVE && P.t >= 10)  foes_hit(P.x-14, P.y-PH, P.x+14, P.y+10, P.free_dive ? 8 : stat_spell(18), 2, P.slash_id);

    /* scream and dive hitboxes */
    if (G.b.state != BS_DEAD) {
        Boss *b = &G.b;
        float bx0 = b->x - b->w/2, bx1 = b->x + b->w/2, by0 = b->y - b->h, by1 = b->y;
        if (P.state == PS_SCREAM && P.t >= 2 && overlap(P.x-26, P.y-PH-62, P.x+26, P.y-PH+4, bx0,by0,bx1,by1))
            boss_damage(stat_spell(13), 1, P.slash_id, 0);
        if (P.state == PS_DIVE && P.t >= 10 && overlap(P.x-14, P.y-PH, P.x+14, P.y+10, bx0,by0,bx1,by1))
            boss_damage(P.free_dive ? 8 : stat_spell(18), 2, P.slash_id, 0);
    }
}
