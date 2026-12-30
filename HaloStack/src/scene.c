#include "stack.h"
#include "type.h"

#if defined(__wasm__)
#include "sky.h"
#else
#ifdef __APPLE__
#define SKY_SECTION ".section __TEXT,__const\n.balign 16\n.globl _sky\n_sky:\n"
#else
#define SKY_SECTION ".section .rodata.sky,\"a\"\n.balign 16\n.globl sky\nsky:\n"
#endif
__asm__(SKY_SECTION ".incbin \"assets/sky.rgb565\"\n.text\n");
extern const uint16_t sky[SIDE*SIDE];
#endif

#define LIGHT 0xf7fbff
#define GOLD 0xffdf85
#define MINT 0x71ffea
#define NIGHT 0x0d1232

static Ink color_at(int layer)
{
    static const Ink keys[] = {
        0x22efd0,0x6efa83,0xffce45,0xff8151,0xff518f,0xe15aff,
        0x8760ff,0x4783ff,0x26ceff,0x22efd0
    };
    int k=(layer+108)%27;
    return mix(keys[k/3],keys[k/3+1],k%3,3);
}

static void spark(int x, int y, int r, Ink color)
{
    if (r < 1) return;
    box(x-r,y,2*r+1,1,color);
    box(x,y-r,1,2*r+1,color);
    if (r>2) box(x-1,y-1,3,3,LIGHT);
}

static void atmosphere(int t)
{
    // One sequential copy. The board only needs a single writable framebuffer.
    for (int i=0; i<SIDE*SIDE; ++i) badge_pixels[i]=sky[i];
    for (int i=0; i<100; ++i) {
        int x=(i*157+46)%360, y=(i*i*7+i*51+33)%218;
        if ((x-73)*(x-73)+(y-109)*(y-109)<22*22 || (x>117 && x<243 && y<98)) continue;
        int lum=wave(i*53+t/12,35)+55;
        Ink ink=mix(0x353578,0xc9efff,lum,100);
        if (i%9==0) spark(x,y,1+lum/34,ink);
        else box(x,y,1,1,ink);
    }
    int u=t%4700;
    if (u<950) {
        int x=342-u/8,y=84+u/12;
        for (int i=0;i<18;++i)
            box(x+3*i,y-2*i,3,2,mix(LIGHT,0x20215d,i,17));
        spark(x,y,3,LIGHT);
    }
}

// Vertical columns of an isometric prism. Widths and heights are projected
// pixel lengths. Top, side shading and the seam are independent of frame time.
static void prism(int cx,int cy,int a,int b,int h,Ink ink,bool lit,int slope)
{
    int back=cx-(a-b)/2, front=back+a-b;
    int left=back-b, right=back+a, rear=cy-(a+b)/4;
    if (rear>SIDE+45 || left>=SIDE || right<0) return;
    Ink rim=mix(ink,LIGHT,lit?87:45,100);
    Ink base=mix(NIGHT,ink,lit?48:29,100);
    Ink face[2][20];
    for (int side=0;side<2;side++) {
        for (int j=0;j<h;j++) {
            int f=(side?52:77)-j*22/h+(lit?10:0);
            Ink c=mix(NIGHT,ink,f,100);
            if (j==0) c=rim;
            else if (j==1) c=mix(ink,LIGHT,1,5);
            else if (j>=h-2) c=j==h-1 ? base : ink;
            face[side][j]=c;
        }
    }
    for (int x=max2(left,0);x<=min2(SIDE-1,right);x++) {
        int i=x-back;
        int shear=slope*(x-cx)/max2(1,a+b);
        int y=rear+(mag(i)+1)/2+shear;
        int bottom=rear+(a+b-mag(x-front)+1)/2+shear;
        int edge=min2(x-left,right-x);
        // A soft strip of reflected light across the top plane.
        int shine=max2(0,24-mag((x-cx)*100/(a+b)+9));
        Ink cap=mix(ink,LIGHT,shine+(lit?26:7),100);
        if (y<bottom) box(x,y,1,bottom-y,cap);
        if (y<bottom) box(x,y,1,1,rim);
        int side=x>front;
        for(int j=max2(0,-bottom); j<min2(h,SIDE-bottom); ++j) {
            Ink c=face[side][j];
            if ((!edge || x==front) && j<h-1) c=j<2 ? LIGHT : ink;
            badge_pixels[(bottom+j)*SIDE+x]=(uint16_t)(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));
        }
    }
}

