#include <stdio.h>
#include "pico/stdlib.h"
#include "sequencer.h"
#include "trigger.h"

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

typedef enum {IDLE, REC, PLAY} seq_state_t; 

static seq_event_t events[SEQUENCE_SIZE];
static seq_state_t state = IDLE;

static uint32_t rec_start = 0, play_start = 0;
static uint32_t loop_len;
static int event_count = 0;
static int play_index = 0;
static bool held[NUM_PADS]; 

static bool last_ctrl = true,  last_play = true;
static uint32_t ctrl_lock_until = 0, play_lock_until = 0;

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
    event_count = 0; 
    rec_start = time_us_32();
    gpio_put(CONTROL_LED_PIN, 1); 
    state = REC; 
}

static void stop_recording(void) {
    loop_len = time_us_32() - rec_start; 
    state = IDLE; 
    gpio_put(CONTROL_LED_PIN, 0);
    for(int i = 0; i < event_count; i++) {
        printf("Event %d. pad: %d, time: %lu\n", (i+1), events[i].pad, events[i].time);
    }
    for(int p = 0; p < NUM_PADS; p++) {
        if(held[p] && event_count < SEQUENCE_SIZE) {
            events[event_count].pad = p;
            events[event_count].down = false;
            events[event_count].time = loop_len; 
            event_count++;
        } 
    }
    trigger_pad(PAD_STOP_LOOPS, false);
}

static void start_playback(void) {
    if(event_count == 0) return;
    if(loop_len == 0) return; 
    play_index = 0; 
    play_start = time_us_32(); 
    state = PLAY;
    gpio_put(PLAY_LED_PIN, 1);
    trigger_pad(PAD_STOP_LOOPS, false);
}

static void stop_playback(void) {
    state = IDLE;
    gpio_put(PLAY_LED_PIN, 0);
    for(int i = 0; i < NUM_PADS; i++) trigger_pad(i, false);
    trigger_pad(PAD_STOP_LOOPS, false);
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

    trigger_pad(pad, down);
    if(state == REC) {
        if(event_count < SEQUENCE_SIZE) {
            events[event_count].pad = pad; 
            events[event_count].down = down;
            events[event_count].time = time_us_32() - rec_start; 
            event_count++;

            if(event_count >= SEQUENCE_SIZE) stop_recording(); 
        }
    }
}

void sequencer_update(void) {
    
    if(button_pressed(CONTROL_BUTTON_PIN, &last_ctrl, &ctrl_lock_until)) {
        if(state == IDLE) start_recording();
        else if(state == REC) stop_recording(); 
    }

    if(button_pressed(PLAY_BUTTON_PIN, &last_play, &play_lock_until)) {
        if(state == IDLE) start_playback();
        else if(state == PLAY) stop_playback(); 
    }

    if(state == PLAY) {
        uint32_t elapsed = time_us_32() - play_start;
        while(play_index < event_count && elapsed >= events[play_index].time) {
            trigger_pad(events[play_index].pad, events[play_index].down);
            play_index++; 
        }

        if(elapsed >= loop_len) {
            play_start += loop_len;
            trigger_pad(PAD_STOP_LOOPS, false);
            play_index = 0; 
        }
    }
}