#include <string.h>
#include "display.h"
#include "flight.h"
#include "atlas.h"
#include "labels.h"

// Both targets use the same RGB565 sprites to avoid floating-point work on the badge.
#ifdef __APPLE__
#define ART_SECTION ".section __TEXT,__const\n"
#define SYM "_"
#else
#define ART_SECTION ".section .rodata.dice_art,\"a\"\n"
#define SYM ""
#endif
__asm__(ART_SECTION
    ".balign 16\n.globl " SYM "night\n" SYM "night:\n"
    ".incbin \"assets/night.rgb565\"\n"
    ".globl " SYM "porcelain\n" SYM "porcelain:\n"
    ".incbin \"assets/porcelain.rgb565\"\n.text\n");
extern const uint16_t night[SIDE*SIDE], porcelain[];

#define ICE 0x94dcff
#define WHITE 0xf2faff

typedef struct { int first, side, variants; } Tile;
static const Tile tiles[] = {
    {0,120,1}, {6,92,2}, {18,76,3}, {36,64,3}, {54,45,3}
};
static const int level[] = {0,0,1,2,2,3,3,4,4,4,4,4,4};

static void layout(int count, Point seats[])
{
    static const uint8_t rows[][3] = {
        {0},{1},{2},{3},{2,2},{2,3},{3,3},{2,3,2},{3,2,3},
        {3,3,3},{3,4,3},{4,3,4},{4,4,4}
    };
    static const int spacing[] = {0,0,122,100,99,89,88,72,73,72,67,66,66};
    int dy = count >= 7 ? 63 : count == 4 ? 94 : 89;
    int lines = rows[count][2] ? 3 : rows[count][1] ? 2 : 1;
    for (int r=0, i=0; r<lines; r++) {
        int n = rows[count][r];
        for (int j=0; j<n; j++,i++) {
            int x = 180 + (2*j-n+1)*spacing[count]/2;
            int y = 161 + (2*r-lines+1)*dy/2;
            if (count == 5 && r == 0) x = j ? 233 : 129;
            if (count > 1 && count <= 6) y += (i*7 % 11)-4;
            seats[i] = (Point){x,y};
        }
    }
}

// Cache the background and restore only spans covered by dice and shadows in the last frame.
static uint16_t backdrop[SIDE*SIDE] __attribute__((aligned(32)));
static struct { uint16_t lo,hi; } damage[SIDE];

static void dirty(int y,int l,int r)
{
    if (!damage[y].hi || l<damage[y].lo) damage[y].lo=l;
    if (r>damage[y].hi) damage[y].hi=r;
}

static void restore(bool full)
{
    if (full) memcpy(badge_pixels,backdrop,sizeof backdrop);
    else for (int y=0; y<SIDE; ++y) {
        int l=damage[y].lo,r=damage[y].hi;
        if (!r) continue;
        int offset=y*SIDE+l;
        memcpy(badge_pixels+offset,backdrop+offset,(r-l)*sizeof(uint16_t));
    }
    memset(damage,0,sizeof damage);
}

// Cache one small or medium bank in RAM. Read large sprites from flash row by row.
static uint16_t spin_cache[164*1024] __attribute__((aligned(32)));
static int cached=-1;
static int bank(int n) { return SPIN_FIRST + (n<=2 ? 2 : n<=6 ? 1 : 0)*SPIN_FRAMES; }

static void cache_bank(int n)
{
    int base=bank(n);
    if (cached==base) return;
    size_t bytes=(tile_at[base+SPIN_FRAMES]-tile_at[base])*sizeof(uint16_t);
    if (bytes>sizeof spin_cache) return;
    memcpy(spin_cache,porcelain+tile_at[base],bytes);
    cached=base;
}

// The baker trims transparent margins so each span can be copied without scaling.
static void draw_die(int n, int i, Pose pos, int face)
{
    const uint16_t *p;
    if (pos.frame < 0) {
        Tile t=tiles[level[n]];
        int v=(i+((i/3)%2))%t.variants;
        p=porcelain+tile_at[t.first+6*v+face-1];
    } else {
        int base=bank(n);
        int offset=tile_at[base+pos.frame];
        p=cached==base ? spin_cache+(offset-tile_at[base]) : porcelain+offset;
    }
    unsigned header=*p++;
    int y=pos.y+(int)(header&255)-128;
    for (int rows=header>>8; rows>0; --rows,++y) {
        unsigned span=*p++;
        int x=pos.x+(int)(span&255)-128, len=span>>8;
        int l=max2(0,x), r=min2(SIDE,x+len);
        if ((unsigned)y<SIDE && l<r) {
            memcpy(badge_pixels+y*SIDE+l,p+(l-x),(r-l)*sizeof *p);
            dirty(y,l,r);
        }
        p+=len;
    }
}

// Precompute the radius and falloff for each elliptical shadow before drawing rows.
static void shadow(Pose p,int size)
{
    int r=size*61/100, x=p.x+2, y=p.y+size/5+p.height/3;
    int scale=((25-p.height/6)<<16)/(r*r), half=r;
    for (int j=0; j<=r/2; ++j) {
        int span=r*r-4*j*j;
        while (half*half>span) --half;
        int l=max2(-half,-x), rgt=min2(half+1,SIDE-x);
        for (int k=0;k<(j?2:1);++k) {
            int row=y+(k?-j:j);
            if ((unsigned)row>=SIDE || l>=rgt) continue;
            dirty(row,x+l,x+rgt);
            uint16_t *dst=badge_pixels+row*SIDE+x+l;
            for(int i=l; i<rgt; ++i,++dst) {
                int f=32-((span-i*i)*scale>>16);
                *dst=(uint16_t)((((*dst&0xf81fu)*f>>5)&0xf81fu) |
                                (((*dst&0x07e0u)*f>>5)&0x07e0u));
            }
        }
    }
}

