#include <assert.h>
#include "flight.h"
#include "atlas.h"

void test_flight(void)
{
    Flight f = {0};
    Pose out[MAX_DICE];
    Point seats[MAX_DICE] = {{180, 160}};
    BadgeInput in = {.ms=UINT32_MAX-300};
    Cup cup;
    cup_init(&cup, 42);
    for (int n=1; n<=MAX_DICE; n+=MAX_DICE-1) {
        if (n>1) {
            for (int i=0; i<n; ++i) seats[i] = (Point){90+i%4*60,100+i/4*60};
        }
        cup.count = n;
        cup.rolling = true;
        cup.started = in.ms;
        int max_travel = 0, peaks = 0;
        for (int frame=0; frame<200; ++frame) {
            cup.last_motion = in.ms;
            flight_update(&f, &cup, &in, seats, n==1 ? 120 : 45, out);
            for (int i=0; i<n; ++i) {
                int x = out[i].x-180, y = out[i].y-180;
                assert(x*x+y*y <= 145*145);
                assert(out[i].frame >= 0 && out[i].frame < SPIN_FRAMES);
                assert(out[i].height >= 0 && out[i].height <= 100);
                if (out[i].height > 55) ++peaks;
                x = out[i].x-seats[i].x;
                y = out[i].y-seats[i].y;
                max_travel = max2(max_travel,x*x+y*y);
            }
            in.ms += 50;
        }
        assert(max_travel > 65*65 && peaks > 10*n);
        for (; cup_remaining(&cup, in.ms); in.ms+=50) {
            flight_update(&f, &cup, &in, seats, n==1 ? 120 : 45, out);
            if (cup_remaining(&cup, in.ms) <= 100) assert(out[0].frame == -1);
        }
        cup.rolling = false;
        flight_update(&f, &cup, &in, seats, n==1 ? 120 : 45, out);
        for (int i=0; i<n; ++i) {
            assert(out[i].x == seats[i].x && out[i].y == seats[i].y);
            assert(out[i].frame == -1 && out[i].height == 0);
        }
    }
}
