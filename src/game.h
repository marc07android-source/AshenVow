#ifndef GAME_H
#define GAME_H
#include <stdint.h>

#define SCREEN_W 480
#define SCREEN_H 272
#define ARENA_W  640
#define FLOOR_Y  232.0f
#define WALL_L   16.0f
#define WALL_R   (ARENA_W - 16.0f)

/* physical buttons (the platform layer fills these) */
enum { BT_UP=1, BT_DOWN=2, BT_LEFT=4, BT_RIGHT=8, BT_CROSS=16, BT_CIRCLE=32,
       BT_SQUARE=64, BT_TRIANGLE=128, BT_L=256, BT_R=512, BT_START=1024, BT_SELECT=2048 };
/* remappable actions */
enum { AC_JUMP, AC_ATTACK, AC_DASH, AC_FOCUS, AC_CAST, AC_SUPER, AC_COUNT };

/* ---- player tuning: pixels and frames at 60 Hz. Edit to change the feel. ---- */
#define PW 10.0f
#define PH 20.0f
#define RUN_SPEED     2.5f
#define JUMP_V        5.6f
#define DJUMP_V       5.0f
#define GRAVITY       0.30f
#define APEX_GRAVITY  0.19f
#define FALL_MAX      6.0f
#define JUMP_CUT      0.40f
#define COYOTE_F      6
#define BUFFER_F      8
#define DASH_SPEED    6.4f
#define DASH_F        12
#define DASH_CD       22
#define SHADE_CD      90
#define WALL_SLIDE    1.5f
#define WALL_JUMP_VX  3.2f
#define WALL_LOCK_F   9
#define ATTACK_F      18
#define ATTACK_ACTIVE 7
#define POGO_V        5.0f
#define CHARGE_F      45
#define SUPER_F       40
#define SUPER_SPEED   7.5f
#define FOCUS_TAP_F   12
#define FOCUS_F       48
#define SOUL_MAX      99
#define SOUL_COST     33
#define SOUL_GAIN     11
#define HP_MAX        6              /* before heart shards and relics */

enum { PS_NORMAL, PS_DASH, PS_FOCUS, PS_CAST, PS_DIVE, PS_SCREAM, PS_SUPERCHARGE, PS_SUPER, PS_HURT, PS_CYCLONE, PS_SIT, PS_DEAD, PS_ZIP };
/* abilities (all unlocked outside Adventure). The last three belong to Act II. */
enum { AB_DASH=1, AB_WALL=2, AB_SPELL=4, AB_DJUMP=8, AB_SHADE=16, AB_SUPER=32,
       AB_GLIDE=64, AB_HOOK=128, AB_QUAKE=256, AB_ALL=511 };
#define AB_ACT1 63
#define GLIDE_FALL    1.1f
#define HOOK_RANGE    124.0f
#define HOOK_SPEED    7.5f
enum { SL_NONE, SL_SIDE, SL_UP, SL_DOWN, SL_GREAT };

typedef struct {
    float x, y, vx, vy;              /* x = centre, y = feet */
    int face, state, t;
    int ground, wall;                /* wall: -1 left, +1 right */
    int coyote, wallcoyote, lastwall, walllock;
    int jumping, airjump, airdash;
    int dashcd, shadecd, shade;
    int slash, slash_t, slash_id, charge;
    int focus_hold, hurt_inv;
    int hp, soul, abil;
    int maxhp, maxsoul;
    float safe_x, safe_y;            /* where spikes send you back to */
    float hook_x, hook_y;            /* Lantern Hook target */
    int gliding, ward_t, combo;      /* Stone Heart recharge, Keen Edge counter */
    int free_dive;                   /* a Stonebreaker drop: no soul, no shield */
    /* animation only */
    float stride, sc_x[5], sc_y[5], trail_x[4], trail_y[4];
    int trail_a[4], trail_n, land_t, turn_t, last_face;
} Player;

#define MAX_FOE 7
typedef struct {
    int type, hp, flash, dying, hit_id[4], face, state, t, cool;   /* type = species + 1 */
    int slot;                        /* 1 + place in the room table, 0 = summoned */
    float x, y, vx, vy, home_x, home_y;
} Foe;

enum { HZ_NONE, HZ_SHOCK, HZ_ORB, HZ_NEEDLE, HZ_ROCK, HZ_PILLAR, HZ_BURST, HZ_SPIRIT, HZ_DIVEWAVE,
       HZ_BOLT, HZ_LOB, HZ_BEAM, HZ_BOOMER, HZ_ERUPT, HZ_DRIFT,
       HZ_SEEK, HZ_BLADE };
/* colour styles, one per biome */
enum { ST_EMBER, ST_SLAG, ST_THREAD, ST_BRINE, ST_SPORE, ST_FROST, ST_BONE, ST_CHOIR, ST_THRONE,
       ST_INK, ST_WIND, ST_BRASS, ST_SALT, ST_MIRROR, ST_VOID, ST_COUNT };
#define MAX_HAZ 64
typedef struct { int type, t, warn, life, id, style, dmg; float x, y, vx, vy, w, h; } Hazard;

/* For the first BIOME_COUNT bosses, boss number == number of the biome it
   guards. The two after those are hidden bosses. */
enum { BOSS_WARDEN, BOSS_BELLOWS, BOSS_NEEDLE, BOSS_BRINE, BOSS_MATRON, BOSS_RIME, BOSS_GRAVE,
       BOSS_CANTOR, BOSS_FIRST,
       BOSS_INDEX, BOSS_ROC, BOSS_ORRERY, BOSS_SALTKING, BOSS_TWINS, BOSS_UNDERVOW,
       BOSS_SCRIBE, BOSS_TYRANT,
       BOSS_DUMMY, BOSS_NONE };
