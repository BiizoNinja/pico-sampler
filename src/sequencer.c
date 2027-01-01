#include <hardware/gpio.h>
#include <hardware/timer.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "sequencer.h"
#include "trigger.h"
#include "audio_engine.h"
#include <string.h>

#define CONTROL_LED_PIN     15
#define CONTROL_BUTTON_PIN  14
#define PLAY_LED_PIN        12
#define PLAY_BUTTON_PIN     13
#define SEQUENCE_SIZE       128
#define NUM_PADS            4
#define DEBOUNCE_US         30000


typedef struct {
    uint8_t pad; 
    uint32_t time;
    bool down;
} seq_event_t; 

typedef enum {IDLE, COUNT_IN, REC, PLAY} seq_state_t; 

static seq_event_t events[SEQUENCE_SIZE];
static seq_event_t raw_events[SEQUENCE_SIZE];

static seq_state_t state = IDLE;

static uint32_t rec_start = 0, play_start = 0;
static uint32_t loop_len;

static uint32_t pattern_bars = 8; 
static uint32_t count_in_end = 0;

static bool overdub = false; 
static bool od_open[NUM_PADS]; 
static bool od_skip[NUM_PADS]; 

static int raw_count = 0;
static seq_event_t undo_events[SEQUENCE_SIZE];
static int undo_count = 0; 

static int event_count = 0;
static int play_index = 0;
static bool held[NUM_PADS]; 
static bool early[NUM_PADS];

static uint32_t bpm = 120; 
static uint32_t beat_us = 500000; 
static bool metronome_on = false; 
static uint32_t next_beat = 0; 
static uint32_t beat_count = 0;

static const uint8_t quant_steps[] = {0, 1, 2, 4, 8};
static const char *quant_names[]   = {"off", "1/4", "1/8", "1/16", "1/32"};
static int quant_idx = 3;

static bool last_ctrl = true,  last_play = true;
static uint32_t ctrl_lock_until = 0, play_lock_until = 0;

const char *sequencer_state_name(void) {
    switch(state) {
        case IDLE: return "IDLE";
        case COUNT_IN: return "COUNT";
        case REC: return "REC";
        case PLAY: return overdub ? "OVERDUB" : "PLAY"; 
    }
    return "?";
}

uint32_t sequencer_get_bars(void) {return pattern_bars;}
const char *sequencer_get_quant_name(void) {return quant_names[quant_idx];}
bool sequencer_get_metronome(void) {return metronome_on;}

void sequencer_cycle_bars(void) {
    if(state != IDLE) return; 
    pattern_bars = (pattern_bars >= 8) ? 1 : pattern_bars << 1;  
    printf("pattern bars set to: %lu\n", pattern_bars);
}

void sequencer_set_bpm(uint32_t new_bpm) {
    if(state != IDLE) return; 
    if(event_count > 0) {printf("clear the pattern first\n"); return; }
    if(new_bpm < 40) new_bpm = 40;
    if(new_bpm > 240) new_bpm = 240;

    bpm = new_bpm; 
    beat_us = 60000000 / bpm;

    printf("BPM set to: %lu\n", bpm); 
}

void sequencer_toggle_metronome(void) {
    metronome_on = !metronome_on; 
    printf("is metronome on? %d\n", metronome_on);
}

static void apply_quantize(void); 

void sequencer_cycle_quantize(void) {
    quant_idx = (quant_idx + 1) % 5; 
    printf("quantize: %s\n", quant_names[quant_idx]);
    if(state == REC || state == COUNT_IN) return; 

    apply_quantize(); 
    if(state == PLAY) {
        uint32_t elapsed = time_us_32() - play_start; 
        play_index = 0; 
        while(play_index < event_count && events[play_index].time <= elapsed) play_index++;
    }
}

void sequencer_undo(void) {
    if(state == REC || state == COUNT_IN) return; 
    
    memcpy(raw_events, undo_events, undo_count * sizeof(raw_events[0]));
    raw_count = undo_count; 
    
    apply_quantize();
    
    if(state == PLAY) {
        uint32_t elapsed = time_us_32() - play_start; 
        play_index = 0; 
        while(play_index < event_count && events[play_index].time <= elapsed) play_index++; 
    }
    printf("undo: restoring %d events (had %d)\n", undo_count, raw_count);
}

uint32_t sequencer_get_bpm(void) {return bpm; }

static bool button_pressed(uint pin, bool *last, uint32_t *lock_until) {
    bool now = gpio_get(pin);
    bool was_high = *last;          
    *last = now;                    

    if (was_high && !now && (int32_t)(time_us_32() - *lock_until) >= 0) {
        *lock_until = time_us_32() + DEBOUNCE_US;
        return true;
    }
    return false;
}

static void start_recording(void) {
    memset(early, 0, sizeof(early)); 
    memset(od_open, 0, sizeof(od_open));
    memset(od_skip, 0, sizeof(od_skip)); 

    uint32_t now = time_us_32();
    beat_count = 0; 
    next_beat = now; 
    count_in_end = now + 4 * beat_us;

    gpio_put(CONTROL_LED_PIN, 1); 
    state = COUNT_IN; 
}

