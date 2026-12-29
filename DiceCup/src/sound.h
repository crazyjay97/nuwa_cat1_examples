#pragma once
#include <stdbool.h>

bool sound_init(void);
// The frame loop sets a flag so duplicate requests coalesce when playback falls behind.
void sound_roll(void);
