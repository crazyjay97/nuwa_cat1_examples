#include "badge.h"
#include "user_main.h"
#include "art.h"

#define Q 16
#define BONUS_MS 8000
#define CAL_SAMPLES 8
#define DEAD_ZONE 24

typedef struct {
    int x,y,vx,vy;             // Position and velocity in sixteenths of a pixel.
    int zero_x,zero_y,zero_z, pitch_scale, samples;
    int aim_x,aim_y, follow;
    int sx,sy, score, chain, bonus;
    int burst_x,burst_y, burst, idle;
    int trail_x[9],trail_y[9];
    uint32_t last, seed;
    bool started;
} Game;

static Game g = {.x=180*Q, .y=174*Q, .sx=268, .sy=122, .seed=7321};

static int random_below(int n)
{
    g.seed = g.seed*1664525u + 1013904223u;
    return (int)((g.seed >> 8) % (unsigned)n);
}

static int distance2(int dx,int dy) { return dx*dx+dy*dy; }

static int length_ceil(int x,int y)
{
    int d2=distance2(x,y), lo=max2(mag(x),mag(y)), hi=mag(x)+mag(y);
    while (lo<hi) {
        int mid=(lo+hi)/2;
        if (mid*mid<d2) lo=mid+1;
        else hi=mid;
    }
    return lo;
}

static void read_tilt(const BadgeInput *in,int *ax,int *ay)
{
    *ax=*ay=0;
    if (!in->tilt_ok || !(in->ax || in->ay || in->az)) {
        if (g.samples<CAL_SAMPLES) g.samples=0;
        return;
    }
    if (g.samples<CAL_SAMPLES) {
        // Restart the resting average if the player is still moving the board.
        if (mag(in->ax-g.zero_x)>=DEAD_ZONE || mag(in->ay-g.zero_y)>=DEAD_ZONE ||
            mag(in->az-g.zero_z)>=DEAD_ZONE) g.samples=0;
        ++g.samples;
        g.zero_x+=(in->ax-g.zero_x)/g.samples;
        g.zero_y+=(in->ay-g.zero_y)/g.samples;
        g.zero_z+=(in->az-g.zero_z)/g.samples;
        if (g.samples==CAL_SAMPLES) {
            g.pitch_scale=length_ceil(g.zero_y,g.zero_z);
            // Map +Y to screen up on a flat board. Assume screen up near vertical.
            if (g.zero_z < -DEAD_ZONE) g.pitch_scale=-g.pitch_scale;
        }
        return;
    }
    *ax=g.zero_x-in->ax;
    // Project onto the tangent of the resting YZ vector. Near upright,
    // pitch changes Z almost exclusively. Edge-on, fall back to raw Y.
    *ay=mag(g.pitch_scale)<DEAD_ZONE ? g.zero_y-in->ay :
        (g.zero_y*in->az-g.zero_z*in->ay)/g.pitch_scale;
    if (mag(*ax)<DEAD_ZONE) *ax=0;
    if (mag(*ay)<DEAD_ZONE) *ay=0;
}

static void next_star(void)
{
    // Keep every target away from the score and at least a short flight away.
    for (int i=0;i<20;++i) {
        int x = 65 + random_below(231);
        int y = 98 + random_below(145);
        if (distance2(x-180,y-180)>122*122 || distance2(x-79,y-110)<45*45) continue;
        if (distance2(x-g.x/Q,y-g.y/Q)<94*94) continue;
        g.sx=x;
        g.sy=y;
        return;
    }
    g.sx=g.x/Q<180 ? 280 : 80;
    g.sy=193;
}

static void catch_star(void)
{
    g.burst_x=g.sx;
    g.burst_y=g.sy;
    g.burst=650;
    g.score = min2(9999, g.score+(g.bonus ? 2 : 1));
    if (!g.bonus && ++g.chain == 5) {
        g.bonus=BONUS_MS;
        g.chain=0;
    }
    next_star();
}

