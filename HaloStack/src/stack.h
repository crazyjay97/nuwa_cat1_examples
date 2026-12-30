#pragma once
#include "badge.h"

enum { EDGE = 76, HISTORY = 48, FALL_MS = 600, SLIDE_MS = 210, MAX_SCORE = 9999 };
typedef enum { TITLE, PLAY, FINISH } Phase;
typedef enum { NONE, CUT, PERFECT, REPAIR, MISS } Hit;

// Footprints use two perpendicular axes on the horizontal plane.
typedef struct { int pos[2], size[2]; } Slab;

typedef struct {
    Slab layers[HISTORY], piece;
    int score, best, streak, offset, direction, axis;
    Phase phase;
    Hit hit;
    bool record;
    uint32_t phase_ms, motion_ms, age;
} Stack;

static inline Slab top(const Stack *s) { return s->layers[s->score % HISTORY]; }
static inline Slab moving(const Stack *s) {
    Slab b = top(s);
    b.pos[s->axis] += s->offset;
    return b;
}
void stack_init(Stack *s, int best);
void stack_step(Stack *s, int dt, bool tapped);
void stack_draw(const Stack *s);
