#include "effects.h"
#include <stdio.h>
#include "cmsis_os2.h"
#include "liot_audio2.h"
#include "liot_at_cmd.h"
#include "liot_i2c.h"
#include "liot_log.h"
#include "pinmap.h"

static osThreadId_t worker;
enum { BLOCK_MS = 160, PRIME_BLOCKS = 15 };
static int16_t silence[RATE * BLOCK_MS / 1000] __attribute__((aligned(16)));
static int16_t clips[BANK_LEN] __attribute__((aligned(16)));

// The AT handler reads the playback counters without touching the live I2C bus.
static int bus = -1, init = -1;
static unsigned volume, current_level;
static unsigned accepted, started, finished, errors, startup_ms;

static void count(unsigned *n) { __atomic_fetch_add(n, 1, __ATOMIC_RELAXED); }
static unsigned get(const unsigned *n) { return __atomic_load_n(n, __ATOMIC_RELAXED); }

static void event(Liot_AudEvent_e e, void *ctx)
{
    (void)ctx;
    if (e == L_AUD_EVT_START) count(&started);
    if (e == L_AUD_EVT_FINISH) count(&finished);
    if (e == L_AUD_EVT_ERROR) count(&errors);
}

static liot_at_result_enum_type status(const liot_atCommand_Input *in)
{
    if (in->op != LIOT_AT_CMD_READ)
        return liot_atcmd_reply(in->atHandle, LIOT_AT_ERROR, NULL);
    char buf[128];
    snprintf(buf, sizeof buf, "+PONDAUD: bus=%d,init=%d,vol=%u,level=%u,boot_ms=%u,queued=%u,start=%u,end=%u,err=%u",
             bus, init, get(&volume), get(&current_level), get(&startup_ms),
             get(&accepted), get(&started), get(&finished), get(&errors));
    return liot_atcmd_reply(in->atHandle, LIOT_AT_OK, (const CHAR *)buf);
}

bool speaker_ready(void)
{
    return !worker || get(&startup_ms) != 0;
}

// Keep I2S running through codec power-up. Append the chime to the same
// queue so there is no stop/start between warming the DAC and the first sound.
static void prime(void)
{
    for (int i = 0; i < PRIME_BLOCKS; ++i) {
        if (Liot_AudioPlay((uint8_t *)silence, sizeof silence) != L_AUD_ERR_SUCCESS) {
            count(&errors);
            break;
        }
    }
}

static void play(void *arg)
{
    (void)arg;
    uint32_t boot = osKernelGetTickCount();
    int start[WATER + 2] = {0};
    for (int e = WIND1; e <= WATER; ++e)
        start[e + 1] = start[e] + synth((Effect)e, clips + start[e]);

    prime();
    if (get(&current_level) != MUTED) {
        if (Liot_AudioPlay((uint8_t *)(clips + start[HIT1]), HIT_LEN * 2) == L_AUD_ERR_SUCCESS)
            count(&accepted);
        else count(&errors);
    }
    if (Liot_AudioWaitPlayFinish(4) != L_AUD_ERR_SUCCESS) count(&errors);
    uint32_t ticks = osKernelGetTickCount() - boot;
    unsigned ms = ticks * 1000u / osKernelGetTickFreq();
    __atomic_store_n(&startup_ms, ms ? ms : 1, __ATOMIC_RELAXED);
    for (;;) {
        uint32_t flags = osThreadFlagsWait((1u << WATER) - 1, osFlagsWaitAny, osWaitForever);
        if (flags & osFlagsError) {
            count(&errors);
            osDelay(100);
            continue;
        }
        if (get(&current_level) == MUTED) continue;
        // Keep the highest priority effect if a slow device coalesced events.
        for (int e = WATER; e >= WIND1; --e) {
            if (!(flags & (1u << (e - 1)))) continue;
            int bytes = (start[e + 1] - start[e]) * 2;
            if (Liot_AudioPlay((uint8_t *)(clips + start[e]), bytes) == L_AUD_ERR_SUCCESS)
                count(&accepted);
            else count(&errors);
            break;
        }
    }
}

void speaker_volume(Volume level)
{
    static const int values[] = {0, 40, 58, 75};
    __atomic_store_n(&current_level, level, __ATOMIC_RELAXED);
    if (init != L_AUD_ERR_SUCCESS) return;
    int actual = 0;
    if (Liot_AudioSetCodecVolume(values[level]) != L_AUD_ERR_SUCCESS ||
        Liot_AudioGetCodecVolume(&actual) != L_AUD_ERR_SUCCESS) {
        count(&errors);
        return;
    }
    __atomic_store_n(&volume, (unsigned)actual, __ATOMIC_RELAXED);
}

void speaker_init(Volume level)
{
    static Liot_AudHwConfig_t config = {
        .i2cNum = 0, .i2sNum = 0, .paGpioNum = -1,
        .codecType = L_AUD_ES8375, .channel = L_AUD_MONO_RIGHT,
        .role = L_AUD_ROLE_SLAVE, .mode = L_AUD_MODE_I2S,
        .frameSize = L_AUD_FRAMESIZE_16_16, .samples = L_AUD_16K_SAMPLES,
        .callback = event
    };
    static const osThreadAttr_t attr = {
        .name = "pond_audio", .priority = osPriorityNormal, .stack_size = 4096
    };
    // The codec shares I2C0 with the SC7A20H. This game never opens the tilt driver.
    if (Liot_SetPinFunc(SC7A20H_I2C_SDA_PIN, SC7A20H_I2C1_SDA_FUNC) == L_GPIO_ERR_SUCCESS &&
        Liot_SetPinFunc(SC7A20H_I2C_SCL_PIN, SC7A20H_I2C1_SCL_FUNC) == L_GPIO_ERR_SUCCESS)
        bus = liot_I2cInit(0, LIOT_STANDARD_MODE);
    if (bus == LIOT_I2C_SUCCESS) init = Liot_AudioInit(&config);
    if (init == L_AUD_ERR_SUCCESS) {
        if (Liot_AudioSetVolume(85) != L_AUD_ERR_SUCCESS) count(&errors);
        speaker_volume(level);
        worker = osThreadNew(play, NULL, &attr);
        if (!worker) Liot_AudioDeInit();
    }
    if (!worker) {
        count(&errors);
        liot_trace("[PondHop] audio unavailable bus=%d init=%d", bus, init);
    }
    extern liot_at_result_enum_type read_taps(const liot_atCommand_Input *);
    static liot_atCommand commands[] = {
        LIOT_ATCMD("+PONDAUD", status)
        LIOT_ATCMD("+PONDTP", read_taps)
    };
    liot_atcmd_register(commands, sizeof commands / sizeof *commands);
    liot_open_atcmd_init();
}

void speaker_play(Effect e)
{
    if (worker && e != QUIET && (osThreadFlagsSet(worker, 1u << (e - 1)) & osFlagsError))
        count(&errors);
}
