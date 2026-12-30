// Exercise the firmware entry point with a simulated clock, touch and storage.
#include <assert.h>
#include <string.h>
#include "../src/app.c"
static uint32_t saved[2], tick = UINT32_MAX - 300;
static int writes;
static BadgeFrame draw;

LFILE liot_fopen(const char *name,const char *mode)
{
    assert(!strcmp(name,"halostack.best"));
    return (*mode=='r' && !writes) ? -1 : 1;
}
int liot_fclose(LFILE fd) { assert(fd==1); return 0; }
int liot_fread(void *p,size_t n,size_t m,LFILE fd)
{
    assert(fd==1 && n*m==sizeof saved);
    memcpy(p,saved,sizeof saved);
    return (int)m;
}
int liot_fwrite(void *p,size_t n,size_t m,LFILE fd)
{
    assert(fd==1 && n*m==sizeof saved);
    ++writes;memcpy(saved,p,sizeof saved);
    return (int)m;
}
void badge_read_touch(BadgeInput *in) { (void)in; }
void badge_display_run(BadgeFrame f) { draw=f; }

static bool touch(bool start,bool held,bool up)
{
    tick+=25;
    BadgeInput in={.ms=tick,.touched=start,.down=held,.released=up};
    draw(&in);
    return in.skip_refresh;
}

int main(void)
{
    user_main();
    assert(!game.best && draw);
    touch(true,true,false);
    for(int i=0;i<39;i++) touch(false,true,false);
    assert(game.phase==PLAY && !game.score);
    touch(false,false,true);
    assert(!game.score);
    touch(true,false,true);
    assert(game.score==1 && game.phase==PLAY && !writes);
    for (int i=0;i<9;i++) touch(false,false,false);
    touch(true,true,false);
    assert(game.phase==FINISH && writes==1 && saved[0]==1);
    for (int i=0;i<60;i++) touch(false,true,false);
    assert(touch(false,false,true) && game.phase==FINISH && writes==1);
    assert(!touch(true,false,true) && game.phase==PLAY && game.best==1);
    user_main();
    assert(game.best==1 && game.phase==TITLE);
    saved[0]=42;
    user_main();
    assert(game.best==0);
}
