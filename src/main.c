#include <stdio.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "sample_4.h"
#include "sequencer.h"
#include "oled.h"
#include "audio_engine.h"
#include "trigger.h"
#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "ui.h"

#define PAD_COUNT 4
#define PAD_MODE_BUTTON_PIN 11

static const uint pad_pins[PAD_COUNT] = {17, 19, 21, 22};
static const char *mode_names[MODE_COUNT] = {"one-shot", "gate", "loop", "reverse"};

void init_button_gpio(int pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN); 
    gpio_pull_up(pin); 
}

int main(void) {
    stdio_init_all();
    sleep_ms(2000); 

    adc_init(); 
    adc_gpio_init(26); 
    adc_select_input(0);

    i2c_init(i2c0, 400 * 1000);                 
    gpio_set_function(4, GPIO_FUNC_I2C);
    gpio_set_function(5, GPIO_FUNC_I2C);
    gpio_pull_up(4);
    gpio_pull_up(5);
    oled_init(); 

    init_button_gpio(PAD_MODE_BUTTON_PIN); 
    audio_engine_set_sample(sample_4, sample_4_length);

    // set chops
    audio_engine_set_chop(0, 0, 92034); 
    audio_engine_set_chop(1, 92034, 92034);
    audio_engine_set_chop(2, 184068, 92034);
    audio_engine_set_chop(3, 276102, 92034);


    for (int i = 0; i < PAD_COUNT; i++) {
        init_button_gpio(pad_pins[i]);
    }
    init_button_gpio(PAD_MODE_BUTTON_PIN);
    bool last[PAD_COUNT] = {true, true, true, true};

    printf("Pico Sampler booted\n");
    printf("Sample length: %u frames\n", sample_4_length);
    printf("Duration: %.2f seconds\n",
           (float)sample_4_length / SAMPLE_RATE);
    
    audio_engine_start(); 
    sequencer_init(); 
    
    static int32_t smooth = 0;

    while(true) {
        uint16_t raw = adc_read(); 
        smooth += ((int32_t) raw - smooth) / 8; 

        int32_t gain = (smooth * smooth) / 4095 * 512 / 4096; 
        audio_engine_set_master(gain);

        bool mode_held = !gpio_get(PAD_MODE_BUTTON_PIN);

        for(int i = 0; i < PAD_COUNT; i++) {
            bool now = gpio_get(pad_pins[i]); 

            if(now != last[i]) {
                last[i] = now; 

                if(mode_held) {
                    if(!now) {
                        pad_mode_t next = (audio_engine_get_pad_mode(i) + 1) % MODE_COUNT;
                        audio_engine_set_pad_mode(i, next);
                        trigger_pad(PAD_STOP_LOOPS, false); 
                        printf("Pad %d -> %s\n", i + 1, mode_names[next]);    
                    }
                    continue;
                }
                if(!now) printf("Pad %d pressed\n", (i+1)); 
                sequencer_on_pad(i, !now);
            }
        }
        int c = getchar_timeout_us(0);
        if(c != PICO_ERROR_TIMEOUT) {
            switch(c) {
                case '+' : sequencer_set_bpm(sequencer_get_bpm() + 1); break;
                case '-' : sequencer_set_bpm(sequencer_get_bpm() - 1); break;
                case ']' : sequencer_set_bpm(sequencer_get_bpm() + 10); break;
                case '[' : sequencer_set_bpm(sequencer_get_bpm() - 10); break;
                case 'm' : sequencer_toggle_metronome(); break;
                case 'q' : sequencer_cycle_quantize(); break;
                case 'b' : sequencer_cycle_bars(); break;
                case 'u' : sequencer_undo(); break;
                case 'c' : sequencer_clear(); break;
            }  
        }
        sequencer_update(); 
        ui_update(); 
        sleep_ms(5); 
    }
}

