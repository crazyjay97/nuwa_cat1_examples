#pragma once
#include <stdbool.h>
#include <stdint.h>

// Small movements within this window keep the same roll alive through landing.
enum { SHAKE_HOLD_MS = 650 };

typedef struct {
    int gx, gy, gz;              // Gravity estimate that slowly follows changes in grip.
    int px, py, pz;              // Pulse direction before a roll, last motion sample during it.
    uint32_t sample_ms, pulse_ms; // Only detected motion updates pulse_ms.
    unsigned pulses;
    bool ready;
} ShakeDetector;

// Start with a zeroed detector. It stays active until the badge settles.
bool shake_update(ShakeDetector *s, uint32_t ms, int x, int y, int z);
