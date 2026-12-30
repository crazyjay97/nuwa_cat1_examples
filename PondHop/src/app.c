#include "pond.h"
#include "user_main.h"
#include "touch.h"
#include <stddef.h>
#include "liot_fs_api.h"

static Pond game;
static const char best_path[] = "pondhop.best";
static const char volume_path[] = "pondhop.vol";

static int read_value(const char *path, unsigned limit, int fallback)
{
    uint32_t pair[2];
    LFILE f = liot_fopen(path, "r");
    if (f < 0) return fallback;
    int n = liot_fread(pair, 1, sizeof pair, f);
    liot_fclose(f);
    if (n != sizeof pair || pair[0] > limit || pair[0] != ~pair[1]) return fallback;
    return (int)pair[0];
}

static void save_value(const char *path, uint32_t value)
{
    LFILE f = liot_fopen(path, "w");
    if (f < 0) return;
    uint32_t pair[] = {value, ~value};
    liot_fwrite(pair, 1, sizeof pair, f);
    liot_fclose(f);
}

static void frame(BadgeInput *input)
{
    static bool initialized, opening = true;
    static uint32_t opened;
    if (!initialized) {
        opened = input->ms;
        speaker_init(game.level);
        initialized = true;
    }
    static uint32_t last;
    uint32_t elapsed = input->ms - last;
    last = input->ms;
    badge_read_touch(input);
    touch_log(input);
    if (opening) {
        uint32_t age = input->ms - opened;
        // A slow or failed codec must not trap the player on the intro.
        if (!speaker_ready() && age < 4000) {
            pond_intro((int)age);
            input->frame_ms = 40;
            return;
        }
        opening = false;
        elapsed = 0;
    }
    Phase before = game.phase;
    int age = game.age;
    Volume level = game.level;
    pond_input(&game, elapsed > 100 ? 100 : (int)elapsed, input->down, input->touched,
               input->x - input->dx, input->y - input->dy);
    if (level != game.level) {
        speaker_volume(game.level);
        save_value(volume_path, game.level);
    }
    if (game.level != MUTED) speaker_play(game.sound);
    if (before != RESULT && game.phase == RESULT && game.record)
        save_value(best_path, game.best);
    input->frame_ms = game.phase == TITLE || game.phase == RESULT ? 50 : 25;
    if (before == RESULT && age >= REPLAY_MS && game.phase == RESULT && level == game.level) {
        input->skip_refresh = true;
        return;
    }
    pond_draw(&game);
}

void user_main(void)
{
    pond_init(&game, read_value(best_path, LIMIT, 0));
    game.level = (Volume)read_value(volume_path, HIGH_SOUND, HIGH_SOUND);
    badge_display_run(frame);
}
