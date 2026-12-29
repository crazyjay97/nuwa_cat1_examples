#include "user_main.h"
#include "liot_os.h"
#include "display.h"
#include "sound.h"
#include "perf.h"

static Cup cup;

static void frame(BadgeInput *input)
{
    static bool initialized, had_tilt;
    static bool opening=true, started;
    static uint32_t opening_ms;
    badge_read_touch(input);
    badge_read_tilt(input);
    bool refresh = !initialized || cup.rolling || cup.flash || had_tilt!=input->tilt_ok;
    had_tilt=input->tilt_ok;
    if (!initialized) {
        // Display power and the I2C0 bus shared by the sensor and codec are ready.
        cup.audio_ready = sound_init();
        cup_prepare(cup.count);
        initialized = true;
        if (!input->down && !input->released) {
            input->skip_refresh=true;
            input->frame_ms=1;
            return;
        }
    }
    int count=cup.count;
    bool muted=cup.muted;
    Action before=cup.pressed;
    cup_update(&cup, input);
    if (cup.play_sound && cup.audio_ready && !cup.muted) sound_roll();
    // Keep sampling at idle and skip rendering and LCD transfers until the image changes.
    input->frame_ms=25;
    // A touch or a real shake interrupts the silent opening roll.
    if (opening) {
        if (!started) { opening_ms=input->ms; started=true; }
        if (input->down || input->released || cup.rolling || input->ms-opening_ms>=ROLL_MS) {
            opening=false;
            refresh=true;
        } else {
            Cup intro=cup;
            intro.rolling=true;
            intro.started=intro.last_motion=opening_ms;
            perf_frame(input->ms,cup.count,true);
            cup_draw(&intro,input);
            return;
        }
    }
    perf_frame(input->ms,cup.count,cup.rolling);
    bool changed=count!=cup.count || before!=cup.pressed || muted!=cup.muted;
    refresh |= cup.rolling || changed;
    input->skip_refresh=!refresh;
    if (refresh) cup_draw(&cup,input);
}

void user_main(void)
{
    cup_init(&cup, liot_true_rand());
    perf_init();
    badge_display_run(frame);
}