typedef struct { int x2,y2,y,scale,height; } View;
static int mid(Slab b,int axis) { return 2*b.pos[axis]+b.size[axis]; }
static int scaled(int v,int scale) { return (v*scale + (v>=0 ? 128:-128))/256; }

static void draw_slab(const View *v,Slab b,int layer,int dy,int dx,int slope,Ink ink,bool lit)
{
    int x=mid(b,0)-v->x2,y=mid(b,1)-v->y2;
    int sx=180+scaled(x-y,v->scale)/2+dx;
    int sy=v->y+scaled(x+y,v->scale)/4+dy+layer*v->height;
    prism(sx,sy,max2(1,scaled(b.size[0],v->scale)),max2(1,scaled(b.size[1],v->scale)),
          v->height,ink,lit,slope);
}

static int ease(int t,int duration)
{
    int k=clamp(t,0,duration)*256/duration;
    return 256-(256-k)*(256-k)/256;
}

static View camera(const Stack *s)
{
    Slab b=top(s);
    int k=256-ease(s->age,SLIDE_MS);
    Slab old=s->score && s->hit!=MISS ? s->layers[(s->score-1)%HISTORY] : b;
    int z=clamp(256+(EDGE*2-b.size[0]-b.size[1]),256,396);
    int z0=clamp(256+(EDGE*2-old.size[0]-old.size[1]),256,396);
    View v={mid(b,0)+(mid(old,0)-mid(b,0))*k/256,
            mid(b,1)+(mid(old,1)-mid(b,1))*k/256,
            177, z+(z0-z)*k/256, 14};
    // Keep the complete shuttle visible even after a large cut on one axis.
    int range=b.size[s->axis]+10+(b.size[0]+b.size[1])/2;
    v.scale=min2(v.scale,164*256/range);
    if (s->phase == TITLE) { v.y=185; return v; }
    if (s->phase == FINISH) {
        int q=ease((int)s->phase_ms-140,590);
        int h=clamp(175/(s->score+3),4,14);
        v.height-=q*(14-h)/256;
        v.scale-=q*(v.scale-18*h)/256;
        v.y-=q*min2(55,s->score*4)/256;
    } else v.y-=v.height*k/256;
    return v;
}

static void debris(const Stack *s,const View *v)
{
    int t=s->age;
    // A successful cut has already advanced the axis.
    int a=s->hit==CUT ? 1-s->axis : s->axis;
    int sign=(s->piece.pos[a]<top(s).pos[a] ? -1:1)*(a?-1:1);
    int dy=t*t/950-t/11;
    draw_slab(v,s->piece,s->hit==MISS?-1:0,dy,sign*t/8,sign*min2(75,t/5),
              color_at(s->score+(s->hit==MISS)),false);
}

static void burst(const Stack *s,const View *v)
{
    int t=s->age;
    if(t>=540 || (s->hit!=PERFECT && s->hit!=REPAIR)) return;
    int k=ease(t,540);
    int rx=scaled((top(s).size[0]+top(s).size[1])/2,v->scale)+k/5;
    for(int i=0;i<18;++i) {
        int w=i*20+13;
        int x=180+wave(w,rx+(i%4)*4);
        int y=v->y+wave(w+90,rx/2)-t*(1+i%3)/18+t*t/7000;
        spark(x,y,1+(540-t)/165,i%2 ? GOLD:LIGHT);
    }
}

static void numbers(int n,int x,int y,bool large,Ink ink)
{
    int d=n>=1000?4:n>=100?3:n>=10?2:1;
    int step=large?28:12;
    x+=(d-1)*step/2;
    while (d--) {
        const Label *digit=(large?digits:little)+n%10;
        label(digit,x,y+2,NIGHT);
        label(digit,x,y,ink);
        x-=step; n/=10;
    }
}

