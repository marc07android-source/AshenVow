/* The Adventure world. All room data is constant and small: only the current
   room's collision boxes and enemies exist at runtime. */
#include <math.h>
#include <string.h>
#include "world.h"
#include "foes.h"
#include "relics.h"

#define P (G.p)

const char *ability_name(int bit) {
    switch (bit) {
    case AB_DASH: return "EMBER STEP";
    case AB_WALL: return "CINDER CLAWS";
    case AB_SPELL: return "LAMP SPIRIT";
    case AB_DJUMP: return "MOTH WINGS";
    case AB_SHADE: return "DUSK CLOAK";
    case AB_SUPER: return "COMET HEART";
    case AB_GLIDE: return "ASH SAIL";
    case AB_HOOK: return "LANTERN HOOK";
    case AB_QUAKE: return "STONEBREAKER";
    }
    return "";
}

int room_visited(int r) { return (G.save.visited[r >> 5] >> (r & 31)) & 1; }
static void visit(int r) { G.save.visited[r >> 5] |= 1u << (r & 31); }
int secret_open(int id) { return (G.save.secrets[id >> 5] >> (id & 31)) & 1; }
static void open_secret(int id) { G.save.secrets[id >> 5] |= 1u << (id & 31); G.save_dirty = 1; }
static int  item_taken(int i) { return (G.save.items[i >> 5] >> (i & 31)) & 1; }
int sigil_count(void) {
    return ((G.save.bosses >> BOSS_RIME) & 1) + ((G.save.bosses >> BOSS_GRAVE) & 1) + ((G.save.bosses >> BOSS_CANTOR) & 1);
}
int seal_count(void) { return ((G.save.bosses >> BOSS_SALTKING) & 1) + ((G.save.bosses >> BOSS_TWINS) & 1); }
int gate_open(int lock) {
    switch (lock) {
    case LOCK_DJUMP: return (G.save.abil & AB_DJUMP) != 0;
    case LOCK_SUPER: return (G.save.abil & AB_SUPER) != 0;
    case LOCK_SIGILS: return sigil_count() >= 3;
    case LOCK_EMBER: return (G.save.bosses >> BOSS_FIRST) & 1;
    case LOCK_QUAKE: return (G.save.abil & AB_QUAKE) != 0;
    case LOCK_SEALS: return seal_count() >= 2;
    }
    return 1;
}

int gate_usable(const Room *r) {
    return r->gate_lock == LOCK_KNOWN ? room_visited(r->gate_to) : gate_open(r->gate_lock);
}

static void add(float x0, float y0, float x1, float y1, int grip) {
    if (level_count < MAX_SOLID) level[level_count++] = (Solid){ x0, y0, x1, y1, grip, 0 };
}

/* the two seal gates live at the end of the list so they can come and go */
static int base_count;
static void set_gates(int closed) {
    level_count = base_count;
    if (!closed) return;
    const Room *r = &ROOMS[G.room];
    if (r->door_l) add(-40, 168, WALL_L, 232, 1);
    if (r->door_r) add(G.room_w - WALL_L, 168, G.room_w + 40, 232, 1);
}

static int strikes[MAX_SECRET], struck_by[MAX_SECRET];

