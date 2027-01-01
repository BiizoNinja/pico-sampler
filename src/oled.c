#include "oled.h"
#include "hardware/i2c.h"
#include <string.h>
#include "font5x7.h"

#define OLED_ADDR 0x3C
#define OLED_W    128
#define OLED_H    64

static uint8_t fb[OLED_W * OLED_H / 8]; 

static void oled_cmd(int c) {
    uint8_t buf[2] = {0x00, c}; 
    i2c_write_blocking(i2c0, OLED_ADDR, buf, 2, false); 
}

void oled_init(void) {
    static const uint8_t seq[] = {
        0xAE,             // display off
        0xD5, 0x80,       // clock divide
        0xA8, 0x3F,       // 64 rows
        0xD3, 0x00,       // no offset
        0x40,             // start line 0
        0x8D, 0x14,       // enable charge pump 
        0x20, 0x00,       // horizontal addressing mode
        0xA1, 0xC8,       // flip so it's not mirrored
        0xDA, 0x12,       // COM pin config for 128x64
        0x81, 0xCF,       // contrast
        0xD9, 0xF1,       // precharge
        0xDB, 0x40,       // VCOM level
        0xA4, 0xA6,       // show RAM contents, not inverted
        0xAF              // display on
    };
    for (size_t i = 0; i < sizeof(seq); i++) oled_cmd(seq[i]);
    oled_clear();
    oled_flush();
}

void oled_clear(void) {
    memset(fb, 0, sizeof(fb));
}

void oled_pixel(int x, int y, bool on) {
    if(x < 0 || x > OLED_W || y < 0 || y > OLED_H) return;

    int index = x + (y / 8) * OLED_W; 
    int bit = y % 8; 

    if(on) 
    fb[index] |= (1 << bit);
    else 
    fb[index] &= ~(1 << bit); 
}

void oled_flush(void) {
    oled_cmd(0x21); 
    oled_cmd(0); 
    oled_cmd(127);

    oled_cmd(0x22); 
    oled_cmd(0); 
    oled_cmd(7);

    static uint8_t buf[1025];
    buf[0] = 0x40;                   
    memcpy(buf + 1, fb, 1024);
    i2c_write_blocking(i2c0, OLED_ADDR, buf, sizeof(buf), false);
}

void oled_char(int x, int y, char c) {
    for (int col = 0; col < 5; col++) {
        uint8_t bits = font5x7[(uint8_t)c * 5 + col];
        for (int row = 0; row < 7; row++) {
            bool on = (bits >> row) & 1;
            oled_pixel(x + col, y + row, on);
        }
    }
}

void oled_text(int x, int y, const char *s) {
    while (*s != '\0') {
        oled_char(x, y, *s);
        x += 6;
        s++;
    }
}