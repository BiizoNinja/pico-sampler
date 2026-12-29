#pragma once
#include <stdint.h>
#include <stdbool.h>

#define PAD_STOP_LOOPS          0xFF
#define PAD_CLICK               0xFE
#define PAD_STOP_SEQ_LOOPS      0xFD
#define PAD_STOP_ALL            0xFC

void trigger_pad(uint8_t pad, bool down);
void trigger_seq_pad(uint8_t pad, bool down);