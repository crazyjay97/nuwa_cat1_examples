#pragma once
#include "badge.h"
#include "shake.h"

enum { MAX_DICE = 12, MINUS_X = 102, PLUS_X = 258, CONTROL_Y = 286 };
enum { ROLL_MS = SHAKE_HOLD_MS, LAND_MS = 300, FLASH_MS = 400, SOUND_MS = 680 };
typedef enum { NONE, REMOVE, ADD, THROW, SOUND } Action;

typedef struct {
    ShakeDetector shake;
    uint32_t rng, started, last_motion, landed, last_sound;
    int count, faces[MAX_DICE], energy;
    bool rolling, settling, flash, muted, audio_ready;
    bool play_sound; // Request one sound this frame. The device handles mute.
    bool held;      // A finger was down at the end of the last frame, even outside a control.
    Action pressed; // The control under the initial press stays selected during a drag.
} Cup;

void cup_init(Cup *cup, uint32_t seed);
// Call once per frame. Returns true only at the start of a roll.
bool cup_update(Cup *cup, const BadgeInput *input);
int cup_total(const Cup *cup);
int cup_remaining(const Cup *cup, uint32_t now);