static void begin_recording() {
    rec_start = count_in_end; 
    event_count = 0;
    loop_len = pattern_bars * 4 * beat_us; 

    for(int p = 0; p < NUM_PADS; p++) {
        if(!early[p] && !audio_engine_is_looping(p)) continue;
        events[event_count++] = (seq_event_t){ .pad = p, .time = 0, .down = true };
        if(early[p] && !held[p])    
        events[event_count++] = (seq_event_t){ .pad = p, .time = beat_us / 4, .down = false };
    }
    state = REC;
}

static void quantize_events(void) {
    if(event_count == 0) return; 
    uint32_t grid = quant_steps[quant_idx] ? beat_us / quant_steps[quant_idx] : 1;
    
    for(int i = 0; i < event_count; i++) {
        if(!events[i].down) continue;

        uint32_t t = events[i].time; 
        uint32_t q = ((t + grid / 2) / grid) * grid;  
        int32_t delta = (int32_t)q - (int32_t)t; 

        int j = -1; 
        for(int k = i + 1; k < event_count; k++) {
            if(events[k].pad == events[i].pad && !events[k].down) {
                j = k;
                break;
            }
        }
        events[i].time = q; 
        if(j >= 0) events[j].time = (uint32_t) ((int32_t) events[j].time + delta);

        if(events[i].time >= loop_len) {
            events[i].time -= loop_len; 
            if(j >= 0) events[j].time -= loop_len; 
        } else if(j >= 0 && events[j].time > loop_len) {
            events[j].time = loop_len; 
        }
    }
    for (int i = 0; i < event_count; i++) {
        if (!events[i].down && events[i].time > loop_len) events[i].time = loop_len;
    }
}

static void sort_events(void) {
    for(int i = 0; i < event_count; i++) {
        seq_event_t key = events[i]; 
        int j = i - 1; 

        while(j >= 0 && events[j].time > key.time) {
            events[j+1] = events[j];
            j--;
        }
        events[j + 1] = key; 
    }
}

static void apply_quantize(void) {
    event_count = raw_count; 
    memcpy(events, raw_events, event_count * sizeof(events[0]));
    quantize_events(); 
    sort_events(); 
}

static void overdub_on(void) {
    memcpy(undo_events, raw_events, raw_count * sizeof(raw_events[0]));
    undo_count = raw_count;
    overdub = true;
    gpio_put(CONTROL_LED_PIN, 1);
}

static void close_open_notes(uint32_t t) {
    for(int p = 0; p < NUM_PADS; p++) {
        if(!od_open[p]) continue; 
        if(raw_count < SEQUENCE_SIZE)
            raw_events[raw_count++] = (seq_event_t) {.pad = p, .time = t, .down = false}; 
        
        od_open[p] = false;
        od_skip[p] = true; 
    }
}

static void overdub_off(void) {
    if(state == PLAY) {
        uint32_t t = time_us_32() - play_start; 
        if(t > loop_len) t = loop_len; 
        close_open_notes(t); 
    }
    overdub = false;
    gpio_put(CONTROL_LED_PIN, 0);
}

static void stop_recording(bool ran_full_length) {
    if(!ran_full_length) {
        uint32_t bar_us  = beat_us * 4;
        uint32_t elapsed = time_us_32() - rec_start;
        uint32_t bars = (elapsed + bar_us - 1) / bar_us;   
        if(bars == 0) bars = 1; 

        uint32_t new_len = bars * bar_us; 
        if(new_len < loop_len) loop_len = new_len;
    }

    for(int p = 0; p < NUM_PADS; p++) {
        if(held[p] && event_count < SEQUENCE_SIZE) {
            events[event_count].pad = p;
            events[event_count].down = false;
            events[event_count].time = loop_len; 
            event_count++;
            if(ran_full_length) od_skip[p] = true; 
        } 
    }
    memcpy(raw_events, events, event_count * sizeof(events[0]));
    raw_count = event_count; 
    apply_quantize();
 
    for(int i = 0; i < event_count; i++) {
        printf("Event %d. pad: %d, time: %lu\n", (i+1), events[i].pad, events[i].time);
    }

    trigger_pad(PAD_STOP_LOOPS, false);

    if(ran_full_length && event_count > 0) {
        play_start = rec_start + loop_len; 
        play_index = 0;
        gpio_put(PLAY_LED_PIN, 1);
        state = PLAY;
        overdub_on(); 
    } else {
        memcpy(undo_events, raw_events, raw_count * sizeof(raw_events[0]));
        undo_count = raw_count;
        gpio_put(CONTROL_LED_PIN, 0);
        state = IDLE;
    }
}