#define BOSS_COUNT 17
#define BIOME_COUNT 15
#define ACT1_BIOMES 9
static inline int boss_biome(int k) { return k == BOSS_SCRIBE ? 9 : k == BOSS_TYRANT ? 10 : k; }
enum { BS_INTRO, BS_IDLE, BS_STAGGER, BS_DEAD,
       BS_LEAP, BS_CHARGE, BS_SMASH, BS_ROAR,          /* warden */
       BS_LUNGE, BS_DIVE, BS_THROW, BS_BURST,          /* needle */
       BS_VOLLEY, BS_PILLARS, BS_TELEPORT, BS_SWOOP,   /* cantor */
       BS_MOVE,                                        /* shared move library */
       BS_COUNT };

typedef struct {
    int kind, state, t, step, phase, face, last;
    float x, y, vx, vy, w, h, tx, ty;
    int hp, hpmax, poise, flash, hit_id[4];
    int move, hidden, count;
} Boss;

#define MAX_PART 64
#define SAVE_ROOMS 320
#define SAVE_WORDS (SAVE_ROOMS / 32)
typedef struct { float x, y, vx, vy; int life; uint32_t col; } Part;

enum { SC_TITLE, SC_PLAY, SC_PAUSE, SC_CONTROLS, SC_WIN, SC_LOSE, SC_MAP, SC_ITEM, SC_ENDING,
       SC_HALL, SC_RELICS, SC_SHOP, SC_SMITH };

typedef struct {
    uint32_t magic; uint8_t bind[AC_COUNT]; uint8_t pad[2]; int best[BOSS_COUNT];
    /* adventure progress */
    int started, abil, bosses, bench_room, play_f, finished;
    uint32_t visited[SAVE_WORDS], items[SAVE_WORDS];  /* one bit per room / per pickup */
    uint32_t secrets[SAVE_WORDS];             /* walls broken and hidden ways found */
    uint32_t owned, equip;                    /* relics */
    int shards, vessels, wicks, ore, temper, cinders, sold;
    int drop_room, drop_x, drop_y, drop_amt;  /* cinders left where you fell */
    uint8_t slain[SAVE_ROOMS];                /* per room: one bit per enemy, until you rest */
    uint16_t wins[BOSS_COUNT];                /* Colosseum victories */
    int completed;                            /* Act II finished */
} Save;

/* The layout written by versions 3 and 4. Version 3 stopped before slain[]. */
typedef struct {
    uint32_t magic; uint8_t bind[AC_COUNT]; uint8_t pad[2]; int best[9];
    int started, abil, bosses, bench_room, play_f, finished;
    uint32_t visited[4], items[4];
    uint32_t owned, equip;
    int shards, vessels, wicks, ore, temper, cinders, sold;
    int drop_room, drop_x, drop_y, drop_amt;
    uint8_t slain[128];
    uint16_t wins[9];
} SaveV4;
#define SAVE_V3_SIZE 156
#define SAVE_V4_SIZE ((int)sizeof(SaveV4))

typedef struct {
    int screen, back_screen, menu, mode;      /* mode = BOSS_* */
    uint32_t held, prev, pressed;
    int buf[AC_COUNT];                        /* input buffer per action */
    int rel[AC_COUNT];                        /* release latched through hitstop */
    int frame, fight_f, hits_taken, hitstop, shake, endt, newbest;
    float cam, camy;
    int adventure, room, room_w, room_h, fade, name_t, gate_t, fighting, item, item_kind, new_arm;
    int map_biome, biome_t, msg_t, wisp_t, map_wide;
    float map_px, map_py;                     /* how far the map is scrolled */
    const char *msg;
    int save_now;                             /* write even during play (benches) */
    Foe foe[MAX_FOE];
    Player p;
    Boss b;
    Hazard hz[MAX_HAZ];
    Part part[MAX_PART];
    int part_next, uid;
    uint32_t rng;
    Save save;
    int save_dirty, quit;
    int hero;                                 /* Colosseum: fight with your own upgrades */
    int back_menu;                            /* Colosseum cursor while choosing relics */
    int god;                                  /* tests only */
} Game;

extern Game G;

void game_init(void);
void game_update(uint32_t held);
void game_draw(void);
void game_start(int mode);
void save_defaults(Save *s);
int  save_valid(const Save *s);
int  save_load(const void *data, int size);  /* reads this version's or a v3 file */
void colosseum_start(int boss);

/* shared between player / boss / game */
void player_reset(void);
void player_update(void);
void player_hurt(float from_x);
void player_hit(float from_x, int dmg);
int  player_invulnerable(void);
int  player_slash_box(float *x0, float *y0, float *x1, float *y1);
void boss_reset(int kind);
void boss_update(void);
int  boss_damage(int dmg, int channel, int id, int poise);
Hazard *hz_spawn(int type, float x, float y, float vx, float vy, float w, float h, int warn, int life);
void fx_burst(float x, float y, int n, uint32_t col, float speed);
int  rnd(int n);
int  act_held(int a);
int  act_take(int a);
const char *button_name(int bit_index);
void camera_snap(void);
void camera_target(float *x, float *y);
int  foes_hit(float x0, float y0, float x1, float y1, int dmg, int channel, int id);
void player_anim(void);
void title_menu(void);

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int overlap(float ax0,float ay0,float ax1,float ay1,float bx0,float by0,float bx1,float by1) {
    return ax0 < bx1 && ax1 > bx0 && ay0 < by1 && ay1 > by0;
}
#endif
