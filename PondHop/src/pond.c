#include "pond.h"

static void enter(Pond *g, Phase phase)
{
    if (phase == CHARGE) g->sound = WIND1;
    if (phase == AIR) g->sound = JUMP;
    if (phase == SPLASH) g->sound = WATER;
    if (phase == PAN) g->sound = g->chain ? (Effect)(HIT1 + g->chain - 1) : LEAF;
    g->phase = phase;
    g->age = 0;
}

void pond_init(Pond *g, int best)
{
    *g = (Pond){
        .phase = TITLE, .level = HIGH_SOUND, .best = clamp(best, 0, LIMIT),
        .target = {130, 1, 51}, .home = 56
    };
}

static Target new_target(Pond *g)
{
    uint32_t r = g->seed = g->seed * 1664525u + 1013904223u;
    int level = min2(16, g->score / 3);
    return (Target){
        .gap = 99 + (int)((r >> 8) % (60 + level)),
        .dir = (r >> 31) ? 1 : -1,
        .radius = 49 - level + (int)((r >> 24) % 5)
    };
}

static void land(Pond *g)
{
    int d = distance_held(g);
    int error = mag(d - g->target.gap);
    if (d <= margin(g->home)) {
        enter(g, READY);  // A tiny tap just bounces in place.
    } else if (error > margin(g->target.radius)) {
        enter(g, SPLASH);
    } else {
        g->chain = error <= BULLSEYE ? min2(5, g->chain + 1) : 0;
        g->award = 1 + g->chain;
        g->score = min2(LIMIT, g->score + g->award);
        if (g->score > g->best) {
            g->best = g->score;
            g->record = true;
        }
        g->next = new_target(g);
        enter(g, PAN);
    }
}

void pond_step(Pond *g, int ms, bool down, bool touched)
{
    g->sound = QUIET;
    bool press = touched || (down && !g->down);
    g->down = down;
    g->clock = (g->clock + ms) % 36000;
    g->age = min2(60000, g->age + ms);
    if (g->phase == TITLE || (g->phase == RESULT && g->age >= REPLAY_MS)) {
        if (!press) return;
        int clock = g->clock;
        Volume level = g->level;
        pond_init(g, g->best);
        g->level = level;
        g->clock = clock;
        g->seed = clock + 73;
        g->down = down;
        enter(g, READY);
    }
    if (g->phase == READY && press) {
        g->held = 0;
        enter(g, CHARGE);
    }
    if (g->phase == CHARGE) {
        int tick = g->held / 180;
        g->held = min2(REACH * MS_PER_UNIT, g->age);
        if (g->held / 180 > tick && tick < 5) g->sound = (Effect)(WIND2 + tick);
        if (!down) {
            g->flight = 250 + distance_held(g);
            enter(g, AIR);
        }
    } else if (g->phase == AIR && g->age >= g->flight) {
        land(g);
    } else if (g->phase == PAN && g->age >= PAN_MS) {
        g->home = g->target.radius;
        g->target = g->next;
        if (g->score == LIMIT) enter(g, RESULT);
        else if (down) {
            g->held = 0;
            enter(g, CHARGE);
        } else enter(g, READY);
    } else if (g->phase == SPLASH && g->age >= SPLASH_MS) {
        enter(g, RESULT);
    }
}

void pond_cycle_volume(Pond *g)
{
    g->level = g->level == HIGH_SOUND ? MUTED : (Volume)(g->level + 1);
    g->sound = g->level == MUTED ? QUIET : WIND4;
}

// Consume the entire speaker gesture, even if the finger moves off the icon.
void pond_input(Pond *g, int ms, bool down, bool touched, int x, int y)
{
    bool menu = g->phase == TITLE || g->phase == RESULT;
    // Extend the corner target to the circular rim without taking the centre.
    bool corner = x >= VOLUME_X - VOLUME_RADIUS && y <= VOLUME_Y + VOLUME_RADIUS;
    bool change = menu && !g->adjusting && (touched || (down && !g->down))
                  && corner;
    if (change || g->adjusting) {
        g->adjusting = down;
        pond_step(g, ms, false, false);
        if (change) pond_cycle_volume(g);
        return;
    }
    pond_step(g, ms, down, touched);
}
