#include "stack.h"
#include "user_main.h"
#include <stddef.h>
#include "liot_fs_api.h"

static const char path[] = "halostack.best";
static Stack game;

static int load_score(void)
{
    LFILE f = liot_fopen(path,"r");
    if (f < 0) return 0;
    uint32_t value[2];
    int n = liot_fread(value,1,sizeof value,f);
    liot_fclose(f);
    return n == sizeof value && value[0] <= MAX_SCORE && value[0] == ~value[1] ? (int)value[0] : 0;
}

static void frame(BadgeInput *input)
{
    static uint32_t last;
    static bool touching;
    badge_read_touch(input);
    bool tapped = input->touched || (!touching && (input->down || input->released));
    touching = input->down;
    Phase before = game.phase;
    uint32_t elapsed = input->ms - last;
    last = input->ms;
    stack_step(&game,elapsed > 88 ? 88 : (int)elapsed,tapped);
    if (before == PLAY && game.phase == FINISH && game.record) {
        // At most one small write per game, outside active play.
        LFILE f = liot_fopen(path,"w");
        if (f >= 0) {
            uint32_t value[2] = {(uint32_t)game.best, ~(uint32_t)game.best};
            liot_fwrite(value,1,sizeof value,f);
            liot_fclose(f);
        }
    }
    input->frame_ms = game.phase == PLAY || game.phase_ms < 1000 ? 25 : 50;
    if (game.phase == FINISH && game.phase_ms > 1200) {
        input->skip_refresh = true;
        return;
    }
    stack_draw(&game);
}

void user_main(void)
{
    stack_init(&game,load_score());
    badge_display_run(frame);
}
