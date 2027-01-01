#pragma once
#include <stdint.h>
#include <stdbool.h>

const char *sequencer_state_name(void); 
uint32_t sequencer_get_bars(void);    
const char *sequencer_get_quant_name(void); 
bool sequencer_get_metronome(void); 

void sequencer_set_bpm(uint32_t new_bpm);
void sequencer_toggle_metronome(void);
uint32_t sequencer_get_bpm(void);
void sequencer_cycle_quantize(void);
void sequencer_cycle_bars(void);
void sequencer_undo(void); 
void sequencer_clear(void);

void sequencer_init(void);
void sequencer_on_pad(uint8_t pad, bool down);  
void sequencer_update(void);         