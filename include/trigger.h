#pragma once
#include <stdint.h>
#include <stdbool.h>

#define PAD_STOP_LOOPS 0xFF
#define PAD_CLICK      0xFE

void trigger_pad(uint8_t pad, bool down);