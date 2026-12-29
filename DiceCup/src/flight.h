#pragma once
#include "game.h"

typedef struct { int x, y; } Point;
typedef struct {
    int x, y, height, frame;  // Height 0..100. Frame -1 shows the final face.
} Pose;

typedef struct {
    Pose pose, previous;
    int vx, vy, vz, spin;
} DieBody;

typedef struct {
    DieBody dice[MAX_DICE];
    uint32_t tick, seed, started;
    bool active, landing;
} Flight;

// Zero-initialize and update even at rest. Animation uses its own random sequence.
void flight_update(Flight *flight, const Cup *cup, const BadgeInput *in,
                   const Point seats[], int size, Pose out[]);
