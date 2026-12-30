#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "pond.h"

static Pond game;

static void jump(int d)
{
    pond_step(&game, 25, true, true);
    assert(game.phase == CHARGE && game.sound == WIND1);
    pond_step(&game, d * MS_PER_UNIT, false, false);
    assert(game.phase == AIR && game.sound == JUMP);
    pond_step(&game, game.flight, false, false);
}

static void checks(void)
{
    // Origins reported by the 1698W when tapping the speaker and replay prompt.
    const int taps[][2] = {{351,114}, {350,109}, {352,115}};
    for (int result = 0; result <= 1; ++result) {
        pond_init(&game, 0);
        Phase menu = result ? RESULT : TITLE;
        game.phase = menu;
        game.age = REPLAY_MS;
        for (int i = 0; i < 3; ++i) {
            pond_input(&game, 50, false, true, taps[i][0], taps[i][1]);
            assert(game.level == (Volume)i && game.phase == menu);
        }
        pond_input(&game, 50, true, true, 247, 302);
        assert(game.phase == CHARGE && game.level == MEDIUM_SOUND);
    }
    for (int d = 0; d <= REACH; ++d) {
        pond_init(&game, 0);
        jump(d);
        int error = mag(d - game.target.gap);
        if (d <= margin(game.home)) assert(game.phase == READY && !game.score);
        else if (error > margin(game.target.radius))
            assert(game.phase == SPLASH && game.sound == WATER && !game.score);
        else {
            assert(game.phase == PAN);
            if (error <= BULLSEYE) assert(game.score == 2 && game.sound == HIT1);
            else assert(game.score == 1 && game.sound == LEAF);
        }
    }
    pond_init(&game, 8);
    jump(130);
    pond_step(&game, PAN_MS, false, false);
    jump(game.target.gap + 13);
    assert(!game.chain && game.award == 1 && game.best == 8 && !game.record);
    int sides = 0;
    for (int i = 0; game.phase == PAN; ++i) {
        pond_step(&game, PAN_MS, false, false);
        if (game.phase == RESULT) break;
        Target a = game.target;
        assert(a.radius >= 33 && a.gap + margin(a.radius) < REACH);
        assert(a.gap > margin(a.radius) + margin(game.home));
        sides |= a.dir == 1 ? 1 : 2;
        jump(a.gap);
        assert(game.chain == min2(i + 1, 5) && game.award == game.chain + 1);
        assert((int)game.sound == HIT1 + game.chain - 1);
    }
    assert(sides == 3 && game.score == LIMIT && game.best == LIMIT && game.record);
    pond_step(&game, REPLAY_MS, true, true);
    assert(game.phase == CHARGE && !game.score && game.best == LIMIT);
    for (int i = 1; i < 200; ++i) {
        pond_step(&game, 25, true, false);
        assert(game.phase == CHARGE);
        if (i > 40) assert(game.sound == QUIET);
    }
    assert(distance_held(&game) == REACH);
    pond_step(&game, 25, false, false);
    pond_step(&game, 500, false, false);
    assert(game.phase == SPLASH);
    pond_step(&game, SPLASH_MS, false, false);
    pond_step(&game, 25, true, true);
    pond_step(&game, 500, true, false);
    assert(game.phase == RESULT);
    pond_step(&game, 25, false, false);
    pond_step(&game, 25, false, true);
    assert(game.phase == AIR && !game.held);
    int16_t pcm[MAX_SAMPLES];
    for (int s = WIND1; s <= WATER; ++s) {
        int n = synth((Effect)s, pcm), peak = 0;
        for (int i = 0; i < n; ++i) peak = max2(peak, mag(pcm[i]));
        assert(n <= MAX_SAMPLES && peak > 3500 && peak < 30000 && pcm[0] == 0);
    }
}

static void render(FILE *out)
{
    for (int y = 0; y < SIDE; ++y) {
        uint8_t row[SIDE * 3];
        for (int x = 0; x < SIDE; ++x) {
            int dx = x - 180, dy = y - 180;
            unsigned c = dx * dx + dy * dy < 180 * 180 ? badge_pixels[y * SIDE + x] : 0;
            row[x*3] = (c >> 11) * 255 / 31;
            row[x*3+1] = ((c >> 5) & 63) * 255 / 63;
            row[x*3+2] = (c & 31) * 255 / 31;
        }
        assert(fwrite(row, 1, sizeof row, out) == sizeof row);
    }
}

static void snapshot(const char *path)
{
    FILE *f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n360 360\n255\n");
    render(f);
    fclose(f);
}

static int16_t track[RATE * 20 + MAX_SAMPLES];
static int frames;
static bool movie;

static void step(bool down)
{
    pond_step(&game, 25, down, down && !game.down);
    pond_draw(&game);
    int16_t pcm[MAX_SAMPLES];
    int count = synth(game.sound, pcm);
    assert(frames < 20 * 40);
    for (int j = 0; j < count; ++j) {
        int i = frames * 400 + j;
        track[i] = clamp(track[i] + pcm[j], -32767, 32767);
    }
    if (movie) render(stdout);
    ++frames;
}

static void wait_frames(int n)
{
    while (n--) step(false);
}

int main(int argc, char **argv)
{
    movie = argc > 1 && !strcmp(argv[1], "--movie");
    checks();
    pond_intro(1850);
    snapshot("gccout/intro.ppm");
    pond_init(&game, 0);
    wait_frames(28);
    snapshot("gccout/title.ppm");
    wait_frames(18);
    const int offsets[] = {0, 0, 2, -16, 1, 49};
    for (int i = 0; i < 6; ++i) {
        int duration = (game.target.gap + offsets[i] + 2) / 5;
        for (int j = 0; j < duration; ++j) step(true);
        if (!i) snapshot("gccout/charge.ppm");
        step(false);
        wait_frames(game.flight / 50);
        if (!i) snapshot("gccout/air.ppm");
        while (game.phase == AIR) step(false);
        if (i == 5) {
            assert(game.phase == SPLASH);
            wait_frames(9);
            snapshot("gccout/water.ppm");
            break;
        }
        assert(game.phase == PAN);
        wait_frames(17);
        if (i == 1) snapshot("gccout/hit.ppm");
        wait_frames(16);
    }
    wait_frames(86);
    assert(game.phase == RESULT && game.score == 12);
    snapshot("gccout/end.ppm");
    if (movie) {
        FILE *out = fopen("gccout/demo.pcm", "wb");
        assert(out && fwrite(track, 2, frames * 400, out) == (size_t)frames * 400);
        fclose(out);
    } else puts("PASS: landing boundaries, combos, score cap, replay, charge and sound.");
}