static void prompt(const Label *text,int y)
{
    int half=text->w/2+5;
    for (int i=0;i<2;i++) {
        Ink color=i ? 0x131839 : MINT;
        int r=20-i*2;
        box(180-half,y-r,2*half,2*r+1,color);
        disc(180-half,y,r,color);disc(180+half,y,r,color);
    }
    label(text,180,y,LIGHT);
}

static void hud(const Stack *s)
{
    int clock=(int)(s->phase_ms%72000);
    if (s->phase==TITLE) {
        label(&halo,180,54,0x413b98);
        label(&halo,180,51,LIGHT);
        label(&stackWord,180,81,MINT);
        for (int i=-1;i<=1;i+=2) {
            box(180+i*58-6,81,13,2,MINT);
            spark(180+i*76,81,3,GOLD);
        }
        prompt(&startWord,301+wave(clock/5,2));
        return;
    }
    bool over=s->phase==FINISH && s->phase_ms>540;
    numbers(s->score,180,49,true,LIGHT);
    label(over?(s->record?&newBest:&result):&floorWord,180,84,over?GOLD:MINT);
    label(&bestWord,266,58,GOLD);
    numbers(s->best,266,76,false,LIGHT);
    for (int i=0;i<3;i++) {
        int x=81+i*14,y=68;
        bool on=i<s->streak || (s->hit==REPAIR && s->age<600);
        for(int j=-5;j<=5;++j) {
            int d=5-mag(j);
            box(x-d,y+j,2*d+1,1,on ? GOLD:0x536397);
            if (!on && d>1) box(x-d+1,y+j,2*d-1,1,NIGHT);
        }
    }
    if (over && s->phase_ms>=FALL_MS+180) prompt(&replay,305);
    else if (s->phase==PLAY && !s->score) prompt(&tip,303);
    else if (s->phase==PLAY && s->age<620 && (s->hit==PERFECT || s->hit==REPAIR)) {
        const Label *msg=s->hit==REPAIR ? &renew:&perfect;
        int y=117-s->age/65;
        label(msg,180,y+2,NIGHT);label(msg,180,y,GOLD);
    }
}

void stack_draw(const Stack *s)
{
    atmosphere((int)(s->phase_ms%72000));
    View v=camera(s);
    bool falling=(s->hit==CUT || s->hit==MISS) && s->age<FALL_MS;
    int axis=s->hit==CUT ? 1-s->axis:s->axis;
    bool behind=falling && s->piece.pos[axis]<top(s).pos[axis];
    if (behind) debris(s,&v);
    int depth=min2(HISTORY-1,s->score+10);
    for (int j=depth;j>=0;--j) {
        int level=s->score-j;
        Slab b=s->layers[max2(0,level)%HISTORY];
        Ink ink=color_at(level);
        if (j==0 && s->age<180 && (s->hit==PERFECT || s->hit==REPAIR))
            ink=mix(LIGHT,ink,s->age,180);
        if (s->phase==TITLE) {
            int trim=max2(0,7-j)*3;
            b.pos[0]+=trim;b.size[0]-=trim;
            b.pos[1]+=trim/2;b.size[1]-=trim/2;
        }
        draw_slab(&v,b,j,0,0,0,ink,false);
    }
    if (falling && !behind) debris(s,&v);
    burst(s,&v);
    if (s->phase==TITLE) {
        Slab b={{21,10},{55,66}};
        b.pos[0]+=wave((int)(s->phase_ms%3600)/10,43);
        draw_slab(&v,b,-1,-9,0,0,color_at(1),true);
    } else if (s->phase==PLAY && s->age>=SLIDE_MS) {
        Slab b=moving(s);
        Ink ink=color_at(s->score+1);
        if (mag(s->offset)<b.size[s->axis] && mag(s->offset)<=min2(5,(b.size[s->axis]+2)/3))
            ink=mix(ink,LIGHT,1,3);
        draw_slab(&v,b,-1,0,0,0,ink,true);
    }
    hud(s);
}
