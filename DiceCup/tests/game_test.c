#include <assert.h>
#include "../src/game.h"

static bool tap(Cup *cup, uint32_t ms, int x, int y)
{
    BadgeInput in = {.ms=ms, .x=x, .y=y, .released=true};
    return cup_update(cup, &in);
}

static void check_dice(const Cup *cup)
{
    int total = 0;
    for (int i = 0; i < cup->count; ++i) {
        assert(cup->faces[i] >= 1 && cup->faces[i] <= 6);
        total += cup->faces[i];
    }
    assert(cup_total(cup) == total);
}

static void check_controls(void)
{
    Cup cup;
    cup_init(&cup, 0);
    assert(cup.count == 5 && !cup.rolling);
    uint32_t ms = 0;
    for (int step = -1; step <= 1; step += 2) {
        int x = step < 0 ? MINUS_X : PLUS_X;
        for (int n = 0; n < MAX_DICE; ++n) {
            Cup before = cup;
            ms += 100;
            assert(!tap(&cup, ms, x, CONTROL_Y));
            assert(cup.count == clamp(before.count + step, 1, 12));
            for (int i = 0; i < min2(before.count, cup.count); ++i)
                assert(cup.faces[i] == before.faces[i]);
            if (cup.count <= before.count) assert(cup.rng == before.rng);
            check_dice(&cup);
        }
    }
    assert(cup.count == 12);
    BadgeInput drag = {.ms=ms + 50, .x=PLUS_X, .y=245, .dy=-20, .released=true};
    assert(!cup_update(&cup, &drag) && !cup.rolling);
    assert(!tap(&cup, ms + 100, 180, 40) && !cup.muted);
    cup.audio_ready = true;
    assert(!tap(&cup, ms + 200, 180, 40) && cup.muted);
    assert(!tap(&cup, ms + 300, 180, 40) && !cup.muted);

    // Roll by touch without a sensor. Ignore controls as the timer wraps.
    ms = UINT32_MAX - 250;
    uint32_t rng = cup.rng;
    assert(tap(&cup, ms, 180, 180) && cup.rolling && cup.play_sound);
    assert(!tap(&cup, ms + 100, MINUS_X, CONTROL_Y));
    assert(!tap(&cup, ms + 200, 180, 40));
    assert(!tap(&cup, ms + 300, 180, 180));
    assert(cup.count == 12 && !cup.muted && cup.rng == rng && !cup.play_sound);
    BadgeInput idle = {.ms=ms + ROLL_MS - LAND_MS};
    assert(!cup_update(&cup, &idle) && cup.settling && cup.rng != rng);
    rng = cup.rng;
    assert(cup_remaining(&cup, ms + ROLL_MS - 1) == 1);
    idle.ms = ms + ROLL_MS;
    assert(!cup_update(&cup, &idle) && !cup.rolling && cup.rng == rng);
    check_dice(&cup);
}

static void check_touch(void)
{
    Cup cup;
    cup_init(&cup, 321);
    // The first sample already moved. Count the initial press only, even across controls.
    BadgeInput in = {.touched=true, .down=true, .x=203, .y=235, .dx=-8, .dy=-13};
    assert(!cup_update(&cup, &in) && cup.count == 6 && cup.pressed == ADD);
    in.touched = false;
    in.x = MINUS_X;
    in.y = CONTROL_Y;
    in.dx = in.x - 211;
    in.dy = in.y - 248;
    assert(!cup_update(&cup, &in) && cup.count == 6 && cup.pressed == ADD);
    in.down = false;
    in.released = true;
    assert(!cup_update(&cup, &in) && cup.count == 6 && cup.pressed == NONE);

    // Test quick taps near the right and bottom edges, including consecutive taps.
    in = (BadgeInput){.touched=true, .released=true, .x=320, .y=260};
    for (int i=1; i<=3; ++i) {
        in.ms += 40;
        assert(!cup_update(&cup, &in) && cup.count == 6+i);
    }
    assert(!tap(&cup, 160, 230, 340) && cup.count == 10);
    assert(!tap(&cup, 200, 130, 340) && cup.count == 9);
    assert(!tap(&cup, 240, 149, 248) && cup.count == 8);
    assert(!tap(&cup, 280, 150, 248) && cup.count == 8);
    assert(!tap(&cup, 320, 210, CONTROL_Y) && cup.count == 8);
    assert(!tap(&cup, 360, 180, 340) && cup.count == 8);

    // A new press after a missed release acts once. Its release must not repeat it.
    in = (BadgeInput){.ms=400, .down=true, .x=MINUS_X, .y=CONTROL_Y};
    assert(!cup_update(&cup, &in) && cup.count == 7);
    in.touched = true;
    in.x = PLUS_X;
    in.ms += 50;
    assert(!cup_update(&cup, &in) && cup.count == 8);
    assert(!tap(&cup, 500, PLUS_X, CONTROL_Y) && cup.count == 8);

    // Dragging onto plus leaves the count unchanged. A regular tap still rolls.
    in = (BadgeInput){.ms=550, .released=true, .x=PLUS_X, .y=250, .dy=10};
    assert(!cup_update(&cup, &in) && cup.count == 8);
    assert(tap(&cup, 600, PLUS_X, 247));
    in = (BadgeInput){.ms=700, .touched=true, .down=true, .x=PLUS_X, .y=CONTROL_Y};
    assert(!cup_update(&cup, &in) && cup.count == 8);
    in.ms = 600+ROLL_MS;
    in.touched = false;
    assert(!cup_update(&cup, &in) && !cup.rolling && cup.count == 8);
    assert(!tap(&cup, in.ms+50, PLUS_X, CONTROL_Y) && cup.count == 8);
    assert(!tap(&cup, in.ms+100, PLUS_X, CONTROL_Y) && cup.count == 9);
    check_dice(&cup);
}

