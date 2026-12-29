#include "perf.h"
#include <stdio.h>
#include "liot_at_cmd.h"

// Pack the latest frame count, elapsed time, worst frame and dice count into one atomic word.
static uint32_t snapshot;

static liot_at_result_enum_type read_perf(const liot_atCommand_Input *input)
{
    if (input->op != LIOT_AT_CMD_READ)
        return liot_atcmd_reply(input->atHandle,LIOT_AT_ERROR,NULL);
    unsigned v=__atomic_load_n(&snapshot,__ATOMIC_RELAXED);
    char buf[64];
    snprintf(buf,sizeof buf,"+DICEFPS: %u,%u,%u,%u",v>>28,(v>>20)&255,(v>>8)&4095,v&255);
    return liot_atcmd_reply(input->atHandle,LIOT_AT_OK,(const CHAR *)buf);
}

void perf_init(void)
{
    static liot_atCommand table[]={LIOT_ATCMD("+DICEFPS",read_perf)};
    liot_atcmd_register(table,1);
    liot_open_atcmd_init();
}

// Count drawing, transfer and scheduling time at the next frame. Split long rolls every two seconds.
void perf_frame(uint32_t now,int count,bool active)
{
    static uint32_t last,frames,elapsed,worst,dice;
    if (dice) {
        uint32_t dt=now-last;
        elapsed+=dt;
        if (dt>worst) worst=dt;
        ++frames;
        if (!active || elapsed>=2000 || frames==255) {
            uint32_t value=(dice<<28)|(frames<<20)|((elapsed>4095?4095:elapsed)<<8)
                          |(worst>255?255:worst);
            __atomic_store_n(&snapshot,value,__ATOMIC_RELAXED);
            frames=elapsed=worst=0;
        }
    }
    last=now;
    dice=active?(uint32_t)count:0;
}