static void build(const Room *r) {
    level_count = 0; spike_count = 0; lantern_count = 0; updraft_count = 0;
    float W = (float)(r->gw * CELL_W), H = (float)(r->gh * CELL_H), floor_y = H - 40;
    G.room_w = (int)W; G.room_h = (int)H;
    float from_x = -40;
    for (int i = 0; i < 2; i++) {
        float x0 = r->pit[i][0], x1 = r->pit[i][1];
        if (x1 <= 0) continue;
        add(from_x, floor_y, x0, H + 40, 0);
        add(x0, H - 10, x1, H + 40, 0);
        spikes[spike_count++] = (Solid){ x0, H - 20, x1, H - 10, 0, 0 };
        from_x = x1;
    }
    add(from_x, floor_y, W + 40, H + 40, 0);
    for (int side = 0; side < 2; side++) {
        int doors = side ? r->door_r : r->door_l;
        float x0 = side ? W - WALL_L : -40, x1 = side ? W + 40 : WALL_L;
        float from = -200;
        for (int row = 0; row < r->gh; row++) {
            if (!(doors & (1 << row))) continue;
            float top = (float)(row * CELL_H + 168);
            add(x0, from, x1, top, 1);
            from = top + 64;
        }
        if (from < floor_y) add(x0, from, x1, floor_y, 1);
    }
    for (int i = 0; i < r->nplat; i++)
        add(r->plat[i].x0, r->plat[i].y0, r->plat[i].x1, r->plat[i].y1, r->plat[i].grip);
    for (int i = 0; i < r->nsec; i++) {          /* walls and floors not yet broken */
        const Secret *s = &r->sec[i];
        if (s->type == SEC_VEIL || secret_open(s->id) || level_count >= MAX_SOLID) continue;
        add(s->x0, s->y0, s->x1, s->y1, 0);
        level[level_count - 1].tag = i + 1;
    }
    for (int i = 0; i < r->nanchor && i < MAX_LANTERN; i++)
        lanterns[lantern_count++] = (Point){ r->anchor[i].x, r->anchor[i].y };
    for (int i = 0; i < r->nvent && i < MAX_UPDRAFT; i++)
        updrafts[updraft_count++] = (Solid){ r->vent[i].x0, r->vent[i].y0, r->vent[i].x1, r->vent[i].y1, 0, 0 };
    base_count = level_count;
}

static void break_secret(int i) {
    const Room *r = &ROOMS[G.room];
    const Secret *s = &r->sec[i];
    open_secret(s->id);
    for (int k = 0; k < 5; k++)
        fx_burst(s->x0 + (s->x1 - s->x0) * (k + 0.5f) / 5, (s->y0 + s->y1) * 0.5f, 7, 0xff8090a0u, 3.5f);
    G.shake = 16; G.hitstop = 6; G.msg = "THE STONE GIVES WAY"; G.msg_t = 100;
    build(r);
}

void world_strike(float x0, float y0, float x1, float y1, int slash_id) {
    const Room *r = &ROOMS[G.room];
    for (int k = 0; k < level_count; k++) {
        const Solid *s = &level[k];
        int i = s->tag - 1;
        if (i < 0 || r->sec[i].type != SEC_CRACK || struck_by[i] == slash_id) continue;
        if (!overlap(x0, y0, x1, y1, s->x0, s->y0, s->x1, s->y1)) continue;
        struck_by[i] = slash_id;
        fx_burst(clampf((x0 + x1) / 2, s->x0, s->x1), (y0 + y1) / 2, 10, 0xff90a0b0u, 2.8f);
        G.hitstop = 3; G.shake = 5;
        if (++strikes[i] >= 3) { break_secret(i); return; }
    }
}

int world_dive_break(float x, float y) {
    const Room *r = &ROOMS[G.room];
    for (int k = 0; k < level_count; k++) {
        const Solid *s = &level[k];
        int i = s->tag - 1;
        if (i < 0 || r->sec[i].type != SEC_SLAB) continue;
        if (x + PW / 2 > s->x0 && x - PW / 2 < s->x1 && y > s->y0 - 2 && y < s->y0 + 3) { break_secret(i); return 1; }
    }
    return 0;
}

static void find_veils(const Room *r) {
    for (int i = 0; i < r->nsec; i++) {
        const Secret *s = &r->sec[i];
        if (s->type != SEC_VEIL || secret_open(s->id)) continue;
        if (overlap(P.x - PW/2, P.y - PH, P.x + PW/2, P.y, s->x0 + 3, s->y0 + 3, s->x1 - 3, s->y1 - 3)) {
            open_secret(s->id); G.msg = "A HIDDEN WAY"; G.msg_t = 100;
            fx_burst(P.x, P.y - 12, 24, 0xffd0e8ffu, 2.5f);
        }
    }
}

static void spawn_foes(const Room *r) {
    memset(G.foe, 0, sizeof G.foe);
    for (int i = 0; i < r->nfoe && i < MAX_FOE; i++) {
        if ((G.save.slain[G.room] >> i) & 1) continue;
        foe_spawn(&G.foe[i], r->foe[i].type - 1, r->foe[i].x, r->foe[i].y);
        G.foe[i].slot = i + 1;
    }
}

