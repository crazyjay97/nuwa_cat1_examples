#include "sound.h"
#include <stdint.h>
#include "cmsis_os2.h"
#include "liot_audio2.h"
#include "liot_log.h"

// Embed 16 kHz mono PCM16 in APP0, skipping the 44-byte WAV header.
extern const uint8_t roll_begin[], roll_end[];
__asm__(
    ".pushsection .rodata.dice_sound,\"a\"\n"
    ".balign 16\n"
    ".global roll_begin, roll_end\n"
    "roll_begin:\n"
    ".incbin \"assets/roll.wav\", 44\n"
    "roll_end:\n"
    ".popsection\n"
);

enum { PLAY_ROLL = 1u };
static osThreadId_t player;

// SDK queue writes can block, so run even the 100 ms of priming silence in the worker.
static void play_task(void *arg)
{
    (void)arg;
    static uint8_t silence[3200] __attribute__((aligned(16)));
    const int length = (int)((uintptr_t)roll_end - (uintptr_t)roll_begin);
    Liot_AudErr_e rc = Liot_AudioPlay(silence, sizeof silence);
    if (rc != L_AUD_ERR_SUCCESS) liot_trace("[DiceCup] warmup failed: %d", (int)rc);
    for (;;) {
        uint32_t flags = osThreadFlagsWait(PLAY_ROLL, osFlagsWaitAny, osWaitForever);
        // Check the CMSIS error bit first. Error codes can also set bit zero.
        if ((flags & osFlagsError) || !(flags & PLAY_ROLL)) {
            liot_trace("[DiceCup] audio wait failed: %lu", (unsigned long)flags);
            osDelay(100);
            continue;
        }
        rc = Liot_AudioPlay((uint8_t *)roll_begin, length);
        if (rc != L_AUD_ERR_SUCCESS) liot_trace("[DiceCup] playback failed: %d", (int)rc);
    }
}

bool sound_init(void)
{
    if (player) return true;
    static Liot_AudHwConfig_t config = {
        .i2cNum = 0, .i2sNum = 0, .paGpioNum = -1,
        .codecType = L_AUD_ES8375, .channel = L_AUD_MONO_RIGHT,
        .role = L_AUD_ROLE_SLAVE, .mode = L_AUD_MODE_I2S,
        .frameSize = L_AUD_FRAMESIZE_16_16, .samples = L_AUD_16K_SAMPLES
    };
    Liot_AudErr_e rc = Liot_AudioInit(&config);
    if (rc != L_AUD_ERR_SUCCESS) {
        liot_trace("[DiceCup] AudioInit failed: %d", (int)rc);
        return false;
    }
    Liot_AudioSetVolume(65);
    Liot_AudioSetCodecVolume(65);
    static const osThreadAttr_t attr = {
        .name = "dice_audio", .priority = osPriorityLow, .stack_size = 4096
    };
    player = osThreadNew(play_task, NULL, &attr);
    if (!player) {
        liot_trace("[DiceCup] audio task creation failed");
        Liot_AudioDeInit();
        return false;
    }
    return true;
}

void sound_roll(void)
{
    if (!player) return;
    uint32_t flags = osThreadFlagsSet(player, PLAY_ROLL);
    if (flags & osFlagsError)
        liot_trace("[DiceCup] audio signal failed: %lu", (unsigned long)flags);
}
