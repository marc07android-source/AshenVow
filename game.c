#include <math.h>
#include <string.h>
#include "game.h"
#include "level.h"
#include "paint.h"
#include "world.h"
#include "foes.h"
#include "relics.h"

Game G;
Solid level[MAX_SOLID];
Solid spikes[MAX_SPIKE];
int level_count, spike_count;
Point lanterns[MAX_LANTERN];
Solid updrafts[MAX_UPDRAFT];
int lantern_count, updraft_count;

#define SAVE_MAGIC 0x41563035u   /* "AV05" */
#define OLD_MAGIC  0x41563033u   /* "AV03", used by versions 3 and 4 */

const char *button_name(int i) {
    static const char *n[] = { "UP","DOWN","LEFT","RIGHT","CROSS","CIRCLE","SQUARE","TRIANGLE","L","R","START","SELECT" };
    return (i >= 0 && i < 12) ? n[i] : "?";
}

void save_defaults(Save *s) {
    memset(s, 0, sizeof *s);
    s->magic = SAVE_MAGIC;
    s->bind[AC_JUMP] = 4;   s->bind[AC_ATTACK] = 6; s->bind[AC_DASH] = 9;
    s->bind[AC_FOCUS] = 5;  s->bind[AC_CAST] = 7;   s->bind[AC_SUPER] = 8;
    s->abil = 0;
}

int save_valid(const Save *s) {
    if (s->magic != SAVE_MAGIC) return 0;
    uint32_t seen = 0;
    for (int i = 0; i < AC_COUNT; i++) {
        if (s->bind[i] < 4 || s->bind[i] > 9 || (seen & (1u << s->bind[i]))) return 0;
        seen |= 1u << s->bind[i];
    }
    if (s->bench_room < 0 || s->bench_room >= ROOM_COUNT || (s->abil & ~AB_ALL)) return 0;
    if (s->temper < 0 || s->temper > TEMPER_MAX || s->wicks < 0 || s->wicks > 16 || s->shards < 0 || s->shards > 64 ||
        s->vessels < 0 || s->vessels > 8) return 0;
    return 1;
}

/* Older journeys carry over field by field. Room and pickup numbers of the
   first nine biomes have not changed. Version 3 also needs its dropped cinders
   handed back, because rooms changed shape after it. */
static int upgrade_old(const void *data, int size, Save *s) {
    SaveV4 o;
    memset(&o, 0, sizeof o);
    memcpy(&o, data, (size_t)size);
    if (o.magic != OLD_MAGIC) return 0;
    save_defaults(s);
    memcpy(s->bind, o.bind, sizeof o.bind);
    memcpy(s->best, o.best, sizeof o.best);
    s->started = o.started; s->abil = o.abil; s->bosses = o.bosses; s->bench_room = o.bench_room;
    s->play_f = o.play_f; s->finished = o.finished;
    memcpy(s->visited, o.visited, sizeof o.visited);
    memcpy(s->items, o.items, sizeof o.items);
    s->owned = o.owned; s->equip = o.equip;
    s->shards = o.shards; s->vessels = o.vessels; s->wicks = o.wicks; s->ore = o.ore;
    s->temper = o.temper; s->cinders = o.cinders; s->sold = o.sold;
    s->drop_room = o.drop_room; s->drop_x = o.drop_x; s->drop_y = o.drop_y; s->drop_amt = o.drop_amt;
    memcpy(s->slain, o.slain, sizeof o.slain);
    memcpy(s->wins, o.wins, sizeof o.wins);
    if (size == SAVE_V3_SIZE) { s->cinders += s->drop_amt; s->drop_amt = 0; s->drop_room = -1; }
    return 1;
}

int save_load(const void *data, int size) {
    Save s;
    if (size == (int)sizeof s) memcpy(&s, data, sizeof s);
    else if ((size != SAVE_V3_SIZE && size != SAVE_V4_SIZE) || !upgrade_old(data, size, &s)) return 0;
    if (!save_valid(&s)) return 0;
    G.save = s;
    return 1;
}

int act_held(int a) { return (G.held >> G.save.bind[a]) & 1; }
int act_take(int a) { int r = G.buf[a] > 0; G.buf[a] = 0; return r; }