void world_load(int id) {
    const Room *r = &ROOMS[id];
    int old_biome = ROOMS[G.room].biome;
    G.room = id;
    memset(strikes, 0, sizeof strikes); memset(struck_by, 0, sizeof struck_by);
    build(r);
    spawn_foes(r);
    memset(G.hz, 0, sizeof G.hz); memset(G.part, 0, sizeof G.part);
    G.fighting = 0; G.gate_t = 0;
    int alive = r->boss != BOSS_NONE && !((G.save.bosses >> r->boss) & 1);
    G.mode = alive ? r->boss : BOSS_NONE;
    if (alive) boss_reset(r->boss);
    else { memset(&G.b, 0, sizeof G.b); G.b.kind = BOSS_NONE; G.b.state = BS_DEAD; G.b.t = 1000; }
    visit(id);
    G.name_t = 150; G.msg_t = 0;
    if (r->biome != old_biome) G.biome_t = 170;
}

static const int REWARD[BOSS_COUNT] = { AB_DASH, AB_WALL, AB_DJUMP, AB_SHADE, AB_SUPER, 0, 0, 0, 0,
                                        AB_GLIDE, AB_HOOK, AB_QUAKE, 0, 0, 0, 0, 0 };
static const int PAY[BOSS_COUNT] = { 120, 180, 240, 300, 360, 420, 420, 420, 600,
                                     700, 800, 900, 1000, 1000, 0, 700, 900 };
/* the hidden bosses guard a relic each */
static int boss_relic(int kind) { return kind == BOSS_SCRIBE ? RL_EDGE : kind == BOSS_TYRANT ? RL_WING : -1; }

/* Called on the killing blow. Everything is banked at once, so quitting during
   the death animation can neither bring the boss back nor lose its reward. */
void world_boss_slain(int kind) {
    if ((G.save.bosses >> kind) & 1) return;
    G.save.bosses |= 1 << kind;
    G.save.cinders += PAY[kind];
    G.save.abil |= REWARD[kind];
    if (boss_relic(kind) >= 0) G.save.owned |= 1u << boss_relic(kind);
    if (kind == BOSS_FIRST) G.save.finished = 1;
    if (kind == BOSS_UNDERVOW) G.save.completed = 1;
    G.save_dirty = 1; G.save_now = 1;
}

static void respawn_at_bench(void) {
    int abil = G.save.abil;
    world_load(G.save.bench_room);
    player_reset();
    P.abil = abil;
    stats_apply(); P.airjump = stat_airjumps(abil); P.hp = P.maxhp;
    P.x = (float)ROOMS[G.room].bench_x; P.y = (float)(G.room_h - 40);
    P.safe_x = P.x; P.safe_y = P.y; P.state = PS_SIT; P.t = 0;
    for (int i = 0; i < 5; i++) { P.sc_x[i] = P.x; P.sc_y[i] = P.y - 11; }
    G.fade = 30; G.endt = 0;
    camera_snap();
}

static int start_room(void) { return 0; }

void world_start(int fresh) {
    if (fresh) {                      /* wipe the journey; keep buttons and best times */
        Save keep = G.save;
        save_defaults(&G.save);
        memcpy(G.save.bind, keep.bind, sizeof keep.bind);
        memcpy(G.save.best, keep.best, sizeof keep.best);
        G.save.started = 1; G.save.bench_room = start_room(); G.save.drop_room = -1;
        G.save_dirty = 1;
    }
    G.adventure = 1; G.screen = SC_PLAY;
    G.hitstop = G.shake = 0; G.hits_taken = 0; G.newbest = 0;
    memset(G.buf, 0, sizeof G.buf); memset(G.rel, 0, sizeof G.rel);
    G.room = G.save.bench_room;
    respawn_at_bench();
    G.biome_t = 170;
}

void world_grant(int ab) {
    G.save.abil |= ab; P.abil |= ab;
    if (ab == AB_DJUMP) P.airjump = stat_airjumps(P.abil);
    if (ab == AB_SPELL) P.soul = P.maxsoul;
    G.item_kind = IT_ABILITY; G.item = ab; G.screen = SC_ITEM; G.endt = 0; G.save_dirty = 1;
}

void world_spike_hit(void) {
    if (!G.god) { P.hp--; G.hits_taken++; }
    fx_burst(P.x, P.y - 10, 20, 0xff202020u, 3.0f);
    G.shake = 14;
    if (P.hp <= 0) return;                       /* normal death handles it */
    P.x = P.safe_x; P.y = P.safe_y; P.vx = P.vy = 0;
    P.state = PS_HURT; P.t = 0; P.hurt_inv = 70; P.slash = SL_NONE; P.charge = 0; P.jumping = 0;
    for (int i = 0; i < 5; i++) { P.sc_x[i] = P.x; P.sc_y[i] = P.y - 11; }
    G.fade = 26;
    camera_snap();
}

