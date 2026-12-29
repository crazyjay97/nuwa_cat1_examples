#include "game.h"

// Seed once from hardware. Choose the faces when the dice start to settle.
static int throw_one(Cup *cup)
{
    uint32_t x = cup->rng;
    do {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
    } while (x > UINT32_MAX - UINT32_MAX % 6u);
    cup->rng = x;
    return 1 + (int)(x % 6u);
}

void cup_init(Cup *cup, uint32_t seed)
{
    *cup = (Cup){.count = 5, .rng = seed ? seed : 1};
    for (int i = 0; i < cup->count; ++i) cup->faces[i] = throw_one(cup);
}

int cup_total(const Cup *cup)
{
    int sum = 0;
    for (int i = 0; i < cup->count; ++i) sum += cup->faces[i];
    return sum;
}

static Action target(int x, int y)
{
    if (y < 68) return SOUND;
    if (y < 248) return THROW;
    // Extend the buttons to the rim. Leave the count in the middle inactive.
    if (x >= 211) return ADD;
    if (x <= 149) return REMOVE;
    return NONE;
}

// Coast after the last movement, then settle. Unsigned subtraction handles timer wrap.
int cup_remaining(const Cup *cup, uint32_t now)
{
    if (!cup->rolling) return 0;
    uint32_t quiet = now - cup->last_motion;
    return quiet < ROLL_MS ? ROLL_MS - (int)quiet : 0;
}

bool cup_update(Cup *cup, const BadgeInput *in)
{
    bool moving = false;
    cup->play_sound = false;
    if (cup->flash && in->ms - cup->landed >= FLASH_MS) cup->flash = false;
    // A tap can fit in one frame. A fresh press also recovers from a missed release.
    bool begin = in->touched || (!cup->held && (in->down || in->released));
    Action action = begin ? target(in->x - in->dx, in->y - in->dy) : cup->pressed;
    cup->held = in->down;
    // Ignore touches that started during a roll even if released after landing.
    cup->pressed = in->down && !cup->rolling ? action : NONE;
    // Suppress shakes only for idle controls. Preserve motion history during a roll.
    if (!cup->rolling && (begin || in->down || in->released) && action != THROW) {
        cup->shake = (ShakeDetector){0};
    } else if (in->tilt_ok) {
        moving = shake_update(&cup->shake, in->ms, in->ax, in->ay, in->az);
    }
    // Remove gravity and decay the peak to smooth the light effect without affecting results.
    int delta = moving ? mag(in->ax - cup->shake.gx) + mag(in->ay - cup->shake.gy)
                         + mag(in->az - cup->shake.gz) : 0;
    cup->energy = max2(clamp(delta/5, 0, 100), cup->energy * 9 / 10);
    if (cup->rolling) {
        if (moving) cup->last_motion = cup->shake.pulse_ms;
        int left = cup_remaining(cup, in->ms);
        if (left > LAND_MS) {
            cup->settling = false;
            if (moving && cup->last_motion == in->ms && in->ms - cup->last_sound >= SOUND_MS) {
                cup->play_sound = true;
                cup->last_sound = in->ms;
            }
        } else if (!cup->settling) {
            for (int i = 0; i < cup->count; ++i) cup->faces[i] = throw_one(cup);
            cup->settling = true;
        }
        if (!left) {
            cup->rolling = false;
            cup->flash = true;
            cup->landed = in->ms;
        }
        return false;
    }

    // Update the count on press only, ignoring subsequent motion and release.
    if (begin && action == ADD && cup->count < MAX_DICE) {
        cup->faces[cup->count++] = throw_one(cup);
    } else if (begin && action == REMOVE && cup->count > 1) {
        --cup->count;
    }
    if (in->released) {
        if (mag(in->dx) > 22 || mag(in->dy) > 22 ||
            action != target(in->x, in->y)) return false;
        if (action == SOUND) {
            if (cup->audio_ready) cup->muted = !cup->muted;
            return false;
        }
        if (action != THROW) return false;
    } else if (!moving) {
        return false;
    }

    cup->pressed = NONE;
    cup->rolling = true;
    cup->settling = false;
    cup->flash = false;
    cup->play_sound = true;
    cup->started = cup->last_motion = cup->last_sound = in->ms;
    return true;
}
