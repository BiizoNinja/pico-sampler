#pragma once
#include <stdint.h>

void sequencer_init(void);
void sequencer_on_pad(uint8_t pad);  
void sequencer_update(void);         