int rnd(int n) {                                  /* xorshift: tiny and fast */
    G.rng ^= G.rng << 13; G.rng ^= G.rng >> 17; G.rng ^= G.rng << 5;
    return (int)(G.rng % (uint32_t)n);
}

Hazard *hz_spawn(int type, float x, float y, float vx, float vy, float w, float h, int warn, int life) {
    for (int i = 0; i < MAX_HAZ; i++) {
        Hazard *z = &G.hz[i];
        if (z->type != HZ_NONE) continue;
        z->type = type; z->t = 0; z->warn = warn; z->life = life; z->id = 0; z->style = ST_EMBER; z->dmg = 1;
        z->x = x; z->y = y; z->vx = vx; z->vy = vy; z->w = w; z->h = h;
        return z;
    }
    return 0;
}

void fx_burst(float x, float y, int n, uint32_t col, float speed) {
    for (int i = 0; i < n; i++) {
        Part *p = &G.part[G.part_next];            /* ring buffer: fixed cost */
        G.part_next = (G.part_next + 1) % MAX_PART;
        p->x = x; p->y = y; p->col = col;
        p->vx = (rnd(201) - 100) * 0.01f * speed;
        p->vy = (rnd(201) - 120) * 0.01f * speed;
        p->life = 12 + rnd(18);
    }
}

static void hazards_update(void) {
    Player *p = &G.p;
    Boss *b = &G.b;
    for (int i = 0; i < MAX_HAZ; i++) {
        Hazard *z = &G.hz[i];
        if (z->type == HZ_NONE) continue;
        if (++z->t > z->life) { z->type = HZ_NONE; continue; }
        int live = z->t >= z->warn;
        switch (z->type) {
        case HZ_ROCK:
            if (live) { z->vy += 0.2f; z->y += z->vy;
                if (z->y > FLOOR_Y - 8) { fx_burst(z->x, FLOOR_Y, 6, 0xff607080u, 2.0f); z->type = HZ_NONE; } }
            break;
        case HZ_NEEDLE:                              /* flies out, then returns */
            if (z->t == 1) z->id = z->vx > 0 ? 1 : -1;
            z->vx -= z->id * 0.22f; z->x += z->vx;
            break;
        case HZ_BOOMER:                              /* spins out, then comes back */
            if (z->t == 1) z->id = z->vx > 0 ? 1 : -1;
            z->vx -= z->id * 0.22f; z->x += z->vx;
            break;
        case HZ_LOB:                                 /* falls in an arc and bursts */
            z->vy += 0.18f; z->x += z->vx; z->y += z->vy;
            if (z->y > G.room_h - 44 || z->x < WALL_L || z->x > G.room_w - WALL_L) {
                fx_burst(z->x, z->y, 6, 0xff40a0e0u, 2.0f); z->type = HZ_NONE; continue;
            }
            break;
        case HZ_DRIFT:                               /* slow clouds and bubbles */
            z->vx *= 0.992f; z->vy = z->vy * 0.97f + 0.012f;
            z->x += z->vx; z->y += z->vy + wave(z->t + i * 9) * 0.35f;
            if (z->x < WALL_L || z->x > G.room_w - WALL_L || z->y > G.room_h - 40) { z->type = HZ_NONE; continue; }
            break;
        case HZ_SEEK:                                /* turns slowly toward you */
            if (live) {
                float dx = p->x - z->x, dy = (p->y - 10) - z->y, d = sqrtf(dx*dx + dy*dy) + 0.1f;
                z->vx = z->vx * 0.965f + dx / d * 0.092f;
                z->vy = z->vy * 0.965f + dy / d * 0.092f;
                z->x += z->vx; z->y += z->vy;
            }
            break;
        case HZ_BLADE: {                             /* circles its boss: vx = angle, vy = turn rate */
            z->vx += z->vy;
            float r = 22.0f + z->t * 1.15f;
            z->x = b->x + cosf(z->vx) * r; z->y = b->y - b->h * 0.5f + sinf(z->vx) * r * 0.7f;
        } break;
        case HZ_BOLT:
        case HZ_ORB:
        case HZ_SHOCK:
        case HZ_SPIRIT:
        case HZ_DIVEWAVE:
            z->x += z->vx; z->y += z->vy;
            if (z->x < -4 || z->x > G.room_w + 4 || z->y < -20 || z->y > G.room_h - 32) { z->type = HZ_NONE; continue; }
            break;
        }
        if (z->type == HZ_NONE || !live) continue;
        float x0 = z->x - z->w/2, x1 = z->x + z->w/2, y0 = z->y - z->h/2, y1 = z->y + z->h/2;
        if (z->type == HZ_SPIRIT || z->type == HZ_DIVEWAVE) {
            /* thin ones are the wisp relic and the shockwave of a free drop */
            int dmg = z->h < 10 ? 7 : stat_spell(z->type == HZ_SPIRIT ? 22 : 14);
            if (b->state != BS_DEAD && overlap(x0,y0,x1,y1, b->x-b->w/2, b->y-b->h, b->x+b->w/2, b->y))
                boss_damage(dmg, 3, z->id, 0);
            foes_hit(x0,y0,x1,y1, dmg, 3, z->id);
            if (z->type == HZ_SPIRIT)                /* spirit erases orbs */
                for (int j = 0; j < MAX_HAZ; j++)
                    if ((G.hz[j].type == HZ_ORB || G.hz[j].type == HZ_BOLT || G.hz[j].type == HZ_DRIFT || G.hz[j].type == HZ_SEEK) && overlap(x0,y0,x1,y1, G.hz[j].x-6, G.hz[j].y-6, G.hz[j].x+6, G.hz[j].y+6))
                        G.hz[j].type = HZ_NONE;
        } else {
            /* hurt boxes are a little smaller than the art */
            if (overlap(p->x-PW/2+1, p->y-PH+2, p->x+PW/2-1, p->y-1, x0+2, y0+2, x1-2, y1-2))
                player_hit(z->x, z->dmg);
        }
    }
}

