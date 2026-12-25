#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/audio_i2s.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "audio_engine.h"
#include "trigger.h"

#define SAMPLES_PER_BUFFER  256
#define BUFFER_COUNT        3
#define VOICES_COUNT        4
#define MASTER_GAIN         512
#define FADE_FRAMES         128
#define FADE_SHIFT          7

typedef struct {
    uint32_t start;
    uint32_t length; 
} chop_t; 

typedef struct {
    bool active;
    uint32_t position; 
    uint32_t end;
    uint32_t age;
    bool choking; 
    uint32_t choke_left;  
} voice_t;

static chop_t chops[MAX_CHOPS]; 
static voice_t voices[VOICES_COUNT]; 

static const int16_t *sample_data = NULL; 
static uint32_t sample_len = 0; 
static queue_t trigger_queue; 

void audio_engine_set_sample(const int16_t *data, uint32_t length_frames) {
    sample_data = data; 
    sample_len = length_frames; 
}

void audio_engine_set_chop(uint8_t index, uint32_t start, uint32_t length) {
    if(index >= MAX_CHOPS) return; 

    chops[index].start = start; 
    chops[index].length = length;
}

void trigger_pad(uint8_t pad) {
    queue_try_add(&trigger_queue, &pad); 
}

static void trigger_chop(uint8_t pad) {
    if((pad >= MAX_CHOPS) || chops[pad].length == 0 ) return; 

    uint32_t start = chops[pad].start; 
    uint32_t end = chops[pad].start + chops[pad].length;

    if(start >= sample_len) return; 
    if(end > sample_len) end = sample_len; 

    for(int i = 0; i < VOICES_COUNT; i++) {
        if(voices[i].active) {
            voices[i].choking = true; 
            voices[i].choke_left = FADE_FRAMES; 
        }
    }

    voice_t *v = NULL; 
    for(int i = 0; i < VOICES_COUNT; i++) {
        if(!voices[i].active) {
            v = &voices[i]; 
            break; 
        }
    }

    static uint8_t steal_index = 0;         
    if (v == NULL) {
        v = &voices[steal_index];
        steal_index = (steal_index + 1) % VOICES_COUNT;
    }

    v->position = chops[pad].start; 
    v->end = chops[pad].start +  chops[pad].length; 
    v->active = true; 
    v->age = 0;
    v->choking = false;
}

static struct audio_buffer_pool *audio_init(void) {

    static audio_format_t audio_format = {
        .format = AUDIO_BUFFER_FORMAT_PCM_S16,
        .sample_freq = SAMPLE_RATE,
        .channel_count = 2,
    };

    static struct audio_buffer_format producer_format = {
        .format = &audio_format,
        .sample_stride = 4,
    };

    struct audio_buffer_pool *pool =
        audio_new_producer_pool(
            &producer_format,
            BUFFER_COUNT,
            SAMPLES_PER_BUFFER
        );

    struct audio_i2s_config config = {
        .data_pin = PICO_AUDIO_I2S_DATA_PIN,
        .clock_pin_base = PICO_AUDIO_I2S_CLOCK_PIN_BASE,
        .dma_channel = 0,
        .pio_sm = 0,
    };

    if (!audio_i2s_setup(&audio_format, &config))
        panic("I2S setup failed");

    if (!audio_i2s_connect(pool))
        panic("I2S connection failed");

    audio_i2s_set_enabled(true);

    return pool;
}

static void core1_main(void) {
    struct audio_buffer_pool *pool = audio_init();

        while (true) {
        uint8_t pad; 
        while(queue_try_remove(&trigger_queue, &pad)) {
            trigger_chop(pad);  
        }

        struct audio_buffer *buffer = take_audio_buffer(pool, true);
        int16_t *output = (int16_t *)buffer->buffer->bytes;

        for (uint i = 0; i < buffer->max_sample_count; i++) {
            int32_t acc = 0;

            for(int v = 0; v < VOICES_COUNT; v++) {
                if(voices[v].active) {
                    
                uint32_t gain = FADE_FRAMES;
                if(voices[v].age < gain) gain = voices[v].age;

                uint32_t remaining = voices[v].end - voices[v].position;
                if(remaining < gain) gain = remaining;

                if(voices[v].choking && voices[v].choke_left < gain) gain = voices[v].choke_left;

                acc += (sample_data[voices[v].position] * (int32_t)gain) >> FADE_SHIFT;
                voices[v].position++; 
                voices[v].age++;

                if(voices[v].choking) { 
                    voices[v].choke_left--;
                    if(voices[v].choke_left == 0) voices[v].active = false; 
                }

                if(voices[v].position >= voices[v].end) voices[v].active = false;
                
            }
        }
            acc = (acc * MASTER_GAIN) >> 8; 
            
            if(acc > 32767) acc = 32767; 
            if(acc < -32767) acc = -32767; 

            output[2 * i] = (int16_t) acc;
            output[2 * i + 1] = (int16_t) acc;
        }

        buffer->sample_count = buffer->max_sample_count;

        give_audio_buffer(pool, buffer);
    }
}

void audio_engine_start(void) {
    queue_init(&trigger_queue, sizeof(uint8_t), 16);
    multicore_launch_core1(core1_main); 
}