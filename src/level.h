#ifndef LEVEL_H
#define LEVEL_H
typedef struct { float x0, y0, x1, y1; int grip; } Solid;
#define MAX_SOLID 48
#define MAX_SPIKE 4
extern Solid level[MAX_SOLID];
extern Solid spikes[MAX_SPIKE];
extern int level_count, spike_count;
#endif
