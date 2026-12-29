#include "shake.h"

// At +/-4 g the SC7A20H reports about 500 counts per g.
enum { START_LEVEL = 175, KEEP_LEVEL = 40, START_PULSES = 3 };
enum { MIN_PULSE_MS = 80, QUIET_MS = 280, MAX_GAP_MS = 160 };

static int length2(int x, int y, int z)
{
    return x*x + y*y + z*z;
}

bool shake_update(ShakeDetector *s, uint32_t ms, int x, int y, int z)
{
    uint32_t age = ms - s->pulse_ms;
    bool active = s->pulses == START_PULSES;
    if (!s->ready || (active ? age >= SHAKE_HOLD_MS : ms - s->sample_ms > MAX_GAP_MS)) {
        *s = (ShakeDetector){.gx=x, .gy=y, .gz=z, .sample_ms=ms, .ready=true};
        return false;
    }
    // Reduce the filter weight at higher frame rates to preserve the gravity time constant.
    uint32_t elapsed=ms-s->sample_ms;
    int dt=elapsed>50?50:(int)elapsed;
    s->sample_ms = ms;
    int dx = x - s->gx, dy = y - s->gy, dz = z - s->gz;
    s->gx += dx*dt/200;
    s->gy += dy*dt/200;
    s->gz += dz*dt/200;

    // Once rolling, accept motion on any axis but ignore sensor noise at rest.
    if (active) {
        if (length2(x - s->px, y - s->py, z - s->pz) >= KEEP_LEVEL*KEEP_LEVEL) {
            s->px = x;
            s->py = y;
            s->pz = z;
            s->pulse_ms = ms;
        }
        return true;
    }

    // Require three alternating pulses to reject a single bump and its rebound.
    if (age >= QUIET_MS) s->pulses = 0;
    bool strong = length2(dx, dy, dz) >= START_LEVEL*START_LEVEL;
    bool reversed = dx*s->px + dy*s->py + dz*s->pz < 0;
    if (strong && (!s->pulses || (age >= MIN_PULSE_MS && reversed))) {
        s->pulse_ms = ms;
        active = ++s->pulses == START_PULSES;
        s->px = active ? x : dx;
        s->py = active ? y : dy;
        s->pz = active ? z : dz;
    }
    return active;
}
