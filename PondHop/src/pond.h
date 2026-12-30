#pragma once
#include "badge.h"
#include "effects.h"

enum { VOLUME_X = 296, VOLUME_Y = 98, VOLUME_RADIUS = 48 };
enum { LIMIT = 9999, REACH = 220, MS_PER_UNIT = 5, BULLSEYE = 9,
       PAN_MS = 375, SPLASH_MS = 575, REPLAY_MS = 350 };

typedef enum { TITLE, READY, CHARGE, AIR, PAN, SPLASH, RESULT } Phase;
typedef struct {
    int gap, dir, radius;
} Target;

typedef struct {
    Phase phase;
    Effect sound;
    Volume level;
    int age, clock, held, flight, home;
    Target target, next;
    int score, best, chain, award;
    bool record, down, adjusting;
    uint32_t seed;
} Pond;

static inline int distance_held(const Pond *g) { return g->held / MS_PER_UNIT; }
/* Along the diagonal path the edge is about 0.74 radii from the centre. */
static inline int margin(int radius) { return radius * 3 / 4; }
void pond_init(Pond *g, int best);
void pond_step(Pond *g, int ms, bool down, bool touched);
void pond_input(Pond *g, int ms, bool down, bool touched, int x, int y);
void pond_cycle_volume(Pond *g);
void pond_intro(int ms);
void pond_draw(const Pond *g);
