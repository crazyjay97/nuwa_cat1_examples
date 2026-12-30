#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    QUIET, WIND1, WIND2, WIND3, WIND4, WIND5, WIND6, JUMP, LEAF,
    HIT1, HIT2, HIT3, HIT4, HIT5, WATER
} Effect;

enum {
    RATE = 16000, WIND_LEN = 960, JUMP_LEN = 2880, LEAF_LEN = 1920,
    HIT_LEN = 3840, WATER_LEN = 6400, MAX_SAMPLES = WATER_LEN,
    BANK_LEN = (WIND6 - WIND1 + 1) * WIND_LEN + JUMP_LEN + LEAF_LEN
             + (HIT5 - HIT1 + 1) * HIT_LEN + WATER_LEN
};
int synth(Effect effect, int16_t *pcm);
typedef enum { MUTED, LOW_SOUND, MEDIUM_SOUND, HIGH_SOUND } Volume;
void speaker_init(Volume level);
void speaker_volume(Volume level);
bool speaker_ready(void);
void speaker_play(Effect effect);
