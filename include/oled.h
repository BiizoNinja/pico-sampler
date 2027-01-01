#include "hardware/i2c.h"
#include <string.h>

void oled_init(void);
void oled_clear(void);
void oled_pixel(int x, int y, bool on);
void oled_flush(void);
void oled_char(int x, int y, char c);
void oled_text(int x, int y, const char *s); 