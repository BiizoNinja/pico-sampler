#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "pico/audio_i2s.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "sample_1.h"
#include "sample_2.h"
#include "sequencer.h"
#include "trigger.h"

#define SAMPLE_RATE         44100
#define SAMPLES_PER_BUFFER  256
#define BUFFER_COUNT        3
#define VOICES_COUNT        4
#define MASTER_GAIN         512
#define FADE_FRAMES         128
#define FADE_SHIFT          7

#define PAD_COUNT 3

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

static chop_t chops[PAD_COUNT]; 
static voice_t voices[VOICES_COUNT]; 

static const uint pad_pins[PAD_COUNT] = {17, 19, 21}; 
static queue_t trigger_queue; 

void trigger_pad(uint8_t pad) {
    queue_try_add(&trigger_queue, &pad); 
}

static void chops_init(void) {
    chops[0].start = 0; 
    chops[0].length = 79998;
    
    chops[1].start = 79999; 
    chops[1].length = 34001;

    chops[2].start = 132168; 
    chops[2].length = 88332;
}

static void trigger_chop(uint8_t pad) {
    if(pad >= PAD_COUNT) return; 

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

// Audio Initialise function - it initialises audio_format, producer format, buffer pool and audio_i2s config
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
// sample playback is done in core 1, audio_init() is called with and declared to buffer pool, 
static void core1_main(void) {
    struct audio_buffer_pool *pool = audio_init();
    chops_init(); 
    
    //printf("Starting sample playback\n");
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

                acc += (sample_2[voices[v].position] * (int32_t)gain) >> FADE_SHIFT;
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

void init_button_gpio(int pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN); 
    gpio_pull_up(pin); 
}

// main (using core 0) controls the button presses and feeds the buffer when button pressed. 
int main(void) {
    stdio_init_all();
    sleep_ms(2000);

    queue_init(&trigger_queue, sizeof(uint8_t), 16); 

    for(int i = 0; i < PAD_COUNT; i++) {
        init_button_gpio(pad_pins[i]);
    }

    bool last[PAD_COUNT] = {1, 1, 1}; 

    printf("Pico Sampler booted\n");
    printf("Sample length: %u frames\n", sample_2_length);
    printf("Duration: %.2f seconds\n",
           (float)sample_2_length / SAMPLE_RATE);
    
    sequencer_init(); 
    multicore_launch_core1(core1_main); 

    while(true) {
        for(int i = 0; i < PAD_COUNT; i++) {
            bool now = gpio_get(pad_pins[i]); 

            if(last[i] && !now) {
                uint8_t pad = i; 
                printf("Pad %d pressed\n", (i+1)); 
                sequencer_on_pad(pad); 
            }
            last[i] = now; 
        }
        sequencer_update(); 
       // printf("ctrl=%d play=%d\n", gpio_get(14), gpio_get(13));
        sleep_ms(5); 
    }
}
