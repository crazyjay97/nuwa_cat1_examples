// Minimal host interface to the exact C game and RGB565 framebuffer.
#include "stack.h"

static Stack game;

__attribute__((export_name("boot")))
void boot(int best) { stack_init(&game,best); }

__attribute__((export_name("frame")))
uint16_t *frame(int dt, int tapped)
{
    stack_step(&game,dt,tapped!=0);
    stack_draw(&game);
    return badge_pixels;
}

__attribute__((export_name("best")))
int best(void) { return game.best; }
