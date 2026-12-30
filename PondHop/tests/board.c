#include <assert.h>
#include <string.h>
#include "../src/app.c"

static BadgeFrame callback;
static uint32_t saved[2], tick = UINT32_MAX - 325;
static int writes, initialized, jumps, splashes, hits;
static bool held, ready;
static uint32_t saved_level[2];
static int changes;
static Volume output;
bool speaker_ready(void) { return ready; }

void badge_display_run(BadgeFrame f) { callback = f; }
void badge_read_touch(BadgeInput *in) { (void)in; }
void touch_log(const BadgeInput *in) { (void)in; }
void speaker_init(Volume level) { ++initialized; output = level; }
void speaker_volume(Volume level) { output = level; }
void speaker_play(Effect e)
{
    assert(output != MUTED);
    jumps += e == JUMP;
    splashes += e == WATER;
    hits += e == HIT1;
}

LFILE liot_fopen(const char *name, const char *mode)
{
    if (!strcmp(name, "pondhop.vol")) return (*mode == 'r' && !changes) ? -1 : 2;
    assert(!strcmp(name, "pondhop.best"));
    return (*mode == 'r' && !writes) ? -1 : 1;
}
int liot_fclose(LFILE fd) { assert(fd == 1 || fd == 2); return 0; }
int liot_fread(void *p, size_t n, size_t m, LFILE fd)
{
    assert((fd == 1 || fd == 2) && n * m == sizeof saved);
    memcpy(p, fd == 1 ? saved : saved_level, sizeof saved);
    return (int)m;
}
int liot_fwrite(void *p, size_t n, size_t m, LFILE fd)
{
    assert((fd == 1 || fd == 2) && n * m == sizeof saved);
    if (fd == 1) ++writes; else ++changes;
    memcpy(fd == 1 ? saved : saved_level, p, sizeof saved);
    return (int)m;
}

static bool input(bool down, bool icon)
{
    tick += 25;
    BadgeInput in = {.ms = tick, .touched = down && !held, .down = down, .released = held && !down};
    if (icon) {
        // One display frame includes both the press and a slide out of the corner.
        in.x = 195;
        in.y = 174;
        in.dx = in.x - (VOLUME_X - 36);
        in.dy = in.y - (VOLUME_Y + 32);
    }
    held = down;
    callback(&in);
    return in.skip_refresh;
}

static bool touch(bool down) { return input(down, false); }

int main(int argc, char **argv)
{
    user_main();
    assert(callback && !game.best);
    if (argc == 2 && !strcmp(argv[1], "--volume")) {
        ready = true;
        touch(false);
        assert(output == HIGH_SOUND);
        for (int i = 0; i <= 4; ++i) {
            input(true, true);
            for (int j = 0; j < 30; ++j) touch(true);
            touch(false);
            assert(game.phase == TITLE && game.level == (Volume)(i % 4));
            assert(changes == i + 1 && output == game.level && !writes && !jumps);
        }
        user_main();
        assert(game.level == MUTED);
        touch(true);
        touch(false);
        assert(game.phase == AIR && game.level == MUTED);
        saved_level[1] ^= 1;
        user_main();
        assert(game.level == HIGH_SOUND);
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--timeout")) {
        for (int i = 0; i < 160; ++i) touch(true);
        assert(game.phase == TITLE);
        touch(true);
        assert(game.phase == CHARGE && game.held == 0);
        return 0;
    }
    for (int i = 0; i < 100; ++i) touch(i < 15 || i >= 96);
    assert(held && game.phase == TITLE && !game.held && !jumps);
    ready = true;
    tick = UINT32_MAX - 325;
    for (int i = 0; i < 26; ++i) touch(true);
    touch(false);
    assert(initialized == 1 && jumps == 1 && game.held == 650);
    for (int i = 0; i < 40; ++i) touch(false);
    assert(game.score == 2 && hits == 1 && !writes);
    for (int i = 0; i < 50; ++i) touch(true);
    for (int i = 0; i < 70; ++i) touch(false);
    assert(game.phase == RESULT && touch(false) && writes == 1);
    assert(jumps == 2 && splashes == 1 && saved[0] == 2 && initialized == 1);
    assert(!input(true, true) && game.phase == RESULT && output == MUTED);
    assert(touch(false) && changes == 1 && writes == 1);
    assert(!touch(true) && game.phase == CHARGE && !game.score && game.level == MUTED);
    user_main();
    assert(game.best == 2);
    saved[0] = 999;
    user_main();
    assert(!game.best);
}
