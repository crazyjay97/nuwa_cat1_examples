#include "stack.h"

static void launch(Stack *s)
{
    s->axis = s->score % 2;
    s->direction = (s->score / 2) % 2 ? -1 : 1;
    s->motion_ms = 0;
    s->offset = -s->direction * (top(s).size[s->axis] + 10);
}

void stack_init(Stack *s, int best)
{
    *s = (Stack){.best = clamp(best,0,MAX_SCORE)};
    s->layers[0] = (Slab){{0,0},{EDGE,EDGE}};
    launch(s);
}

static void expand(Slab *b)
{
    for (int i=0; i<2; ++i) {
        int n = min2(12, EDGE-b->size[i]);
        b->pos[i] = clamp(b->pos[i]-n/2, 0, EDGE-b->size[i]-n);
        b->size[i] += n;
    }
}

static void land(Stack *s)
{
    Slab b = top(s);
    int a = s->axis;
    int d = mag(s->offset);
    s->piece = moving(s);
    s->age = 0;
    if (d >= b.size[a]) {
        s->hit = MISS;
        s->phase = FINISH;
        s->phase_ms = 0;
        return;
    }

    // Snap near hits, but never turn a completely missed block into a hit.
    int tolerance = min2(5, (b.size[a]+2)/3);
    if (d <= tolerance) {
        s->hit = PERFECT;
        if (++s->streak == 3) {
            expand(&b);
            s->hit = REPAIR;
            s->streak = 0;
        }
    } else {
        s->hit = CUT;
        s->streak = 0;
        s->piece.size[a] = d;
        if (s->offset > 0) {
            s->piece.pos[a] = b.pos[a] + b.size[a];
            b.pos[a] += d;
        }
        b.size[a] -= d;
    }
    ++s->score;
    s->layers[s->score % HISTORY] = b;
    if (s->score > s->best) {
        s->best = s->score;
        s->record = true;
    }
    if (s->score == MAX_SCORE) {
        s->phase = FINISH;
        s->phase_ms = 0;
    } else {
        launch(s);
    }
}

void stack_step(Stack *s, int dt, bool tapped)
{
    // Limit jumps after a delayed display transfer. All timers are relative.
    bool ready = s->age >= SLIDE_MS;
    dt = clamp(dt,0,88);
    s->age = min2(60000, (int)s->age+dt);
    s->phase_ms += dt;
    if (s->phase != PLAY) {
        if (tapped && (s->phase == TITLE || s->phase_ms >= FALL_MS+180)) {
            stack_init(s,s->best);
            s->phase = PLAY;
            s->age = SLIDE_MS;
        }
        return;
    }

    // Judge the position shown on the last completed frame, before advancing.
    if (tapped && ready) {
        land(s);
        return;
    }
    if (s->age < SLIDE_MS) return;
    int width = top(s).size[s->axis];
    int range = width + 10;
    int speed = 89 + min2(84,s->score*3);
    // Narrow targets still afford a readable approach and several tap frames.
    speed = min2(speed, min2(38 + width*2, 10*width));
    int cycle = 4000*range;
    s->motion_ms = (s->motion_ms+dt) % cycle;
    int pos = (int)s->motion_ms*speed/1000 % (4*range);
    s->offset = s->direction * (range - mag(pos - 2*range));
}
