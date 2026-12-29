// Link the firmware game logic, shake detector, renderer and board paint.c.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "display.h"

void test_game(void);
void test_shake(void);
void test_flight(void);

static void pixels(FILE *out)
{
    uint8_t row[SIDE * 3];
    for (int y = 0; y < SIDE; ++y) {
        for (int x = 0; x < SIDE; ++x) {
            int dx = x - 180, dy = y - 180;
            unsigned p = dx*dx + dy*dy < 180*180 ? badge_pixels[y*SIDE+x] : 0;
            row[x*3]   = (uint8_t)((p >> 11) * 255 / 31);
            row[x*3+1] = (uint8_t)(((p >> 5) & 63) * 255 / 63);
            row[x*3+2] = (uint8_t)((p & 31) * 255 / 31);
        }
        assert(fwrite(row, 1, sizeof row, out) == sizeof row);
    }
}

static void snapshot(int count)
{
    char path[64];
    snprintf(path, sizeof path, "dice-%02d.ppm", count);
    FILE *f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n360 360\n255\n");
    pixels(f);
    fclose(f);
}

static void tap(Cup *cup, int x)
{
    BadgeInput input = {.x=x, .y=CONTROL_Y, .released=true};
    cup_update(cup, &input);
}

static void check_frames(bool save)
{
    Cup cup;
    cup_init(&cup, 8405);
    cup.audio_ready = true;
    for (int i = 0; i < 4; ++i) tap(&cup, MINUS_X);
    for (int n = 1; n <= MAX_DICE; ++n) {
        assert(cup.count == n);
        BadgeInput in = {.tilt_ok=true, .az=500, .x=180, .y=180};
        cup_draw(&cup, &in);
        if (save) snapshot(n);
        in.released = true;
        assert(cup_update(&cup, &in));
        in.released = false;
        for (; in.ms <= ROLL_MS; in.ms += 25) {
            cup_update(&cup, &in);
            cup_draw(&cup, &in);
        }
        assert(!cup.rolling);
        tap(&cup, PLUS_X);
    }
}

static void movie(void)
{
    Cup cup;
    cup_init(&cup, 8483);
    cup.audio_ready = true;
    // Replay PCM at the same trigger times as the badge, in 25 ms frames.
    FILE *wav = fopen("assets/roll.wav", "rb");
    FILE *audio = fopen("gccout/demo.pcm", "wb");
    assert(wav && audio && fseek(wav, 44, SEEK_SET) == 0);
    unsigned char effect[20480];
    assert(fread(effect, 1, sizeof effect, wav) == sizeof effect && fgetc(wav) == EOF);
    fclose(wav);
    size_t pos = sizeof effect;
    int throws = 0, sounds = 0;
    for (int step = 0; step < 500; ++step) {
        int frame=step/2;
        BadgeInput in = {.tilt_ok=true, .az=500, .ms=step*25u};
        if (frame >= 15 && frame < 72)
            in.az += frame/2 % 2 ? 340 : -340;
        if (frame >= 102 && frame < 130) {
            in.x = PLUS_X;
            in.y = CONTROL_Y;
            in.down = frame % 4 == 2;
            in.touched = step % 8 == 4;
            in.released = step % 8 == 6;
        }
        if (frame >= 145 && frame < 215) {
            in.ax = wave(frame*67, 220);
            in.ay = wave(frame*41, 180);
            in.az += frame/2 % 2 ? 340 : -340;
        }
        if (cup_update(&cup, &in)) ++throws;
        if ((frame >= 20 && frame < 72) || (frame >= 151 && frame < 215))
            assert(cup.rolling && !cup.settling);
        if (cup.play_sound && !cup.muted && cup.audio_ready) {
            pos = 0;
            ++sounds;
        }
        unsigned char block[800] = {0};
        size_t copy = sizeof effect - pos;
        if (copy > sizeof block) copy = sizeof block;
        memcpy(block, effect + pos, copy);
        pos += copy;
        assert(fwrite(block, 1, sizeof block, audio) == sizeof block);
        cup_draw(&cup, &in);
        pixels(stdout);
    }
    assert(throws == 2 && sounds >= 7 && cup.count == 12 && !cup.rolling);
    assert(fclose(audio) == 0);
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--movie")) {
        movie();
        return 0;
    }
    test_game();
    test_shake();
    test_flight();
    check_frames(argc > 1 && !strcmp(argv[1], "--save"));
    puts("PASS: continuous XYZ shake, flights, tap, counts 1..12, totals, sound, mute, timer wrap.");
    return 0;
}
