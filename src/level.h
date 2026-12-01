#ifndef LEVEL_H
#define LEVEL_H
/* tag: 0 plain rock, or 1 + the index of a breakable secret in the room */
typedef struct { float x0, y0, x1, y1; int grip, tag; } Solid;
#define MAX_SOLID 64
#define MAX_SPIKE 4
extern Solid level[MAX_SOLID];
extern Solid spikes[MAX_SPIKE];
extern int level_count, spike_count;
/* hook lanterns and rising air in the current room */
typedef struct { float x, y; } Point;
#define MAX_LANTERN 6
#define MAX_UPDRAFT 3
extern Point lanterns[MAX_LANTERN];
extern Solid updrafts[MAX_UPDRAFT];
extern int lantern_count, updraft_count;
#endif
