#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "sample_4.h"
#include "sequencer.h"
#include "audio_engine.h"
#include "trigger.h"

#define PAD_COUNT 4

static const uint pad_pins[PAD_COUNT] = {17, 19, 21, 22};

void init_button_gpio(int pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN); 
    gpio_pull_up(pin); 
}

// main (using core 0) controls the button presses and feeds the buffer when button pressed. 
int main(void) {
    stdio_init_all();
    sleep_ms(2000); 

    audio_engine_set_sample(sample_4, sample_4_length);

    // set chops
    audio_engine_set_chop(0, 0, 92034); 
    audio_engine_set_chop(1, 92034, 92034);
    audio_engine_set_chop(2, 184068, 92034);
    audio_engine_set_chop(3, 276102, 92034);

    // set pad modes
    audio_engine_set_pad_mode(0, MODE_ONESHOT);
    audio_engine_set_pad_mode(1, MODE_REVERSE);
    audio_engine_set_pad_mode(2, MODE_LOOP);
    audio_engine_set_pad_mode(3, MODE_REVERSE);

    for (int i = 0; i < PAD_COUNT; i++) {
        init_button_gpio(pad_pins[i]);
    }
    bool last[PAD_COUNT] = {true, true, true, true};

    printf("Pico Sampler booted\n");
    printf("Sample length: %u frames\n", sample_4_length);
    printf("Duration: %.2f seconds\n",
           (float)sample_4_length / SAMPLE_RATE);
    
    audio_engine_start(); 
    sequencer_init(); 

    while(true) {
        for(int i = 0; i < PAD_COUNT; i++) {
            bool now = gpio_get(pad_pins[i]); 

            if(now != last[i]) {
                last[i] = now; 
                if(!now) printf("Pad %d pressed\n", (i+1)); 
                sequencer_on_pad(i, !now);
                //trigger_pad(i, true); 
            }
        }
        sequencer_update(); 
        sleep_ms(5); 
    }
}
