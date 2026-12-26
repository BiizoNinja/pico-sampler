#pragma once
#include <stdint.h>
#include <stdbool.h>

#define PAD_STOP_LOOPS 0xFF

void trigger_pad(uint8_t pad, bool down);