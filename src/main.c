#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/audio_i2s.h"

int main() {
    stdio_init_all();

    while (true) {
        printf("Pico Sampler booted\n");
        sleep_ms(1000);
    }
}