#include "badge.h"
#include "effects.h"

// Short chirps with a 4 ms attack and a quadratic decay. Phase is in
// cycles scaled by the sample rate, so sweeps need no floating point.
static void chirp(int16_t *out, int count, int start, int end, int volume)
{
    int phase = 0;
    for (int i = 0; i < count; ++i) {
        phase = (phase + start + (end - start) * i / count) % RATE;
        int env = min2(i * 4, min2(256, (count - i) * 360 / count));
        int amp = volume * env * env / 65536;
        out[i] += wave(phase * 360 / RATE, amp);
    }
}

int synth(Effect e, int16_t *pcm)
{
    int n;
    if (e == QUIET) return 0;
    if (e <= WIND6) n = WIND_LEN;
    else if (e == JUMP) n = JUMP_LEN;
    else if (e == LEAF) n = LEAF_LEN;
    else if (e <= HIT5) n = HIT_LEN;
    else n = WATER_LEN;
    for (int i = 0; i < n; ++i) pcm[i] = 0;

    if (e <= WIND6) {
        int hz = 440 + (e - WIND1) * 98;
        chirp(pcm, n, hz, hz + 160, 14000);
    } else if (e == JUMP) {
        chirp(pcm, n, 340, 1740, 14600);
        chirp(pcm, n, 680, 3480, 3900);
    } else if (e == LEAF) {
        chirp(pcm, n, 570, 145, 15200);
        chirp(pcm, n / 2, 1050, 340, 4800);
    } else if (e <= HIT5) {
        int hz = 880 + (e - HIT1) * 138;
        chirp(pcm, n, hz, hz + 24, 13600);
        chirp(pcm + 960, n - 960, hz * 2, hz * 2 + 72, 8400);
    } else {
        // Filtered spray followed by three rising air bubbles.
        uint32_t seed = 7123;
        int noise = 0;
        for (int i = 0; i < n; ++i) {
            seed = seed * 1664525u + 1013904223u;
            noise += ((int)(seed >> 16) - 32768 - noise) / 4;
            pcm[i] = noise * min2(i * 48, n - i) / (2 * n);
        }
        chirp(pcm, 2880, 510, 90, 11600);
        chirp(pcm + 1600, 1280, 415, 1080, 9600);
        chirp(pcm + 3400, 1120, 630, 1290, 7800);
        chirp(pcm + 4880, 1440, 860, 1640, 6300);
    }
    return n;
}
