#pragma once
#include <stdint.h>
#include <stdbool.h>

void sequencer_init(void);
void sequencer_on_pad(uint8_t pad, bool down);  
void sequencer_update(void);         