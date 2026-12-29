// MoonBun / original RGB565 drawing routines. All coordinates are screen pixels.
#pragma once
#include "badge.h"

#define NIGHT 0x22183e
#define MILK  0xfff5df
#define GOLD  0xffce58
#define MINT  0x74ffe2

// 5x7 letterforms, one row per byte.
static const uint8_t glyph[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,6,8,16,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},
    {17,27,21,21,17,17,17}, {14,17,17,17,17,17,14}, {17,25,25,21,19,19,17},
    {30,17,17,30,17,17,30}, {17,17,17,17,17,17,14}, {31,4,4,4,4,4,4},
    {14,4,4,4,4,4,14}, {16,16,16,16,16,16,31}, {14,17,16,16,16,17,14},
    {17,17,17,31,17,17,17}, {1,1,2,4,8,16,16}, {17,17,10,4,10,17,17},
    {15,16,16,14,1,1,30}, {14,17,17,31,17,17,17}, {30,17,17,30,20,18,17}
};

static void text(const char *s, int cx, int y, int scale, Ink color)
{
    const char *abc = "0123456789MONBUTILCH/XSAR";
    int len = 0;
    while (s[len]) ++len;
    int x = cx - (len * 6 - 1) * scale / 2;
    for (; *s; ++s, x += 6 * scale) {
        int k = 0;
        while (abc[k] && abc[k] != *s) ++k;
        if (!abc[k]) continue;
        for (int j = 0; j < 7; ++j)
            for (int i = 0; i < 5; ++i)
                if (glyph[k][j] & (16 >> i))
                    box(x + i * scale, y + j * scale, scale, scale, color);
    }
}

static void shine(int x, int y, int r, Ink c)
{
    for (int i = -r; i <= r; ++i) {
        int w = (r - mag(i)) * (r - mag(i)) / (r * 2);
        if (!i) w = r;
        box(x - w, y + i, 2*w + 1, 1, c);
    }
}

// A five-pointed star, filled by symmetric scan lines.
static void gold_star(int x, int y, int r)
{
    for (int j = -r; j <= r; ++j) {
        int h = j * 100 / r;
        int w = h < -32 ? (h+100)*42/100 : h < -21 ? 30+(h+32)*6 :
                h < 26 ? 96-(h+21)*106/100 : 46+(h-26)*22/100;
        int gap = h < 59 ? 0 : (h-59)*144/100;
        w = max2(0,w*r/100);
        gap = gap*r/100;
        Ink c = h < -16 ? 0xfff4a0 : h < 39 ? GOLD : 0xff9c36;
        box(x-w, y+j, w-gap+1, 1, c);
        box(x+gap, y+j, w-gap+1, 1, c);
    }
    if (r >= 14) {
        oval(x-5,y+2,2,3,NIGHT);
        oval(x+5,y+2,2,3,NIGHT);
        box(x-1,y+6,3,1,NIGHT);
        shine(x-6,y-5,3,0xffffff);
    }
}

static void planet(int x, int y, int t)
{
    // A tilted ring, with its far half hidden by the planet.
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) {
            disc(x,y,26,0x643876);
            disc(x-1,y-2,24,0xf9778c);
            disc(x-4,y-5,21,0xffad8d);
            oval(x-6,y-14,10,3,0xffd79e);
            line(x-19,y+1,x+14,y-10,4,0xf88887);
            line(x-3,y+14,x+15,y+8,3,0xc55685);
        }
        for (int i=0; i<=180; ++i) {
            int u=wave(i+90,40);
            int v=wave(i,8)*(pass ? 1 : -1) - u/3;
            disc(x+u,y+v,2,pass ? 0xffddac : 0xbc70a4);
        }
    }
    disc(x + wave(t/19,36), y - 33 + wave(t/12,4), 3, 0xf8d1ee);
}

