#ifndef WORLD_H
#define WORLD_H
#include "game.h"
#include "level.h"
#define CELL_W 640
#define CELL_H 272
#define MAX_PLAT 44
#define MAX_SECRET 3
#define MAX_ANCHOR 6
#define MAX_VENT 3
#define MAX_ROOMS SAVE_ROOMS
#define SHAPE_ROWS 12
typedef struct { short x0, y0, x1, y1, grip; } Block;   /* compact form of a Solid */
/* secrets: a cracked wall (strike it), a false wall (walk through it) or a
   cracked floor (break it with the Stonebreaker dive) */
enum { SEC_NONE, SEC_CRACK, SEC_VEIL, SEC_SLAB };
typedef struct { short x0, y0, x1, y1; unsigned char type, id; } Secret;
typedef struct { short x, y; } Anchor;               /* a lantern the hook can catch */
typedef struct { short x0, y0, x1, y1; } Vent;       /* rising air: glide to ride it */

typedef struct { short type, x, y; } FoeDef;         /* type = species + 1 */
enum { IT_NONE, IT_ABILITY, IT_RELIC, IT_SHARD, IT_VESSEL, IT_WICK, IT_ORE, IT_CINDERS };
enum { NPC_NONE, NPC_MERCHANT, NPC_SMITH };
enum { LOCK_NONE, LOCK_DJUMP, LOCK_SUPER, LOCK_SIGILS, LOCK_EMBER, LOCK_QUAKE, LOCK_SEALS, LOCK_KNOWN };

typedef struct {
    const char *name;
    unsigned char biome;
    signed char gx, gy, gw, gh;       /* position and size on the biome's map */
    unsigned char door_l, door_r;     /* one bit per cell row, bit 0 = top */
    unsigned char boss;               /* BOSS_NONE if there is none */
    short bench_x;                    /* 0 = no bench; always on the bottom floor */
    unsigned char item_kind, item_arg, item_id; short item_x, item_y;
    unsigned char npc; short npc_x;
    short gate_to; unsigned char gate_lock; short gate_x;   /* gate_to = room, -1 none */
    short pit[2][2];                  /* spike pits cut in the bottom floor */
    unsigned char nplat; Block plat[MAX_PLAT];
    unsigned char nfoe;  FoeDef foe[MAX_FOE];
    unsigned int shape[SHAPE_ROWS];   /* map outline: bit = open 80x68 tile */
    unsigned char nsec;    Secret sec[MAX_SECRET];
    unsigned char nanchor; Anchor anchor[MAX_ANCHOR];
    unsigned char nvent;   Vent vent[MAX_VENT];
} Room;

extern const Room ROOMS[];
extern const int ROOM_COUNT;
extern const char *const BIOME_NAME[BIOME_COUNT];

void world_start(int fresh);
void world_load(int room);
void world_update(void);
void world_spike_hit(void);
void world_boss_slain(int kind);
void world_grant(int ability);
int  room_visited(int r);
int  gate_open(int lock);
int  gate_usable(const Room *r);       /* gate_open, plus one-sided shortcuts */
int  sigil_count(void);
int  seal_count(void);
int  secret_open(int id);
void world_strike(float x0, float y0, float x1, float y1, int slash_id);   /* blade against cracked walls */
int  world_dive_break(float x, float y);   /* the dive against cracked floors */
const char *ability_name(int bit);
#endif
