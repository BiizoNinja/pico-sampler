#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/audio_i2s.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "audio_engine.h"
#include "trigger.h"

#define SAMPLES_PER_BUFFER  256
#define BUFFER_COUNT        3
#define VOICES_COUNT        8
#define FADE_FRAMES         128
#define FADE_SHIFT          7
#define CLICK_FRAMES        1500 
#define CLICK_AMP           6000 

typedef struct {
    uint32_t start;
    uint32_t length; 
} chop_t; 

typedef struct {
    bool active;
    uint32_t position; 
    uint32_t start;
    uint32_t end;
    uint32_t age;
    bool choking; 
    uint32_t choke_left;
    uint8_t pad;
    bool loop; 
    bool reverse;  
    bool from_seq;
} voice_t;

static volatile int32_t master_gain = 512; 

static uint32_t click_left = 0; 
static uint32_t click_phase = 0; 
static uint32_t click_half = 30; 
static uint32_t click_amp = CLICK_AMP; 

static chop_t chops[MAX_CHOPS]; 
static voice_t voices[VOICES_COUNT]; 
static pad_mode_t pad_mode[MAX_CHOPS];

static const int16_t *sample_data = NULL; 
static uint32_t sample_len = 0; 
static queue_t trigger_queue; 

void audio_engine_set_master(int g) {
    if(g > 512) g = 512;
    if(g < 0) g = 0; 
    
    master_gain = g; 
}

static void start_click(bool accent) {
    click_left = CLICK_FRAMES; 
    click_phase = 0; 

    if(accent) {
        click_half = 20; 
        click_amp = 3 * CLICK_AMP / 2; 
    } else {
        click_half = 30; 
        click_amp = CLICK_AMP;
    }
}

bool audio_engine_is_looping(uint8_t pad) {
    for(int i = 0; i < VOICES_COUNT; i++) {
        if(voices[i].active && voices[i].loop && !voices[i].choking && voices[i].pad == pad) return true;
    }
    return false;
}

void stop_loops(void) {
    for(int i = 0; i < VOICES_COUNT; i++) {
        if (voices[i].active && voices[i].loop && !voices[i].choking) {
            voices[i].choking = true;
            voices[i].choke_left = FADE_FRAMES;
        }
    } 
}

pad_mode_t audio_engine_get_pad_mode(uint8_t pad) {
    if(pad >= MAX_CHOPS) return MODE_ONESHOT; 
    return pad_mode[pad];
}

void audio_engine_set_pad_mode(uint8_t pad, pad_mode_t mode) {
    if(pad >= MAX_CHOPS) return; 
    pad_mode[pad] = mode; 
}

void audio_engine_set_sample(const int16_t *data, uint32_t length_frames) {
    sample_data = data; 
    sample_len = length_frames; 
}

void audio_engine_set_chop(uint8_t index, uint32_t start, uint32_t length) {
    if(index >= MAX_CHOPS) return; 

    chops[index].start = start; 
    chops[index].length = length;
}

void trigger_pad(uint8_t pad, bool down) {  
    pad_event_t ev = { .pad = pad, .down = down};
    queue_try_add(&trigger_queue, &ev); 
}

void trigger_seq_pad(uint8_t pad, bool down) {
    pad_event_t ev = { .pad = pad, .down = down, .from_seq = true };
    queue_try_add(&trigger_queue, &ev);
}

static void stop_seq_loops(void) {
    for(int i =0; i < VOICES_COUNT; i++) {
        if(voices[i].active && voices[i].loop && voices[i].from_seq && !voices[i].choking) {
            voices[i].choking = true;
            voices[i].choke_left = FADE_FRAMES; 
        }
    }
}

static void stop_all(void) {
    for(int i = 0; i < VOICES_COUNT; i++) {
        if (voices[i].active && !voices[i].choking) {
            voices[i].choking = true;
            voices[i].choke_left = FADE_FRAMES;
        }
    } 
}