static void update(BadgeInput *in)
{
    int dt = (int)(in->ms-g.last);
    g.last=in->ms;
    dt=clamp(dt,1,100);
    g.burst=max2(0,g.burst-dt);
    g.bonus=max2(0,g.bonus-dt);
    g.idle=min2(30000,g.idle+dt);
    bool on_score=in->tilt_ok && mag(in->x-180)<=60 && in->y<=64;
    if (on_score && in->released && mag(in->dx)<16 && mag(in->dy)<16) {
        g.samples=0;
        g.vx=g.vy=g.follow=0;
    }
    int ax,ay;
    read_tilt(in,&ax,&ay);
    if (!on_score && (in->down || in->released)) {
        g.aim_x=clamp(in->x,0,359);
        g.aim_y=clamp(in->y,0,359);
        g.follow=1150;
    } else {
        g.follow=max2(0,g.follow-dt);
    }
    if (g.follow || ax || ay) {
        if (!g.started) g.seed+=in->ms;
        g.started=true;
        g.idle=0;
    }
    if (!g.started) return;
    for (int i=8;i>0;--i) {
        g.trail_x[i]=g.trail_x[i-1];
        g.trail_y[i]=g.trail_y[i-1];
    }
    g.trail_x[0]=g.x/Q;
    g.trail_y[0]=g.y/Q;
    // Damped steering. Touch always wins over the accelerometer.
    int ux=g.follow ? (g.aim_x*Q-g.x)/3 : ax*2;
    int uy=g.follow ? (g.aim_y*Q-g.y)/3 : ay*2;
    int speed=g.bonus ? 320 : 244;
    int response=g.follow ? 80 : 165;
    g.vx+=(clamp(ux,-speed,speed)-g.vx)*min2(response,dt)/response;
    g.vy+=(clamp(uy,-speed,speed)-g.vy)*min2(response,dt)/response;
    if (mag(g.vx)<4 && !ux) g.vx=0;
    if (mag(g.vy)<4 && !uy) g.vy=0;
    g.x+=g.vx*dt/50;
    g.y+=g.vy*dt/50;
    // Constrain the body to a circular arena, clear of the HUD.
    int dx=g.x-180*Q,dy=g.y-180*Q;
    if (distance2(dx,dy) > (124*Q)*(124*Q)) {
        int radius=length_ceil(dx,dy);
        g.x=180*Q+dx*124*Q/radius;
        g.y=180*Q+dy*124*Q/radius;
    }
    g.y=clamp(g.y,91*Q,259*Q);
    if (distance2(g.x/Q-g.sx,g.y/Q-g.sy)<=35*35) catch_star();
}

static void meteors(int t)
{
    for (int i=0;i<14;++i) {
        int p=(t/(3+i%3)+i*113)%445;
        int x=(i*197+500-p*2/3)%500-70, y=p-40;
        Ink c=i%2 ? 0xffdf88 : MINT;
        for (int j=5;j>0;--j)
            line(x+j*4,y-j*6,x+(j-1)*4,y-(j-1)*6,2,mix(c,0x71396b,j,6));
        shine(x,y,6,c);
    }
}

static void hud(int t,bool tilt_ok)
{
    int score=g.score;
    char digits[]="0000";
    for (int i=3;i>=0;--i) { digits[i]=(char)('0'+score%10); score/=10; }
    gold_star(138,35,10);
    const char *status=tilt_ok && g.samples<CAL_SAMPLES ? "CAL" : digits;
    text(status,191,27,3,NIGHT);
    text(status,191,25,3,MILK);
    if (g.bonus) {
        box(143,54,74,6,NIGHT);
        box(145,55,g.bonus*70/BONUS_MS,4,GOLD);
        text("X2",180,298,3,GOLD);
    } else {
        for (int i=-2;i<=2;++i) {
            int x=180+16*i;
            disc(x,57,5,0x655888);
            disc(x,57,4,i+2<g.chain ? GOLD : 0x10183a);
        }
        if (!g.started || g.idle>8000) {
            if (!g.started) {
                for (int i=-2;i<=2;i+=2)
                    for (int j=-2;j<=4;j+=2)
                        text("MOONBUN",180+i,265+j,4,NIGHT);
                text("MOONBUN",180,265,4,MILK);
            }
            int y=305+wave(t/6,2);
            text(tilt_ok ? "TILT / TOUCH" : "TOUCH",180,y,2,MINT);
        }
    }
}

static void badge_frame(BadgeInput *in)
{
    badge_read_touch(in);
    badge_read_tilt(in);
    update(in);
    int t=(int)(in->ms%3600000u);
    int x=g.x/Q, y=g.y/Q+wave(t/7,4);
    sky(t,g.bonus>0,x,y);
    if (g.bonus) meteors(t);
    for (int i=8;i>=0;--i) {
        if (g.trail_x[i] && distance2(x-g.trail_x[i],y-g.trail_y[i])>32*32)
            shine(g.trail_x[i],g.trail_y[i]+wave(t/4+i*91,8),10-i,
                  mix(g.bonus ? GOLD : MINT,0x9268b1,i,10));
    }
    if (in->down && g.follow) ring(g.aim_x,g.aim_y,15+wave(t/4,3),2,MINT);
    int sy=g.sy+wave(t/5,4);
    for (int i=0;i<3;++i) {
        int a=t/9+i*120;
        shine(g.sx+wave(a,29),sy+wave(a+90,29),4,0xffecac);
    }
    gold_star(g.sx,sy,19+wave(t/4,2));
    bunny(x,y,t,clamp(g.vx/50,-5,5),g.burst>0);
    if (g.burst) {
        int r=(650-g.burst)*87/650;
        for (int i=0;i<12;++i) {
            int a=i*30+r/4;
            shine(g.burst_x+wave(a,r),g.burst_y+wave(a+90,r),1+g.burst/77,i%2 ? GOLD : MILK);
        }
    }
    hud(t,in->tilt_ok);
}

void user_main(void) { badge_display_run(badge_frame); }
