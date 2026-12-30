#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "stack.h"

static Stack g;

static void frame(FILE *f)
{
    stack_draw(&g);
    for (int y=0;y<SIDE;++y) {
        unsigned char row[SIDE*3];
        for (int x=0;x<SIDE;++x) {
            int dx=x-180,dy=y-180;
            unsigned c=dx*dx+dy*dy<180*180 ? badge_pixels[y*SIDE+x]:0;
            row[3*x]=(c>>11)*255/31;
            row[3*x+1]=((c>>5)&63)*255/63;
            row[3*x+2]=(c&31)*255/31;
        }
        assert(fwrite(row,1,sizeof row,f)==sizeof row);
    }
}
static void snap(const char *name)
{
    char path[96];
    snprintf(path,sizeof path,"gccout/%s.ppm",name);
    FILE *f=fopen(path,"wb"); assert(f);
    fprintf(f,"P6\n360 360\n255\n");
    frame(f); fclose(f);
}
static void land_at(int offset)
{
    g.age=SLIDE_MS+40;
    g.offset=offset;
    stack_step(&g,25,true);
}

static void checks(void)
{
    stack_init(&g,0);
    assert(g.phase==TITLE);
    stack_step(&g,0,true);
    assert(g.phase==PLAY && g.score==0);
    land_at(12);
    assert(g.score==1 && g.axis==1 && top(&g).pos[0]==12 && top(&g).size[0]==64);
    assert(g.piece.pos[0]==76 && g.piece.size[0]==12);
    stack_step(&g,25,true);
    assert(g.score==1);
    land_at(-7);
    assert(g.score==2 && g.hit==CUT && top(&g).size[1]==69 && top(&g).pos[1]==0);
    assert(g.piece.pos[1]==-7 && g.piece.size[1]==7);
    land_at(5); land_at(-4); land_at(0);
    assert(g.score==5 && g.hit==REPAIR && top(&g).size[0]==76 && top(&g).size[1]==76);
    land_at(-76);
    assert(g.phase==FINISH && g.best==5 && g.record);
    stack_step(&g,25,true); assert(g.phase==FINISH);
    for (int i=0;i<40;++i) stack_step(&g,25,false);
    stack_step(&g,25,true);
    assert(g.phase==PLAY && g.best==5 && !g.record && g.score==0);
    land_at(75); land_at(-75);
    assert(top(&g).size[0]==1 && top(&g).size[1]==1);
    land_at(-1); assert(g.phase==FINISH && !g.record);
    for (int step=16; step<=88; ++step) {
        stack_init(&g,0);
        stack_step(&g,16,true);
        land_at(75); land_at(75);
        for (int i=0;i<130 && g.offset!=0;++i) stack_step(&g,step,false);
        assert(g.offset==0);
        stack_step(&g,step,true);
        assert(g.score==3 && g.hit==PERFECT);
    }
    {
        stack_init(&g,0);
        stack_step(&g,16,true);
        for(int i=0;i<MAX_SCORE;++i) {
            assert(g.axis==i%2);
            if (i%491==0) stack_draw(&g);
            land_at(0);
        }
        assert(g.score==MAX_SCORE && g.phase==FINISH);
        for(int i=0;i<30;i++) {stack_step(&g,33,false);stack_draw(&g);}
    }
    uint32_t r=91;
    for (int i=0;i<30000;i++) {
        r=r*1664525u+1013904223u;
        stack_step(&g,(int)(r%102),(r>>28)==1);
        Slab b=top(&g);
        for (int a=0;a<2;a++) {
            assert(b.size[a]>0 && b.pos[a]>=0 && b.pos[a]+b.size[a]<=EDGE);
        }
        if (!(i%31)) stack_draw(&g);
    }
}

static void demo(bool video)
{
    static const int offsets[]={0,11,-15,2,0,0,13,9,17,12,9,2,9,9,6,9,0,1,0};
    stack_init(&g,0);
    bool saved=false;
    for(int i=0;i<1100;++i) {
        bool tap=i==54;
        if (g.phase==PLAY && g.age>=SLIDE_MS) {
            int count=(int)(sizeof offsets/sizeof offsets[0]);
            tap=g.score<count ? g.offset*g.direction>=offsets[g.score] :
                g.motion_ms>0 && mag(g.offset)>=top(&g).size[g.axis];
        }
        stack_step(&g,25,tap);
        if(video) frame(stdout);
        else {
            if (i==21) snap("title");
            if (i==72) snap("start");
            if (g.score==6 && !g.age) snap("repair");
            if (g.score==9 && g.age==200) snap("cut");
            if (g.score==12 && g.age==500) snap("play");
            if (g.phase==FINISH && g.phase_ms>=1000 && !saved) {snap("end");saved=true;}
        }
        if (g.phase==FINISH && g.phase_ms>=1900) break;
    }
    assert(g.phase==FINISH && g.score==19);
}

int main(int argc,char **argv)
{
    if(argc>1 && !strcmp(argv[1],"--movie")) {demo(true);return 0;}
    checks();demo(false);
    puts("PASS: two-axis cuts, perfects, repair, miss, retry, high score, 9999 levels and 30000 random frames.");
}
