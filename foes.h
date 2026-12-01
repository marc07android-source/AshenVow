#ifndef FOES_H
#define FOES_H
#include "game.h"
enum { FB_WALKER, FB_CHARGER, FB_HOPPER, FB_FLYER, FB_DIVER, FB_SHOOTER, FB_LOBBER, FB_RINGER,
       FB_BOMBER, FB_GUARD, FB_BURSTER, FB_BLINKER, FB_ERUPTER,
       FB_SPLITTER, FB_STALKER, FB_TURRET, FB_ROLLER, FB_MENDER, FB_COUNT };
enum { SH_BEETLE, SH_HUSK, SH_WING, SH_BLOB, SH_PLANT, SH_SKULL, SH_SHARD, SH_WISP,
       SH_TOME, SH_COG, SH_EYE, SH_MASK };
typedef struct {
    const char *name; unsigned char beh, shape, hp, style;
    uint32_t body, trim;
} Species;
#define SPECIES_COUNT 60
extern const Species SPECIES[SPECIES_COUNT];
void foe_spawn(Foe *f, int species, float x, float y);
void foes_update(void);
int  beh_flies(int beh);
#endif