static void build_level(int mode) {
    level_count = 0; spike_count = 0; lantern_count = updraft_count = 0;
    G.room_w = ARENA_W; G.room_h = SCREEN_H;
    level[level_count++] = (Solid){ -40, FLOOR_Y, ARENA_W + 40, SCREEN_H + 40, 0, 0 };
    level[level_count++] = (Solid){ -40, -200, WALL_L, FLOOR_Y, 1, 0 };
    level[level_count++] = (Solid){ WALL_R, -200, ARENA_W + 40, FLOOR_Y, 1, 0 };
    if (mode == BOSS_DUMMY) {                      /* training room extras */
        level[level_count++] = (Solid){ 180, 178, 244, 188, 0, 0 };
        level[level_count++] = (Solid){ 284, 112, 310, 190, 1, 0 };
        level[level_count++] = (Solid){ 540, 150, 590, 160, 0, 0 };
        spikes[spike_count++] = (Solid){ 462, FLOOR_Y - 10, 528, FLOOR_Y, 0, 0 };
        lanterns[lantern_count++] = (Point){ 380, 120 };
        lanterns[lantern_count++] = (Point){ 450, 62 };
        updrafts[updraft_count++] = (Solid){ 100, 20, 160, FLOOR_Y, 0, 0 };
    }
}

void camera_target(float *x, float *y) {
    *x = clampf(G.p.x - SCREEN_W/2 + G.p.face * 28, 0, (float)(G.room_w - SCREEN_W));
    *y = clampf(G.p.y - 168, 0, (float)(G.room_h - SCREEN_H));
}
void camera_snap(void) { camera_target(&G.cam, &G.camy); }

void colosseum_start(int boss) {
    game_start(boss);
    G.hero = 1;
    stats_apply();
    G.p.hp = G.p.maxhp;
}

