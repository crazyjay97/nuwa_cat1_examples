#include "pond.h"

static Pond game;
static int16_t pcm[MAX_SAMPLES];

#define API(name) __attribute__((export_name(name)))
API("boot") void boot(int best, int level)
{
    pond_init(&game, best);
    game.level = (Volume)clamp(level, MUTED, HIGH_SOUND);
}
API("frame") uint16_t *frame(int dt, int down, int press, int x, int y)
{
    pond_input(&game, dt, down != 0, press != 0, x, y);
    pond_draw(&game);
    return badge_pixels;
}
API("cycle") void cycle(void) { pond_cycle_volume(&game); }
API("level") int level(void) { return game.level; }
API("best") int best(void) { return game.best; }
API("samples") int samples(void)
{
    if (game.level == MUTED) return 0;
    int n = synth(game.sound, pcm);
    int gain = game.level == HIGH_SOUND ? 100 : game.level == MEDIUM_SOUND ? 45 : 18;
    for (int i = 0; i < n; ++i) pcm[i] = (int16_t)(pcm[i] * gain / 100);
    return n;
}
API("pcm") int16_t *samples_ptr(void) { return pcm; }
