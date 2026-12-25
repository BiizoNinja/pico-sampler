#pragma once
#include <stdint.h>

#define MAX_CHOPS       16
#define SAMPLE_RATE     44100

void audio_engine_set_sample(const int16_t *data, uint32_t length_frames);
void audio_engine_set_chop(uint8_t index, uint32_t start, uint32_t length);
void audio_engine_start(void);   