void game_start(int mode) {
    G.hero = 0; G.adventure = 0; G.mode = mode; G.screen = SC_PLAY;
    G.fight_f = 0; G.hits_taken = 0; G.hitstop = 0; G.shake = 0; G.endt = 0; G.newbest = 0;
    G.fade = 16; G.name_t = 0; G.gate_t = 0; G.fighting = 0; G.biome_t = 0; G.msg_t = 0;
    memset(G.hz, 0, sizeof G.hz); memset(G.part, 0, sizeof G.part); memset(G.foe, 0, sizeof G.foe);
    memset(G.buf, 0, sizeof G.buf); memset(G.rel, 0, sizeof G.rel);
    build_level(mode);
    player_reset();
    if (mode == BOSS_DUMMY) G.p.soul = SOUL_MAX;
    boss_reset(mode);
    camera_snap();
}

void game_init(void) {
    memset(&G, 0, sizeof G);
    G.rng = 0x9e3779b9u;
    save_defaults(&G.save);
    build_level(BOSS_WARDEN);
}

/* the Wisp Companion relic: a small bolt at whatever is near */
static void wisp_update(void) {
    if (!has(RL_WISP) || G.p.hp <= 0 || ++G.wisp_t < 80) return;
    float best = 150.0f, tx = 0;
    for (int i = 0; i < MAX_FOE; i++)
        if (G.foe[i].type && !G.foe[i].dying && fabsf(G.foe[i].x - G.p.x) < best && fabsf(G.foe[i].y - G.p.y) < 60) {
            best = fabsf(G.foe[i].x - G.p.x); tx = G.foe[i].x; }
    if (G.fighting && G.b.state != BS_DEAD && fabsf(G.b.x - G.p.x) < best) { best = 0; tx = G.b.x; }
    if (tx == 0) return;
    float dir = tx < G.p.x ? -1.0f : 1.0f;
    Hazard *h = hz_spawn(HZ_SPIRIT, G.p.x, G.p.y - 12, dir * 5.0f, 0, 12, 8, 0, 32);
    if (h) h->id = ++G.uid;
    G.wisp_t = 0;
}

static void boss_update_gated(void) {
    if (G.adventure && G.mode != BOSS_NONE && !G.fighting && G.b.state == BS_INTRO) return;  /* waiting */
    boss_update();
}

static void open_map(void) {
    G.screen = SC_MAP; G.map_biome = ROOMS[G.room].biome; G.map_px = G.map_py = 0;
}

static void play_update(void) {
    /* record presses first, so nothing is lost during hit-stop */
    for (int a = 0; a < AC_COUNT; a++) {
        uint32_t m = 1u << G.save.bind[a];
        if (G.pressed & m) G.buf[a] = BUFFER_F + 1;
        if ((G.prev & m) && !(G.held & m)) G.rel[a] = 1;
    }
    if (G.fade) G.fade--;
    if (G.hitstop) { G.hitstop--; return; }

    if (G.p.hp > 0) player_update();
    else if (G.p.state != PS_DEAD) {
        G.p.state = PS_DEAD; G.p.t = 0; G.p.slash = SL_NONE; G.p.charge = 0;
        fx_burst(G.p.x, G.p.y - 10, 40, 0xff60b0ffu, 4.0f); G.shake = 20;
    } else G.p.t++;
    player_anim();
    foes_update();                  /* also moves helpers summoned in boss duels */
    if (G.adventure) world_update();
    if (G.screen != SC_PLAY) return;
    wisp_update();
    boss_update_gated();
    hazards_update();

    for (int a = 0; a < AC_COUNT; a++) { if (G.buf[a]) G.buf[a]--; G.rel[a] = 0; }
    for (int i = 0; i < MAX_PART; i++) {
        Part *q = &G.part[i];
        if (!q->life) continue;
        q->life--; q->x += q->vx; q->y += q->vy; q->vy += 0.12f;
    }
    if (G.shake) G.shake--;

    float wx, wy; camera_target(&wx, &wy);
    G.cam += (wx - G.cam) * 0.12f; G.camy += (wy - G.camy) * 0.14f;

    if (G.adventure) return;

    if (G.mode == BOSS_DUMMY) {
        if (G.p.soul < SOUL_COST && G.frame % 6 == 0) G.p.soul++;
        if (G.p.hp <= 1) G.p.hp = HP_MAX - 2;
        return;
    }
    if (G.b.state != BS_DEAD) G.fight_f++;
    if (G.p.hp <= 0) { if (++G.endt > 80) { G.screen = SC_LOSE; G.menu = 0; G.endt = 0; } }
    else if (G.b.state == BS_DEAD) {
        if (++G.endt > 110) {
            int *best = &G.save.best[G.mode];
            if (!*best || G.fight_f < *best) { *best = G.fight_f; G.newbest = 1; G.save_dirty = 1; }
            if (G.hero && G.save.wins[G.mode] < 999) { G.save.wins[G.mode]++; G.save_dirty = 1; }
            G.screen = SC_WIN; G.menu = 0; G.endt = 0;
        }
    }
}

