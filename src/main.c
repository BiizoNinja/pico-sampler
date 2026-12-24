#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "pico/audio_i2s.h"
#include "pico/multicore.h"
#include "sample_1.h"

#define SAMPLE_RATE         44100
#define SAMPLES_PER_BUFFER  256
#define BUFFER_COUNT        3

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
    unsigned int sample_index = 0;
    
    printf("Starting sample playback\n");
        while (true) {

        struct audio_buffer *buffer = take_audio_buffer(pool, true);
        int16_t *output = (int16_t *)buffer->buffer->bytes;

        for (uint i = 0; i < buffer->max_sample_count; i++) {
            int16_t sample = 0;

            if (sample_index < sample_1_length) {
                sample = sample_1[sample_index++];
            }

            output[2 * i] = sample;
            output[2 * i + 1] = sample;
        }

        buffer->sample_count = buffer->max_sample_count;

        give_audio_buffer(pool, buffer);
    }

}

// main is just being used to call core1_main function currently
int main(void) {
    stdio_init_all();
    sleep_ms(2000);

    printf("Pico Sampler booted\n");
    printf("Sample length: %u frames\n", sample_1_length);
    printf("Duration: %.2f seconds\n",
           (float)sample_1_length / SAMPLE_RATE);

    multicore_launch_core1(core1_main); 

    while(true) {
        sleep_ms(100); 
    }
}
