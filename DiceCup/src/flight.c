#include "flight.h"
#include "atlas.h"

enum { STEP_MS = 25, CENTER = SIDE/2, RIM = 164 };

static int random_below(Flight *f, int limit)
{
    f->seed = f->seed * 1664525u + 1013904223u;
    return (int)((f->seed >> 8) % (unsigned)limit);
}

static int length(int x, int y)
{
    int lo = max2(mag(x),mag(y)), hi = mag(x)+mag(y);
    while (lo < hi) {
        int mid = (lo+hi)/2;
        if (mid*mid < x*x+y*y) lo = mid+1;
        else hi = mid;
    }
    return lo;
}

// Each launch uses the gesture direction and scales speed and height with force.
static void launch(Flight *f, DieBody *b, const Cup *cup, const BadgeInput *in)
{
    int angle = random_below(f,360);
    int dx = b->vx + wave(angle,11), dy = b->vy + wave(angle+90,11);
    if (in->tilt_ok && cup->shake.ready) {
        dx += clamp((in->ax-cup->shake.gx)/65,-6,6);
        dy += clamp((in->ay-cup->shake.gy)/65,-6,6);
    }
    int speed = 10 + random_below(f,4) + cup->energy/40;
    int d = length(dx,dy);
    b->vx = d ? dx*speed/d : speed;
    b->vy = d ? dy*speed/d : 0;
    b->vz = 19 + random_below(f,6) + cup->energy/50;
    b->spin = (random_below(f,2) ? 1 : -1) * (2 + random_below(f,2));
}

// Equal masses exchange normal velocity and split the overlap equally.
static void separate(DieBody *a, DieBody *b, int diameter)
{
    int x = b->pose.x - a->pose.x, y = b->pose.y - a->pose.y;
    if (x*x + y*y >= diameter*diameter) return;
    if (!x && !y) x = 1;
    int d = length(x,y), push = (diameter - d + 2)/2;
    a->pose.x -= x*push/d; a->pose.y -= y*push/d;
    b->pose.x += x*push/d; b->pose.y += y*push/d;
    int hit = (a->vx-b->vx)*x + (a->vy-b->vy)*y;
    if (hit <= 0) return;
    int ix = hit*x/(d*d), iy = hit*y/(d*d);
    a->vx -= ix; a->vy -= iy;
    b->vx += ix; b->vy += iy;
}

static void rebound(DieBody *b, int size)
{
    int x = b->pose.x-CENTER, y = b->pose.y-CENTER;
    int r = RIM - size*(49+b->pose.height*23/100)/100;
    if (x*x+y*y <= r*r) return;
    int d = length(x,y);
    b->pose.x = CENTER+x*r/d;
    b->pose.y = CENTER+y*r/d;
    int normal = (b->vx*x + b->vy*y)/d;
    if (normal < 0) return;
    int kick = normal+max2(normal,6);
    b->vx -= x*kick/d;
    b->vy -= y*kick/d;
}

// Swap landing spots so dice can settle without crossing the screen.
static void match_seats(DieBody dice[], const Point seats[], int n)
{
    for (int i=0; i<n; ++i) for (int j=i+1; j<n; ++j) {
        int dx = seats[j].x-seats[i].x, dy = seats[j].y-seats[i].y;
        if ((dice[j].pose.x-dice[i].pose.x)*dx + (dice[j].pose.y-dice[i].pose.y)*dy < 0) {
            DieBody tmp = dice[i]; dice[i] = dice[j]; dice[j] = tmp;
        }
    }
}

void flight_update(Flight *f, const Cup *cup, const BadgeInput *in,
                   const Point seats[], int size, Pose out[])
{
    int n = cup->count, left = cup_remaining(cup,in->ms);
    if (!left) {
        f->active = false;
        for (int i=0; i<n; ++i) out[i] = (Pose){seats[i].x,seats[i].y,0,-1};
        return;
    }
    if (!f->active || f->started != cup->started) {
        f->active = true;
        f->landing = false;
        f->seed = cup->started ^ cup->rng;
        f->started = cup->started;
        f->tick = in->ms - STEP_MS;
        for (int i=0; i<n; ++i)
            f->dice[i] = (DieBody){.pose={seats[i].x,seats[i].y,0,random_below(f,SPIN_FRAMES)}};
    }
    if (!f->landing && left <= LAND_MS) match_seats(f->dice,seats,n);
    f->landing = left <= LAND_MS;
    if (in->ms-f->tick > 100) f->tick = in->ms-100;
    while (in->ms-f->tick >= STEP_MS) {
        f->tick += STEP_MS;
        for (int i=0; i<n; ++i) {
            DieBody *b = &f->dice[i];
            b->previous = b->pose;
            if (!b->pose.height && !f->landing) launch(f,b,cup,in);
            b->pose.height = clamp(b->pose.height+b->vz,0,100);
            b->vz -= 4;
            int spin = b->spin/2 + ((f->tick/STEP_MS)%2 ? b->spin%2 : 0);
            b->pose.frame = (b->pose.frame + spin + SPIN_FRAMES)%SPIN_FRAMES;
            if (f->landing) {
                b->vx /= 2; b->vy /= 2;
                b->pose.height = min2(b->pose.height,left/2);
                b->pose.x += (seats[i].x-b->pose.x)*STEP_MS/max2(STEP_MS,left);
                b->pose.y += (seats[i].y-b->pose.y)*STEP_MS/max2(STEP_MS,left);
            }
            b->pose.x += b->vx;
            b->pose.y += b->vy;
        }
        // A second pass separates dice crowded against the rim.
        for (int pass=0; pass<2; ++pass) {
            for (int i=0; i<n; ++i)
                for (int j=0; j<i; ++j) separate(&f->dice[i],&f->dice[j],size);
            for (int i=0; i<n; ++i) rebound(&f->dice[i],size);
        }
    }
    for (int i=0; i<n; ++i) {
        // Interpolate fixed physics steps at display time to avoid visible jumps.
        DieBody *b=&f->dice[i];
        int t=(int)(in->ms-f->tick);
        out[i]=b->pose;
        out[i].x=b->previous.x+(b->pose.x-b->previous.x)*t/STEP_MS;
        out[i].y=b->previous.y+(b->pose.y-b->previous.y)*t/STEP_MS;
        out[i].height=b->previous.height+(b->pose.height-b->previous.height)*t/STEP_MS;
        if (left <= 100) out[i].frame = -1;
    }
}
