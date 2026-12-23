#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "pico/audio_i2s.h"

#define SAMPLE_RATE         44100
#define SAMPLES_PER_BUFFER  256
#define BUFFER_COUNT        3
#define TABLE_LEN           1024      // must match the shift below (2^10)
#define AMPLITUDE           16000      // start low; full scale is 32767

#define PROBE 15
#define N 50000

static void probe(void) {
    int high_down = 0, high_up = 0, edges = 0;

    gpio_pull_down(PROBE);
    sleep_us(50);
    bool last = gpio_get(PROBE);
    uint32_t t0 = time_us_32();
    for (int i = 0; i < N; i++) {
        bool v = gpio_get(PROBE);
        high_down += v;
        edges += (v != last);
        last = v;
    }
    uint32_t dt = time_us_32() - t0;

    gpio_pull_up(PROBE);
    sleep_us(50);
    for (int i = 0; i < N; i++) high_up += gpio_get(PROBE);

    if (edges > 50)          printf("SIGNAL %lu Hz\n", (unsigned long)((uint64_t)edges * 500000 / dt));
    else if (high_down == N) printf("HIGH\n");
    else if (high_up == 0)   printf("LOW (ground)\n");
    else                     printf("not connected\n");
}

static int16_t sine_table[TABLE_LEN];

static struct audio_buffer_pool *audio_init(void) {
    static audio_format_t audio_format = {
        .format = AUDIO_BUFFER_FORMAT_PCM_S16,
        .sample_freq = SAMPLE_RATE,
        .channel_count = 2,
    };
    static struct audio_buffer_format producer_format = {
        .format = &audio_format,
        .sample_stride = 4,           // 2 channels x 2 bytes
    };

    struct audio_buffer_pool *pool =
        audio_new_producer_pool(&producer_format, BUFFER_COUNT, SAMPLES_PER_BUFFER);

    struct audio_i2s_config config = {
        .data_pin = PICO_AUDIO_I2S_DATA_PIN,
        .clock_pin_base = PICO_AUDIO_I2S_CLOCK_PIN_BASE,
        .dma_channel = 0,
        .pio_sm = 0,
    };

    if (!audio_i2s_setup(&audio_format, &config)) panic("audio_i2s_setup failed\n");
    if (!audio_i2s_connect(pool)) panic("audio_i2s_connect failed\n");
    audio_i2s_set_enabled(true);
    return pool;
}

int main(void) {
    stdio_init_all();
    while (!stdio_usb_connected()) sleep_ms(100);   // wait for the monitor
    sleep_ms(500);
    printf("boot\n");

    // ... sine table fill ...
    
    for (int i = 0; i < TABLE_LEN; i++)
        sine_table[i] = (int16_t)(AMPLITUDE * sinf(2.0f * (float)M_PI * i / TABLE_LEN));

    printf("before audio_init\n");
    struct audio_buffer_pool *pool = audio_init();
    printf("after audio_init\n");

    const double freq = 440.0;
    uint32_t phase = 0;
    uint32_t phase_inc = (uint32_t)(freq / SAMPLE_RATE * 4294967296.0);  // 32-bit phase accumulator

    while (true) {
        gpio_init(PROBE);
        struct audio_buffer *buffer = take_audio_buffer(pool, true);
        int16_t *samples = (int16_t *)buffer->buffer->bytes;

        for (uint i = 0; i < buffer->max_sample_count; i++) {
            int16_t s = sine_table[phase >> 22];   // top 10 bits -> 0..1023
            samples[2 * i]     = s;                // left
            samples[2 * i + 1] = s;                // right
            phase += phase_inc;
        }

        buffer->sample_count = buffer->max_sample_count;
        give_audio_buffer(pool, buffer);

        static uint32_t n = 0;
        if (++n % 172 == 0) probe();
    }
}