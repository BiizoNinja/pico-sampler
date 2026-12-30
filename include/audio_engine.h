#pragma once
#include <stdint.h>
#include <stdbool.h>

#define MAX_CHOPS       16
#define SAMPLE_RATE     44100

typedef struct {
    uint8_t pad; 
    bool down; 
    bool from_seq;
} pad_event_t; 

typedef enum {
    MODE_ONESHOT, 
    MODE_GATE, 
    MODE_LOOP,
    MODE_REVERSE,
    MODE_COUNT
} pad_mode_t; 

void audio_engine_set_master(int g);
pad_mode_t audio_engine_get_pad_mode(uint8_t pad); 
bool audio_engine_is_looping(uint8_t pad);
void audio_engine_set_pad_mode(uint8_t pad, pad_mode_t mode);
void audio_engine_set_sample(const int16_t *data, uint32_t length_frames);
void audio_engine_set_chop(uint8_t index, uint32_t start, uint32_t length);
void audio_engine_start(void);   