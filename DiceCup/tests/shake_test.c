#include <assert.h>
#include "../src/shake.h"

static void check_axis(int x, int y, int z)
{
    ShakeDetector s = {0};
    uint32_t ms = UINT32_MAX - 180;
    assert(!shake_update(&s, ms, 0, 0, 500));
    for (int i = 0; i < 24; ++i) {
        int sign = (i / 2) % 2 ? -1 : 1;
        ms += 50;
        bool active = shake_update(&s, ms, x*sign, y*sign, 500 + z*sign);
        assert(active == (i >= 4));
    }
    for (int i = 1; i <= 16; ++i) {
        ms += 50;
        bool active = shake_update(&s, ms, 0, 0, 500);
        assert(active == ((i - 1)*50 < SHAKE_HOLD_MS));
    }
}

void test_shake(void)
{
    check_axis(350, 0, 0);
    check_axis(0, 350, 0);
    check_axis(0, 0, 350);
    check_axis(130, -130, 130);
    // Simulate a light shake and stop with occasional 10 ms delays on top of 25 ms frames.
    ShakeDetector quick={0};
    uint32_t now=0;
    assert(!shake_update(&quick,now,0,0,500));
    for(int i=0;i<500;i++){
        now+=i%13?25:35;
        bool active=shake_update(&quick,now,i/4%2?-220:220,0,500);
        assert(active==(i>=8));
    }
    for(int i=0;i<=30;i++)
        assert(shake_update(&quick,now+25u*(i+1),0,0,500)==(i*25<SHAKE_HOLD_MS));

    // Follow a shake with small movements in one direction and a dropped frame.
    ShakeDetector follow = {0};
    assert(!shake_update(&follow, 0, 0, 0, 500));
    assert(!shake_update(&follow, 100, 350, 0, 500));
    assert(!shake_update(&follow, 200, -350, 0, 500));
    assert(shake_update(&follow, 300, 350, 0, 500));
    for (int i = 1; i <= 12; ++i)
        assert(shake_update(&follow, 300 + 200u*i, 350, i*52, 500));
    for (int i = 1; i <= 14; ++i)
        assert(shake_update(&follow, 2700 + 50u*i, 350+i%7, 624, 500) == (i*50 < SHAKE_HOLD_MS));

    ShakeDetector s = {0};
    for (int i = 0; i < 300; ++i) {
        int slope = (i % 100 < 50 ? i % 100 : 100 - i % 100) * 10;
        assert(!shake_update(&s, 50u*i, slope, i%17 - 8, 500 - slope));
    }
    // A single impact, rebound and rest, then a long gap between samples.
    assert(!shake_update(&s, 15000, 0, 0, 2047));
    assert(!shake_update(&s, 15050, 0, 0, -400));
    for (int i = 0; i < 10; ++i)
        assert(!shake_update(&s, 15100u + 50u*i, 0, 0, 500));
    assert(!shake_update(&s, 15600, 500, 0, 500));
    assert(!shake_update(&s, 15700, -500, 0, 500));
    assert(!shake_update(&s, 15900, 500, 0, 500));
    assert(!shake_update(&s, 15950, -500, 0, 500));
}
