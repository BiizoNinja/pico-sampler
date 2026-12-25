#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "sample_3.h"
#include "sequencer.h"
#include "audio_engine.h"

#define PAD_COUNT 3

static const uint pad_pins[PAD_COUNT] = {17, 19, 21};

void init_button_gpio(int pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN); 
    gpio_pull_up(pin); 
}

// main (using core 0) controls the button presses and feeds the buffer when button pressed. 
int main(void) {
    stdio_init_all();
    sleep_ms(2000); 

    audio_engine_set_sample(sample_3, sample_3_length);

    // set chops
    audio_engine_set_chop(0, 0, 75984); 
    audio_engine_set_chop(1, 75984, sample_3_length - 75984);
    //audio_engine_set_chop(2, 132168, 88332);

    for (int i = 0; i < PAD_COUNT; i++) {
        init_button_gpio(pad_pins[i]);
    }
    bool last[PAD_COUNT] = {true, true, true};

    printf("Pico Sampler booted\n");
    printf("Sample length: %u frames\n", sample_3_length);
    printf("Duration: %.2f seconds\n",
           (float)sample_3_length / SAMPLE_RATE);
    
    audio_engine_start(); 
    sequencer_init(); 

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
        sleep_ms(5); 
    }
}
