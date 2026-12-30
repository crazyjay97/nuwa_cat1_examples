#include "touch.h"
#include <stdio.h>
#include "liot_at_cmd.h"

// Four recent touch origins in RAM, oldest first in the read-only AT reply.
static unsigned taps[4], count;

void touch_log(const BadgeInput *in)
{
    if (!in->touched) return;
    unsigned n = __atomic_load_n(&count, __ATOMIC_RELAXED);
    unsigned x = in->x - in->dx, y = in->y - in->dy;
    __atomic_store_n(&taps[n % 4], (x << 16) | y, __ATOMIC_RELAXED);
    __atomic_store_n(&count, n + 1, __ATOMIC_RELEASE);
}

liot_at_result_enum_type read_taps(const liot_atCommand_Input *in)
{
    if (in->op != LIOT_AT_CMD_READ)
        return liot_atcmd_reply(in->atHandle, LIOT_AT_ERROR, NULL);
    unsigned n = __atomic_load_n(&count, __ATOMIC_ACQUIRE);
    char buf[96];
    int used = snprintf(buf, sizeof buf, "+PONDTP: %u", n);
    for (unsigned i = n > 4 ? n - 4 : 0; i < n; ++i) {
        unsigned xy = __atomic_load_n(&taps[i % 4], __ATOMIC_RELAXED);
        used += snprintf(buf + used, sizeof buf - used, " %u,%u", xy >> 16, xy & 65535);
    }
    return liot_atcmd_reply(in->atHandle, LIOT_AT_OK, (const CHAR *)buf);
}
