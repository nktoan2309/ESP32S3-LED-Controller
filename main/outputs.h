#pragma once
#include "app_types.h"
#include "board_config.h"

#define VERSION "V6B-DUAL-7SEG"
typedef struct {
    uint8_t glyph[2], mask, visible;
} frame_t;
uint8_t glyph(char c);
frame_t screen(const app_t *a, char text[3]);
static inline void pack(const frame_t *f, unsigned side, uint8_t tx[2])
{
    tx[0] = f->glyph[side] | 0x80u;
    tx[1] = f->mask;
}
static inline uint16_t high_ticks(unsigned permille)
{
    return permille >= 1000 ? 0 : PWM_STEPS - (permille * PWM_STEPS + 500) / 1000;
}
void scanner_start(frame_t f);
void publish(frame_t f);
void report_scan(void);
void pwm_init(void);
void pwm_write(unsigned led, unsigned display);