void release_pad(uint8_t pad) {
    if(pad >= MAX_CHOPS) return; 
    if(pad_mode[pad] != MODE_GATE) return; 
    
    for(int i = 0; i < VOICES_COUNT; i++) {
        if(voices[i].active && voices[i].pad == pad && !voices[i].choking) {
            voices[i].choking = true; 
            voices[i].choke_left = FADE_FRAMES; 
        }
    }
}

static void trigger_chop(uint8_t pad, bool from_seq) {
    if((pad >= MAX_CHOPS) || chops[pad].length == 0 ) return; 

    uint32_t start = chops[pad].start; 
    uint32_t end = chops[pad].start + chops[pad].length;

    if(start >= sample_len) return; 
    if(end > sample_len) end = sample_len; 

    if(pad_mode[pad] == MODE_LOOP) {
        bool was_looping = false; 
        for(int i = 0; i < VOICES_COUNT; i++) {
            if(voices[i].active && !voices[i].choking && voices[i].loop && voices[i].pad == pad && (!from_seq || voices[i].from_seq)) {
                voices[i].choking = true; 
                voices[i].choke_left = FADE_FRAMES; 
                was_looping = true;
            }
        }
        if(was_looping) return; 
    }

    for(int i = 0; i < VOICES_COUNT; i++) {
        if(voices[i].active && !voices[i].choking && !voices[i].loop) {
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

    v->pad = pad; 
    v->start = start;
    v->end = end; 
    v->active = true;
    v->loop = (pad_mode[pad] == MODE_LOOP); 
    v->reverse = (pad_mode[pad] == MODE_REVERSE);
    v->position = v->reverse ? end - 1 : start;
    v->age = 0; 
    v->choking = false; 
    v->from_seq = from_seq;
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
        pad_event_t ev; 
        while(queue_try_remove(&trigger_queue, &ev)) {
            if(ev.pad == PAD_STOP_LOOPS) {
            stop_loops();
            continue;
        }
            if(ev.pad == PAD_CLICK) {start_click(ev.down); continue;}
            if(ev.pad == PAD_STOP_SEQ_LOOPS) {stop_seq_loops(); continue;}
            if(ev.pad == PAD_STOP_ALL) {stop_all(); continue;}
            if(ev.down) trigger_chop(ev.pad, ev.from_seq);  
            else release_pad(ev.pad); 
        }

        struct audio_buffer *buffer = take_audio_buffer(pool, true);
        int16_t *output = (int16_t *)buffer->buffer->bytes;

        for (uint i = 0; i < buffer->max_sample_count; i++) {
            int32_t acc = 0;

            for(int v = 0; v < VOICES_COUNT; v++) {
                voice_t *vo = &voices[v]; 
 
                if(!vo->active) continue; 

                uint32_t gain = FADE_FRAMES; 
                if(vo->age < gain) gain = vo->age; 

                if(!vo->loop) {
                    uint32_t remaining = vo->reverse ? 
                        vo->position - vo->start + 1 :
                        vo->end - vo->position;
                    if(remaining < gain) gain = remaining;  
                }
                if (vo->choking && vo->choke_left < gain) gain = vo->choke_left;

                acc += (sample_data[vo->position] * (int32_t)gain) >> FADE_SHIFT;
                vo->age++;

                if(vo->reverse) {
                    if(vo->position == vo->start) vo->active = false; 
                    else vo->position--; 
                } else {
                    vo->position++; 
                    if(vo->position >= vo->end) {
                        if(vo->loop) vo->position = vo->start; 
                        else vo->active = false;
                    } 
                }

            if(vo->choking) {
                vo->choke_left--; 
                if(vo->choke_left == 0) vo->active = false;
            }
        }
            if(click_left > 0) {
                int32_t sign = ((click_phase / click_half) & 1) ? -1: 1; 
                acc += sign * (click_amp * click_left / CLICK_FRAMES); 
                click_phase++;
                click_left--; 
            }

            acc = (acc * master_gain) >> 8; 
            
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
    queue_init(&trigger_queue, sizeof(pad_event_t), 32);
    multicore_launch_core1(core1_main); 
}