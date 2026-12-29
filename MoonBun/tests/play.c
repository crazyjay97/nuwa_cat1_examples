// Host-side regression test. Link the same paint.c used on the badge.
#include <assert.h>
#include <stdio.h>
#include "../src/app.c"
void badge_read_touch(BadgeInput *in) { (void)in; }
void badge_read_tilt(BadgeInput *in) { (void)in; }
void badge_display_run(BadgeFrame draw) { (void)draw; }

static void snapshot(const char *path)
{
    FILE *file=fopen(path,"wb");
    assert(file);
    fprintf(file,"P6\n360 360\n255\n");
    for(int y=0;y<360;++y) for(int x=0;x<360;++x) {
        unsigned p=distance2(x-180,y-180)<180*180 ? badge_pixels[y*360+x] : 0;
        fputc((p>>11)*255/31,file);
        fputc(((p>>5)&63)*255/63,file);
        fputc((p&31)*255/31,file);
    }
    fclose(file);
}

static void check_pitch(int y0,int z0,int y,int z,int direction)
{
    g=(Game){.x=180*Q,.y=174*Q};
    BadgeInput in={.tilt_ok=true,.ax=(!y0 && !z0) ? 500 : 0,.ay=y0,.az=z0};
    for (int i=0;i<CAL_SAMPLES;++i) { in.ms+=50; update(&in); }
    assert(g.samples==CAL_SAMPLES && !g.started);
    in.ay=y0+5; in.az=z0-7;
    in.ms+=50; update(&in);
    assert(!g.started);
    in.ay=y; in.az=z;
    in.ms+=50; update(&in);
    assert(g.x==180*Q && (g.y-174*Q)*direction>0);
}

static void check_tilt(void)
{
    Game initial=g;
    check_pitch(0,500,80,494,-1);
    check_pitch(0,500,-80,494,1);
    check_pitch(0,-500,80,-494,-1);
    check_pitch(400,300,442,234,-1);
    check_pitch(400,300,348,359,1);
    // At vertical, Y changes by less than the old dead zone in both directions.
    check_pitch(500,0,494,-80,-1);
    check_pitch(500,0,494,80,1);
    check_pitch(-500,0,-494,80,-1);
    check_pitch(-500,0,-494,-80,1);

    check_pitch(0,0,80,0,-1);
    g=initial;
    BadgeInput in={.tilt_ok=true,.az=500};
    for (int i=0;i<5;++i) { in.ms+=50; update(&in); }
    in.ay=500; in.az=0;
    in.ms+=50; update(&in);
    assert(g.samples==1);
    in.tilt_ok=false;
    in.ms+=50; update(&in);
    assert(!g.samples);
    in.tilt_ok=true;
    for (int i=0;i<CAL_SAMPLES;++i) { in.ms+=50; update(&in); }
    in.ax=80; in.ay=494;
    in.ms+=50; update(&in);
    assert(g.x<180*Q && g.y==174*Q);
    in.down=true; in.x=260; in.y=220;
    in.ms+=50; update(&in);
    assert(g.vx>0 && g.vy>0 && g.follow);
    in.down=false; in.released=true; in.x=180; in.y=35;
    in.ax=0; in.ay=300; in.az=400;
    g.score=7;
    int x=g.x,y=g.y;
    in.ms+=50; update(&in);
    assert(g.samples==1 && !g.follow && !g.vx && !g.vy);
    in.released=false;
    for (int i=0;i<CAL_SAMPLES+2;++i) { in.ms+=50; update(&in); }
    assert(g.score==7 && g.x==x && g.y==y);
    in.ay=360; in.az=347;
    in.ms+=50; update(&in);
    assert(g.y<y && g.x==x);
    g=initial;
}

int main(void)
{
    check_tilt();
    BadgeInput in={.tilt_ok=true,.az=500};
    for(int i=0;i<13;++i) { in.ms+=50; badge_frame(&in); }
    snapshot("start.ppm");
    assert(!g.started);
    in.ax=-120;
    in.ms+=50;
    badge_frame(&in);
    assert(g.x>180*Q);
    in.tilt_ok=false;
    for (int i=0;i<6;++i) {
        int prev=g.score;
        in.x=g.sx; in.y=g.sy;
        for(int j=0;j<28 && prev==g.score;++j) {
            in.ms+=50;
            in.released=(j==0);
            badge_frame(&in);
        }
        assert(g.score==prev+(i==5 ? 2 : 1));
        if(i==4) {
            assert(g.bonus==BONUS_MS);
            in.released=false;
            for (int k=0;k<9;++k) { in.ms+=50; badge_frame(&in); }
            snapshot("meteor.ppm");
        }
    }
    in.released=false;
    for (int i=0;i<165;++i) { in.ms+=50; update(&in); }
    assert(!g.bonus);
    for (int i=0;i<10000;++i) {
        in.ms+=100; in.down=true;
        in.x=random_below(360); in.y=random_below(360);
        update(&in);
        assert(distance2(g.x/Q-180,g.y/Q-180)<126*126);
    }
    puts("Passed: 3-axis tilt, recalibration, idle, tap, bonus, timeout and 10000 boundary checks.");
}