static void restart_fight(void) { if (G.hero) colosseum_start(G.mode); else game_start(G.mode); }

static int menu_nav(int count) {
    if (G.pressed & BT_UP)   G.menu = (G.menu + count - 1) % count;
    if (G.pressed & BT_DOWN) G.menu = (G.menu + 1) % count;
    return (G.pressed & (BT_CROSS | BT_START)) != 0;
}

/* In the controls screen, press any face button or shoulder to assign it to
   the highlighted action. The two actions swap, so nothing is left unbound. */
static void controls_update(void) {
    if (G.pressed & BT_UP)   G.menu = (G.menu + AC_COUNT) % (AC_COUNT + 1);
    if (G.pressed & BT_DOWN) G.menu = (G.menu + 1) % (AC_COUNT + 1);
    if (G.menu < AC_COUNT) {
        for (int bit = 4; bit <= 9; bit++) {
            if (!(G.pressed & (1u << bit))) continue;
            int old = G.save.bind[G.menu];
            for (int a = 0; a < AC_COUNT; a++) if (G.save.bind[a] == bit) G.save.bind[a] = (uint8_t)old;
            G.save.bind[G.menu] = (uint8_t)bit;
            G.save_dirty = 1;
            break;
        }
        if (G.pressed & BT_SELECT) {             /* default buttons; progress is kept */
            Save d; save_defaults(&d);
            memcpy(G.save.bind, d.bind, sizeof d.bind); G.save_dirty = 1; }
    }
    if ((G.pressed & BT_START) || (G.menu == AC_COUNT && (G.pressed & BT_CROSS))) {
        G.screen = G.back_screen; G.menu = 0;
    }
}

