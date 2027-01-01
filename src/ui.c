#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "oled.h"
#include "sequencer.h"

typedef struct {
    const char *state; 
    uint32_t bpm, bars; 
    const char *quant; 
    bool met; 
} ui_snapshot_t; 

static ui_snapshot_t shown; 

void ui_update(void) {
    ui_snapshot_t now = {
        .state = sequencer_state_name(), 
        .bpm = sequencer_get_bpm(),
        .bars = sequencer_get_bars(),
        .quant = sequencer_get_quant_name(),
        .met = sequencer_get_metronome(),
    };
    
    if(memcmp(&now, &shown, sizeof(now)) == 0) return;

    shown = now;

    char line[24];
    oled_clear();
    oled_text(0, 0, "PICO SAMPLER"); 

    snprintf(line, sizeof(line), "STATE  %s", now.state);
    oled_text(0, 16, line);

    snprintf(line, sizeof(line), "BARS %d BPM %d", now.bars, now.bpm);
    oled_text(0, 24, line); 

    snprintf(line, sizeof(line), "QUANTIZE %s", now.quant);
    oled_text(0, 32, line);

    snprintf(line, sizeof(line), "METRONONE %s", now.met ? "ON" : "OFF");
    oled_text(0, 40, line); 

    uint32_t t0 = time_us_32();
    oled_flush();
    printf("flush: %lu us\n", time_us_32() - t0);
    
}