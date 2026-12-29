#pragma once
#include <stdbool.h>
#include <stdint.h>

void perf_init(void);
void perf_frame(uint32_t now, int count, bool active);