static void sky(int t, bool shower, int px, int py)
{
    gradient(0,175,shower ? 0x281645 : 0x0b1030,shower ? 0x8c366f : 0x343575);
    gradient(175,SIDE,shower ? 0x8c366f : 0x343575,shower ? 0xff995f : 0xe8779d);
    for (int i=0; i<112; ++i) {
        int x = (i*137 + i*i*23 + 51) % SIDE + (180-px)/(9+i%9);
        int y = (i*83 + (i%7)*31 + 11) % 298 + (180-py)/20;
        int tw = wave(t/7+59*i, 3);
        Ink c = mix(0x66548e,i%2 ? 0xffddbd : 0xabedff,tw+4,7);
        if (i%9 == 0) shine(x,y,4+tw,c);
        else box(x,y,1+i%2,1+i%2,c);
    }
    planet(79+(180-px)/18,110+wave(t/28,3)+(180-py)/20,t);
    // Overlapping moonlit hills, with a warm strip along the ridge.
    for (int x=0; x<SIDE; ++x) {
        int y=246+wave(x*2-110,17)+wave(x*5,4);
        box(x,y,1,100,0xf495a7);
        box(x,y+3,1,97,0x7b5188);
        y=265+wave(x+292,14)+wave(x*3,9);
        box(x,y,1,94,0x493870);
        y=279+wave(x-90,9)+wave(x*2+80,5);
        box(x,y,1,90,0x211e49);
    }
    for (int i=0; i<16; ++i) {
        int x=38+(i*73)%285;
        if (x>87 && x<273) continue;
        int h=18+i%5*4;
        for (int j=0;j<h;++j) box(x-j/5,284-h+j,1+2*(j/5),1,0x211e49);
    }
    for (int i=0; i<11; ++i)
        box(80+i*19,321+wave(i*73,10)+wave(t/9+i*83,3),2,2,0x9876b1);
}

static void bunny(int x, int y, int t, int lean, bool happy)
{
    const Ink shade = 0xffc7bb;
    int swish = wave(t/5, 4);
    // Wind-blown mint scarf.
    for (int pass=0; pass<2; ++pass) {
        for (int i=0;i<51;++i) {
            int yy=y+22+i/5+wave(t/4+i*7,5);
            disc(x-15-i,yy,pass ? 5 : 8,pass ? (i>41 ? 0x219dba : MINT) : NIGHT);
        }
    }
    for (int d=-1;d<=1;d+=2) {
        int u=x+14*d;
        int v=y+34+d*swish/2;
        oval(u,v,12,11,NIGHT);
        oval(u,v,9,8,shade);
        oval(u,v-2,8,6,MILK);
    }
    oval(x,y+23,25,19,NIGHT);
    oval(x,y+23,22,16,MILK);
    for (int d=-1;d<=1;d+=2) {
        int u=x+d*29, v=y+19-d*swish;
        oval(u,v,10,10,NIGHT);
        oval(u,v,7,7,MILK);
        // Ears sway independently of the body.
        u=x+lean+16*d;
        int end=u+6*d+swish-lean;
        for (int pass=0;pass<3;++pass) {
            int r=pass==0 ? 11 : pass==1 ? 8 : 4;
            for (int i=0;i<=25;++i)
                disc(u+(end-u)*i/25,y-17-i,r,pass==0 ? NIGHT : pass==1 ? MILK : 0xff99a1);
        }
    }
    oval(x,y+18,27,10,NIGHT);
    oval(x,y+18,24,7,0x20aeae);
    oval(x,y+16,23,6,MINT);
    disc(x+13,y+24,7,NIGHT);
    disc(x+13,y+24,5,GOLD);
    box(x+12,y+22,2,2,MILK);
    x += lean;
    oval(x,y-4,38,29,NIGHT);
    oval(x,y-4,35,26,shade);
    oval(x,y-7,35,25,MILK);
    oval(x-9,y-24,10,3,0xffffff);
    for (int d=-1;d<=1;d+=2) {
        int u=x+lean/2+14*d;
        oval(x+23*d,y+5,6,3,0xff97a1);
        if (happy || t%3800>3620) {
            line(u-4,y,u,y-4,3,NIGHT);
            line(u,y-4,u+4,y,3,NIGHT);
        } else {
            oval(u,y-3,4,6,NIGHT);
            disc(u-1,y-5,1,0xffffff);
        }
        line(x,y+4,x+d*3,y+7,2,NIGHT);
        line(x+d*3,y+7,x+d*6,y+5,2,NIGHT);
    }
    oval(x,y+2,3,2,0xdf6280);
}