void game_update(uint32_t held) {
    G.prev = G.held; G.held = held; G.pressed = held & ~G.prev;
    G.frame++;
    switch (G.screen) {
    case SC_TITLE: {
        if (G.msg_t) G.msg_t--;
        int was = G.menu;
        int ok = menu_nav(6);
        if (G.menu != was) { G.new_arm = 0; G.msg_t = 0; }
        if (ok) {
            G.rng ^= (uint32_t)G.frame * 2654435761u; if (!G.rng) G.rng = 1;
            if (G.menu == 0) world_start(!G.save.started);
            else if (G.menu == 1) {
                if (G.save.started && !G.new_arm) G.new_arm = 1;      /* ask twice before erasing */
                else { G.new_arm = 0; world_start(1); }
            }
            else if (G.menu == 2) {
                if (G.save.bosses) { G.adventure = 0; G.hero = 0; G.screen = SC_HALL; G.menu = 0; G.msg_t = 0; }
                else { G.msg = "DEFEAT A BOSS ON YOUR JOURNEY TO OPEN IT"; G.msg_t = 150; }
            }
            else if (G.menu == 3) game_start(BOSS_DUMMY);
            else if (G.menu == 4) { G.back_screen = SC_TITLE; G.screen = SC_CONTROLS; G.menu = 0; }
            else G.quit = 1;
        }
    } break;
    case SC_HALL: {                              /* the Colosseum: rematches, forever */
        if (G.msg_t) G.msg_t--;
        if (G.pressed & BT_CIRCLE) { G.screen = SC_TITLE; G.menu = 2; break; }
        if (G.pressed & BT_TRIANGLE) {           /* change relics between fights */
            G.back_menu = G.menu; G.adventure = 0; G.hero = 1; G.screen = SC_RELICS; G.menu = 0; G.msg_t = 0;
            break;
        }
        if (menu_nav(BOSS_COUNT + 1)) {
            if (G.menu < BOSS_COUNT && !((G.save.bosses >> G.menu) & 1)) { G.msg = "NOT YET DEFEATED ON YOUR JOURNEY"; G.msg_t = 100; }
            else if (G.menu < BOSS_COUNT) { G.rng ^= (uint32_t)G.frame * 2654435761u; if (!G.rng) G.rng = 1; colosseum_start(G.menu); }
            else { G.screen = SC_TITLE; G.menu = 2; }
        }
    } break;
    case SC_PLAY:
        if (G.pressed & BT_START) { G.screen = SC_PAUSE; G.menu = 0; break; }
        if (G.pressed & BT_SELECT) {
            if (G.adventure) { open_map(); break; }
            if (G.mode == BOSS_DUMMY) { game_start(BOSS_DUMMY); break; }
        }
        play_update();
        break;
    case SC_PAUSE: {
        int ok = menu_nav(4);
        if ((G.pressed & BT_START) || (ok && G.menu == 0)) {
            G.screen = SC_PLAY; G.p.charge = 0; G.p.focus_hold = -1; memset(G.buf, 0, sizeof G.buf);
        } else if (ok) {
            if (G.menu == 1) { if (G.adventure) open_map(); else restart_fight(); }
            else if (G.menu == 2) { G.back_screen = SC_PAUSE; G.screen = SC_CONTROLS; G.menu = 0; }
            else { if (G.adventure) G.save_dirty = 1; G.screen = SC_TITLE; G.menu = 0; }
        }
    } break;
    case SC_MAP:
        if (!G.map_wide) {                                        /* scroll around */
            G.map_px = clampf(G.map_px + 4.0f * (((G.held & BT_RIGHT) != 0) - ((G.held & BT_LEFT) != 0)), -1400, 1400);
            G.map_py = clampf(G.map_py + 3.0f * (((G.held & BT_DOWN) != 0) - ((G.held & BT_UP) != 0)), -300, 300);
        }
        if (G.pressed & BT_SQUARE) { G.map_wide = !G.map_wide; G.map_px = G.map_py = 0; }
        if (G.pressed & (BT_L | BT_R)) {                          /* flip through explored areas */
            int step = (G.pressed & BT_R) ? 1 : BIOME_COUNT - 1;
            G.map_px = G.map_py = 0;
            for (int k = 0; k < BIOME_COUNT; k++) {
                G.map_biome = (G.map_biome + step) % BIOME_COUNT;
                int seen = 0;
                for (int i = 0; i < ROOM_COUNT; i++) if (ROOMS[i].biome == G.map_biome && room_visited(i)) seen = 1;
                if (seen) break;
            }
        }
        if (G.pressed & (BT_SELECT | BT_START | BT_CIRCLE)) {
            G.screen = SC_PLAY; G.p.charge = 0; G.p.focus_hold = -1; memset(G.buf, 0, sizeof G.buf);
        }
        break;
    case SC_ITEM:
        if (G.endt < 45) { G.endt++; break; }
        if (G.pressed & (BT_CROSS | BT_START)) {
            G.screen = SC_PLAY; G.p.charge = 0; G.p.focus_hold = -1; memset(G.buf, 0, sizeof G.buf);
        }
        break;
    case SC_ENDING:
        if (G.endt < 90) { G.endt++; break; }
        if (G.pressed & (BT_CROSS | BT_START)) { G.screen = SC_TITLE; G.menu = 0; }
        break;
    case SC_CONTROLS: controls_update(); break;
    case SC_RELICS: relics_update(); break;
    case SC_SHOP:
    case SC_SMITH: shop_update(); break;
    case SC_WIN:
    case SC_LOSE:
        if (G.endt < 40) { G.endt++; break; }   /* ignore mashed buttons */
        {   int hero = G.hero;
            if (menu_nav(hero ? 3 : 2)) {
                if (G.menu == 0) restart_fight();
                else if (hero && G.menu == 1) { G.screen = SC_HALL; G.menu = G.mode; G.hero = 0; }
                else { G.screen = SC_TITLE; G.menu = 0; G.hero = 0; }
            } }
        break;
    }
}