static void start_playback(void) {
    if(event_count == 0) return;
    if(loop_len == 0) return; 
    play_index = 0; 
    play_start = time_us_32(); 
    beat_count = 0; 
    next_beat = play_start; 
    state = PLAY;
    gpio_put(PLAY_LED_PIN, 1);
    trigger_pad(PAD_STOP_LOOPS, false);
}

static void stop_playback(void) {
    overdub_off();
    apply_quantize(); 
    state = IDLE;
    gpio_put(PLAY_LED_PIN, 0);
    trigger_pad(PAD_STOP_ALL, false);
}

void sequencer_clear(void) {
    if(state == COUNT_IN || state == REC) return; 
    if(state == PLAY) stop_playback(); 

    memcpy(undo_events, raw_events, raw_count * sizeof(raw_events[0])); 
    undo_count = raw_count;
    
    raw_count = 0; 
    event_count = 0; 
    play_index = 0; 
    printf("pattern cleared\n");
}

void sequencer_init(void) {
    // LEDs
    gpio_init(PLAY_LED_PIN);
    gpio_set_dir(PLAY_LED_PIN, GPIO_OUT);

    gpio_init(CONTROL_LED_PIN);
    gpio_set_dir(CONTROL_LED_PIN, GPIO_OUT);

    // Buttons
    gpio_init(PLAY_BUTTON_PIN);
    gpio_set_dir(PLAY_BUTTON_PIN, GPIO_IN);
    gpio_pull_up(PLAY_BUTTON_PIN); 

    gpio_init(CONTROL_BUTTON_PIN);
    gpio_set_dir(CONTROL_BUTTON_PIN, GPIO_IN);
    gpio_pull_up(CONTROL_BUTTON_PIN);
}
 
void sequencer_on_pad(uint8_t pad, bool down) {
    if(pad >= NUM_PADS) return; 
    held[pad] = down;

    bool skip_rel = (!down && od_skip[pad]); 
    if(skip_rel) od_skip[pad] = false;

    trigger_pad(pad, down);
    if(state == COUNT_IN && down && (int32_t)(count_in_end - time_us_32()) <= (int32_t)(beat_us / 4)) {
        early[pad] = true; 
    }
    if(state == REC) {
        if(event_count < SEQUENCE_SIZE) {
            uint32_t t = time_us_32() - rec_start;
            if (t >= loop_len) t = loop_len - 1;   

            events[event_count].pad = pad; 
            events[event_count].down = down;
            events[event_count].time = t; 
            event_count++;

            if(event_count >= SEQUENCE_SIZE) stop_recording(false); 
        }
    }
    if(state == PLAY && overdub & !skip_rel) {
        if(raw_count < SEQUENCE_SIZE) {
            uint32_t t = time_us_32()  - play_start; 
            if(t >= loop_len) t = loop_len - 1; 
            raw_events[raw_count++] = (seq_event_t) {.pad = pad, .time = t, . down = down}; 
            od_open[pad] = down; 
        } else {
            overdub_off(); 
        }
    }
}

void sequencer_update(void) {
    
    if(button_pressed(CONTROL_BUTTON_PIN, &last_ctrl, &ctrl_lock_until)) {
        if(state == IDLE) start_recording();
        else if(state == COUNT_IN) {state = IDLE; gpio_put(CONTROL_LED_PIN, 0); }
        else if(state == REC) {
            uint32_t bar_us  = beat_us * 4;
            uint32_t elapsed = time_us_32() - rec_start;
            uint32_t bars    = (elapsed + bar_us - 1) / bar_us;   // end of the current bar
            if(bars == 0) bars = 1;
            uint32_t new_len = bars * bar_us;
            if(new_len < loop_len) loop_len = new_len;
        }
        else if(state == PLAY) {if(overdub) overdub_off(); else overdub_on();}
    }

    if(button_pressed(PLAY_BUTTON_PIN, &last_play, &play_lock_until)) {
        if(state == IDLE) start_playback();
        else if(state == PLAY) stop_playback(); 
    }

    if(state != IDLE) {
        while((int32_t) (time_us_32() - next_beat) >= 0) {
            if(metronome_on || state == COUNT_IN) trigger_pad(PAD_CLICK, (beat_count % 4) == 0);
            beat_count++;
            next_beat += beat_us;
        }
    }

    if(state == REC) {
        if((time_us_32() - rec_start) >= loop_len) stop_recording(true);
        
    }

    if(state == COUNT_IN) {
        if((int32_t)(time_us_32() - count_in_end) >= 0) begin_recording();
    }

    if(state == PLAY) {
        uint32_t elapsed = time_us_32() - play_start;
        while(play_index < event_count && elapsed >= events[play_index].time) {
            trigger_seq_pad(events[play_index].pad, events[play_index].down);
            play_index++; 
        }

        if(elapsed >= loop_len) {
            play_start += loop_len;
            trigger_pad(PAD_STOP_SEQ_LOOPS, false);
            if(overdub) close_open_notes(loop_len); 
            if(raw_count != event_count) apply_quantize(); 
            play_index = 0; 
        }
    }
}