static int find_room(int cx, int cy) {
    for (int i = 0; i < ROOM_COUNT; i++) {
        const Room *r = &ROOMS[i];
        if (r->biome == ROOMS[G.room].biome && cx >= r->gx && cx < r->gx + r->gw && cy >= r->gy && cy < r->gy + r->gh) return i;
    }
    return -1;
}

static void try_transition(void) {
    int side = P.x < 5 ? -1 : P.x > G.room_w - 5 ? 1 : 0;
    if (!side) return;
    const Room *r = &ROOMS[G.room];
    int row = (int)(P.y - 1) / CELL_H;
    int next = find_room(side < 0 ? r->gx - 1 : r->gx + r->gw, r->gy + row);
    if (next < 0) { P.x = side < 0 ? 5.0f : (float)(G.room_w - 5); return; }
    float world_y = P.y + (float)(r->gy * CELL_H);
    world_load(next);
    P.y = world_y - (float)(ROOMS[next].gy * CELL_H);
    P.x = side < 0 ? (float)(G.room_w - 24) : 24.0f;
    P.safe_x = side < 0 ? (float)(G.room_w - 40) : 40.0f;
    P.safe_y = (float)(((int)(P.y - 1) / CELL_H) * CELL_H + 232);
    if (P.state == PS_SUPER) { P.state = PS_NORMAL; P.t = 0; }
    for (int i = 0; i < 5; i++) { P.sc_x[i] = P.x; P.sc_y[i] = P.y - 11; }
    for (int i = 0; i < 4; i++) P.trail_a[i] = 0;
    G.fade = 16;
    camera_snap();
}

/* remember solid footing that is well away from any spikes */
static void track_safe_ground(void) {
    if (!P.ground || P.state != PS_NORMAL) return;
    for (int i = 0; i < spike_count; i++)
        if (P.x > spikes[i].x0 - 28 && P.x < spikes[i].x1 + 28) return;
    if (P.x < 30 || P.x > G.room_w - 30) return;
    P.safe_x = P.x; P.safe_y = P.y;
}

static void travel_gate(const Room *r) {
    int to = r->gate_to;
    const Room *d = &ROOMS[to];
    world_load(to);
    P.x = (float)d->gate_x; P.y = (float)(G.room_h - 40); P.vx = P.vy = 0;
    P.safe_x = P.x; P.safe_y = P.y; P.state = PS_NORMAL; P.charge = 0; P.slash = SL_NONE;
    for (int i = 0; i < 5; i++) { P.sc_x[i] = P.x; P.sc_y[i] = P.y - 11; }
    for (int i = 0; i < 4; i++) P.trail_a[i] = 0;
    G.fade = 30; G.save_dirty = 1;
    camera_snap();
}

static int near_floor(float x) { return fabsf(P.x - x) < 20 && P.y > G.room_h - 48; }