// Two blue highlights orbit opposite each other. Cache angles and radial brightness.
typedef struct { uint16_t offset; uint8_t phase, power; } Glow;
static Glow rim[6800];
static int points;
static uint16_t lights[180][16];

static void prepare_rim(void)
{
    for (int y=0; y<179; ++y) for (int x=y?-178:1; x<179; ++x) {
        int dist=mag(x*x+y*y-172*172);
        if (dist>=2064) continue;
        int lo=0,hi=179;
        while (lo<hi) {
            int a=(lo+hi)/2;
            if (wave(a+90,1024)*y>wave(a,1024)*x) lo=a+1;
            else hi=a;
        }
        int q=256-dist*256/2064;
        int intensity=q*q*15/65536;
        if (intensity && points<(int)(sizeof rim/sizeof *rim))
            rim[points++]=(Glow){y*SIDE+x,lo,intensity};
    }
    for (int a=0;a<180;a++) {
        int tail=max2(0,100-a);
        int hot=max2(0,20-min2(a,180-a));
        for (int p=0;p<16;p++) {
            int k=(tail*tail/100+hot*6)*p/15;
            int r=min2(20,k*hot/180), g=min2(36,k/5), b=min2(10,k/7);
            lights[a][p]=(r<<11)|(g<<5)|b;
        }
    }
}

static uint16_t tint(uint16_t bg,uint16_t add)
{
    int r=min2(31,(bg>>11)+(add>>11));
    int g=min2(63,((bg>>5)&63)+((add>>5)&63));
    int b=min2(31,(bg&31)+(add&31));
    return (uint16_t)((r<<11)|(g<<5)|b);
}

static void light(const Cup *cup,uint32_t now)
{
    if (cup->rolling) {
        int turn=(int)((now-cup->started)%1200)*3/10%180;
        const int center=180*SIDE+180;
        for (int i=0;i<points;i++) {
            Glow g=rim[i];
            int a=turn-g.phase;
            if (a<0) a+=180;
            uint16_t add=lights[a][(g.power*(192+cup->energy*64/100))>>8];
            badge_pixels[center+g.offset]=tint(backdrop[center+g.offset],add);
            badge_pixels[center-g.offset]=tint(backdrop[center-g.offset],add);
        }
    } else if (cup->flash) {
        int t=clamp((int)(now-cup->landed),0,FLASH_MS);
        ring(180,180,174,2,mix(ICE,0x173454,t,FLASH_MS));
    }
}

static void control(int x, bool plus, bool enabled, bool pressed)
{
    int y=CONTROL_Y;
    Ink edge=pressed ? ICE : enabled ? 0x487199 : 0x202f41;
    Ink fill=pressed ? 0x1a6496 : enabled ? 0x142b44 : 0x0c1929;
    disc(x,y,27,edge);
    disc(x,y,26,fill);
    Ink c=enabled?ICE:0x465465;
    box(x-10,y-2,21,5,c);
    disc(x-10,y,2,c);
    disc(x+10,y,2,c);
    if (plus) {
        box(x-2,y-10,5,21,c);
        disc(x,y-10,2,c);
        disc(x,y+10,2,c);
    }
}

static void number(const Label font[], int num, int x, int y, int step)
{
    if (num>=10) {
        label(font+num/10,x-step/2,y,WHITE);
        x+=step/2;
    }
    label(font+num%10,x,y,WHITE);
}

static void controls(const Cup *cup, const BadgeInput *in)
{
    bool enabled=cup->audio_ready && !cup->muted;
    label(enabled?&speaker_on:&speaker_off,111,54,enabled?ICE:0x8090a2);
    int total=cup_total(cup);
    number(digits,total,180,46,25);
    label(total == 1 ? &point_label : &points_label, total>9?222:209, 53, 0xaccce4);
    control(MINUS_X,false,cup->count>1,cup->pressed==REMOVE);
    control(PLUS_X,true,cup->count<MAX_DICE,cup->pressed==ADD);
    number(small,cup->count,169,CONTROL_Y,18);
    label(cup->count == 1 ? &die_label : &dice_label,cup->count>9?205:196,CONTROL_Y+3,0xacbed5);
    if (!in->tilt_ok) label(&tap_text,180,320,ICE);
}

void cup_prepare(int count)
{
    static bool ready;
    if (!ready) {
        memcpy(backdrop,night,sizeof backdrop);
        prepare_rim();
        ready=true;
    }
    cache_bank(count);
}

void cup_draw(const Cup *cup, const BadgeInput *in)
{
    static Flight flight;
    Point seats[MAX_DICE];
    Pose poses[MAX_DICE];
    int order[MAX_DICE];
    int n=cup->count,size=tiles[level[n]].side;
    layout(n,seats);
    flight_update(&flight,cup,in,seats,size,poses);
    static bool flying;
    cup_prepare(n);
    restore(!flying || !cup->rolling);
    flying=cup->rolling;
    light(cup,in->ms);
    for (int i=0;i<n;i++) {
        shadow(poses[i],size);
        int j=i;
        while(j && poses[order[j-1]].height>poses[i].height) {
            order[j]=order[j-1];
            --j;
        }
        order[j]=i;
    }
    for(int i=0;i<n;i++) {
        int j=order[i];
        draw_die(n,j,poses[j],cup->faces[j]);
    }
    if (!cup->rolling) controls(cup,in);
}