static void check_continuous(void)
{
    Cup cup;
    cup_init(&cup, 13);
    BadgeInput in = {.tilt_ok=true, .ms=UINT32_MAX-3000, .az=500, .down=true, .y=CONTROL_Y, .x=PLUS_X};
    // Holding plus adds one die and suppresses shake detection.
    for (int i = 0; i < 10; ++i) {
        in.ms += 50;
        in.az = i/2 % 2 ? 850 : 150;
        assert(!cup_update(&cup, &in) && !cup.rolling && cup.count == 6);
    }
    in.x = in.y = 180;
    in.touched = true;
    in.az = 500;
    in.ms += 50;
    assert(!cup_update(&cup, &in));
    in.touched = false;
    uint32_t rng = cup.rng, last_sound = 0;
    int sounds = 0;
    // Shake while touching, then switch axes and simulate taps, dropped frames and sensor errors.
    for (int i = 0; i < 250; ++i) {
        in.ms += i == 180 ? 300 : 50;
        in.az = i < 10 ? (i/2 % 2 ? 850 : 150) : 500;
        in.ax = i < 10 ? 0 : (i / 3 % 2 ? 55 : -55);
        in.tilt_ok = i < 100 || i >= 104;
        in.x = i == 90 ? MINUS_X : 180;
        in.y = i == 90 ? CONTROL_Y : 180;
        in.down = i < 90 || i > 140;
        in.released = i == 90;
        assert(cup_update(&cup, &in) == (i == 4));
        if (i >= 4) assert(cup.rolling && !cup.flash && cup.count == 6);
        if (cup.play_sound) {
            if (sounds) assert(in.ms - last_sound >= SOUND_MS);
            else assert(i == 4);
            last_sound = in.ms;
            ++sounds;
        }
    }
    assert(sounds >= 16 && in.ms - last_sound < 900);
    assert(cup.rng == rng);

    // Resume during landing, then lose the sensor and finish the same roll.
    in.ax = 0;
    for (int i = 0; i < 10; ++i) {
        in.ms += 50;
        assert(!cup_update(&cup, &in) && cup.rolling && !cup.play_sound);
    }
    assert(cup.settling);
    in.ax = -60;
    in.ms += 50;
    assert(!cup_update(&cup, &in) && cup.rolling && !cup.settling);
    in.tilt_ok = false;
    for (int i = 1; i <= 14; ++i) {
        in.ms += 50;
        assert(!cup_update(&cup, &in) && !cup.play_sound);
        assert(cup.rolling == (i*50 < ROLL_MS));
    }
    assert(!tap(&cup, in.ms + 50, 180, 180) && !cup.rolling);
    assert(tap(&cup, in.ms + 100, 180, 180));
}

void test_game(void)
{
    check_controls();
    check_touch();
    check_continuous();
    Cup cup;
    cup_init(&cup, 42);
    BadgeInput in = {.tilt_ok=true, .az=500};
    assert(!cup_update(&cup, &in));
    for (int round = 0; round < 2; ++round) {
        int starts = 0;
        for (int i = 0; i < 40; ++i) {
            in.ms += 50;
            in.az = 500 + (i / 2 % 2 ? -350 : 350);
            if (cup_update(&cup, &in)) ++starts;
            if (starts) assert(cup.rolling);
        }
        assert(starts == 1 && cup.rolling);
        uint32_t rng = cup.rng;
        in.az = 500;
        for (int i = 0; i < 20; ++i) {
            in.ms += 50;
            assert(!cup_update(&cup, &in));
        }
        assert(!cup.rolling && cup.rng != rng);
        check_dice(&cup);
    }
}