/* benches, merchants, doors and pickups. Returns 1 if the screen changed. */
static int interact(const Room *r) {
    int up = (G.pressed & BT_UP) && P.state == PS_NORMAL && P.ground && !act_held(AC_ATTACK);
    if (P.state == PS_SIT && P.t > 8 && (G.pressed & BT_TRIANGLE)) {
        G.screen = SC_RELICS; G.menu = 0; G.msg_t = 0; return 1;
    }
    if (up && r->npc != NPC_NONE && near_floor(r->npc_x)) {
        G.screen = r->npc == NPC_SMITH ? SC_SMITH : SC_SHOP; G.menu = 0; G.msg_t = 0; P.vx = 0; return 1;
    }
    if (up && r->bench_x && near_floor(r->bench_x)) {
        P.state = PS_SIT; P.t = 0; P.x = (float)r->bench_x; P.vx = 0; P.charge = 0; P.slash = SL_NONE;
        P.hp = P.maxhp; P.ward_t = 0; G.save.bench_room = G.room; G.save_dirty = 1; G.save_now = 1;
        memset(G.save.slain, 0, sizeof G.save.slain);     /* resting wakes the world */
        spawn_foes(r);
        G.msg = "RESTED. THE CREATURES STIR AGAIN."; G.msg_t = 150;
        fx_burst(P.x, P.y - 12, 24, 0xff90e0ffu, 2.0f);
    } else if (up && r->gate_to >= 0 && near_floor(r->gate_x)) {
        if (gate_usable(r)) { travel_gate(r); return 1; }
        G.msg = r->gate_lock == LOCK_SIGILS ? "SEALED. THREE SIGILS ARE NEEDED."
              : r->gate_lock == LOCK_SEALS ? "SEALED. TWO DEEP SEALS ARE NEEDED."
              : r->gate_lock == LOCK_EMBER ? "IT WILL OPEN WHEN THE FIRST EMBER FALLS."
              : r->gate_lock == LOCK_KNOWN ? "BARRED FROM THE OTHER SIDE."
              : r->gate_lock == LOCK_QUAKE ? "RUBBLE. SOMETHING HEAVIER COULD BREAK IT."
              : "THE DOOR DOES NOT KNOW YOU YET.";
        G.msg_t = 120;
    }
    if (r->item_kind && !item_taken(r->item_id) &&
        fabsf(P.x - r->item_x) < 16 && fabsf(P.y - r->item_y) < 26) {
        G.save.items[r->item_id >> 5] |= 1u << (r->item_id & 31);
        pickup(r->item_kind, r->item_arg);
        return 1;
    }
    /* take back the cinders you dropped */
    if (G.save.drop_amt && G.save.drop_room == G.room &&
        fabsf(P.x - G.save.drop_x) < 18 && fabsf(P.y - G.save.drop_y) < 30) {
        G.save.cinders += G.save.drop_amt; G.save.drop_amt = 0; G.save_dirty = 1;
        fx_burst(P.x, P.y - 14, 24, 0xff50c8ffu, 3.0f);
    }
    return 0;
}

void world_update(void) {
    const Room *r = &ROOMS[G.room];
    G.save.play_f++;
    if (G.name_t) G.name_t--;
    if (G.biome_t) G.biome_t--;
    if (G.msg_t) G.msg_t--;

    if (P.hp <= 0) {                               /* death: back to the last bench */
        if (P.state == PS_DEAD && P.t > 80) {
            if (G.save.cinders) {                  /* half your cinders stay where you fell */
                G.save.drop_amt = G.save.cinders / 2; G.save.cinders -= G.save.drop_amt;
                G.save.drop_room = G.room; G.save.drop_x = (int)P.safe_x; G.save.drop_y = (int)P.safe_y;
            }
            memset(G.save.slain, 0, sizeof G.save.slain);  /* you wake on a bench */
            G.save_dirty = 1;
            respawn_at_bench();
        }
        return;
    }

    track_safe_ground();
    find_veils(r);
    if (!G.fighting && interact(r)) return;
    r = &ROOMS[G.room];

    if (G.mode != BOSS_NONE) {
        if (!G.fighting && P.x > 70 && P.x < G.room_w - 70) {
            G.fighting = 1; G.fight_f = 0; G.shake = 10;
            G.b.x = P.x < G.room_w / 2 ? 500.0f : 140.0f;   /* appear across the room */
            G.b.face = P.x < G.b.x ? -1 : 1;
            set_gates(1);
        }
        if (G.fighting && G.b.state == BS_DEAD && G.b.t > 120) {
            int kind = G.b.kind;
            G.fighting = 0; G.mode = BOSS_NONE; G.b.kind = BOSS_NONE; G.b.t = 1000;
            set_gates(0);
            memset(G.hz, 0, sizeof G.hz); memset(G.foe, 0, sizeof G.foe);
            if (REWARD[kind]) world_grant(REWARD[kind]);
            else if (kind == BOSS_FIRST || kind == BOSS_UNDERVOW) { G.item = kind; G.screen = SC_ENDING; G.endt = 0; }
            else if (boss_relic(kind) >= 0) { G.item_kind = IT_RELIC; G.item = boss_relic(kind); G.screen = SC_ITEM; G.endt = 0; stats_apply(); }
            else { G.item_kind = IT_NONE; G.item = kind; G.screen = SC_ITEM; G.endt = 0; }   /* sigil or seal */
            return;
        }
    }
    if (G.fighting && G.gate_t < 16) G.gate_t++;
    if (!G.fighting) try_transition();
}
